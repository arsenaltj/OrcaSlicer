#!/usr/bin/env python3
import base64
from concurrent.futures import Future, ThreadPoolExecutor
from dataclasses import replace
import io
import json
import os
import subprocess
import sys
from pathlib import Path
from types import SimpleNamespace
import tempfile
import threading
import unittest
from unittest import mock

from tools.ai.model_provider_gateway import (
    ModelTaskRequest,
    PaidTaskAuthorization,
    ProviderGatewayError,
)
from tools.ai.ai_diagnostics import diagnostic_context
from tools.ai.yoyoclaw_client import (
    DEVICE_IDENTITY_ERROR,
    YoYoClawAuthentication,
    YoYoClawClient,
    YoYoClawConfig,
    YoYoClawError,
    _image_generation_payload,
    _read_windows_serial_number,
    _Tokens,
    _WindowsDeviceIdentity,
    _load_or_create_device_serial,
    prepare_yoyoclaw_device_identity,
)
from tools.ai.yoyoclaw_provider_gateway import (
    GEOMETRY_LIBRARY,
    GEOMETRY_ROLE,
    IMAGE_LIBRARY,
    IMAGE_ROLE,
    PREFERRED_IMAGE_MODEL,
    YoYoClawModelProviderGateway,
    generate_design_image,
)


class _FakeYoYoClawClient:
    def __init__(self, *, image_models=None, geometry_models=None, image_default="",
                 geometry_default="", configured=True, submit=None):
        self.config = SimpleNamespace(configured=configured)
        self.image_models = image_models or []
        self.geometry_models = geometry_models or []
        self.image_default = image_default
        self.geometry_default = geometry_default
        self.submit = submit
        self.submit_calls = []
        self.generate_calls = []
        self.download_calls = []

    def whitelist(self, library):
        return self.image_models if library == IMAGE_LIBRARY else self.geometry_models

    def whitelist_catalog(self, library):
        return {
            "models": self.whitelist(library),
            "default_model": self.image_default if library == IMAGE_LIBRARY else self.geometry_default,
        }

    def submit_3d(self, model, image_path):
        self.submit_calls.append((model, Path(image_path)))
        if isinstance(self.submit, BaseException):
            raise self.submit
        return self.submit or "yoyoclaw-task-1"

    def generate_image(self, model, prompt, image_path=None):
        self.generate_calls.append((model, prompt, image_path))
        return "https://example.invalid/design.png"

    def generate_image_response(self, model, prompt, image_paths=()):
        self.generate_calls.append((model, prompt, tuple(image_paths)))
        return {"requestId": "image-request-1", "data": [{"url": "https://example.invalid/design.png"}]}

    def download_generated_image(self, response, destination):
        self.download_calls.append((response, Path(destination), 20 * 1024 * 1024))
        Path(destination).write_bytes(b"PNG")
        return Path(destination)

    def download(self, url, destination, max_bytes):
        self.download_calls.append((url, Path(destination), max_bytes))
        Path(destination).write_bytes(b"PNG")
        return Path(destination)


class _TransportResponse:
    def __init__(self, status_code, payload, chunks=(), headers=None):
        self.status_code = status_code
        self._payload = payload
        self._chunks = tuple(chunks)
        self.headers = headers or {}

    def json(self):
        if isinstance(self._payload, Exception):
            raise self._payload
        return self._payload

    def iter_content(self, _chunk_size):
        return iter(self._chunks)


class _TransportSession:
    def __init__(self, responses, download_response=None):
        self.responses = list(responses)
        self.download_response = download_response
        self.requests = []
        self.gets = []

    def request(self, method, url, **kwargs):
        self.requests.append((method, url, kwargs))
        response = self.responses.pop(0)
        if isinstance(response, Exception):
            raise response
        return response

    def get(self, url, **kwargs):
        self.gets.append((url, kwargs))
        return self.download_response


def _configured_yoyoclaw_config():
    return YoYoClawConfig(
        base_url="https://yoyoclaw.example.invalid",
        root_secret="root-secret",
        access_key="access-key",
        hmac_secret="hmac-secret",
        client_id="client-id",
        device_name="device",
        serial_number="serial",
        user_id="user",
    )


class _Clock:
    def __init__(self):
        self.now = 0.0
        self.sleeps = []

    def monotonic(self):
        return self.now

    def sleep(self, seconds):
        self.sleeps.append(seconds)
        self.now += seconds


class YoYoClawConfigTests(unittest.TestCase):
    def setUp(self):
        self.defaults = _configured_yoyoclaw_config()
        serial = mock.patch("tools.ai.yoyoclaw_client._read_windows_serial_number", return_value=self.defaults.serial_number)
        self.read_serial = serial.start()
        self.addCleanup(serial.stop)
        # Keep tests independent of the real Windows user's persisted identity.
        identity = mock.patch("tools.ai.yoyoclaw_client._WINDOWS_DEVICE_IDENTITY")
        self.device_identity = identity.start()
        self.device_identity.resolve.return_value = (self.defaults.serial_number, "")
        self.addCleanup(identity.stop)
        for field in self.defaults.__dataclass_fields__:
            if field == "device_identity_failure":
                continue
            patcher = mock.patch(
                "tools.ai.yoyoclaw_client.DEFAULT_" + field.upper(),
                getattr(self.defaults, field),
            )
            patcher.start()
            self.addCleanup(patcher.stop)

    def test_hardware_reader_reuses_result_and_filters_invalid_serials(self):
        # Exercise the reader itself with a process fake rather than the config-level mock.
        self.addCleanup(_read_windows_serial_number.cache_clear)
        with mock.patch("tools.ai.yoyoclaw_client.subprocess.CREATE_NO_WINDOW", 0, create=True), mock.patch(
                "tools.ai.yoyoclaw_client.subprocess.run") as run:
            for stdout, expected in ((" device-42\n", "device-42"), ("To Be Filled By O.E.M.", ""),
                                     ("0000-0000", ""), ("\n", "")):
                with self.subTest(stdout=stdout):
                    _read_windows_serial_number.cache_clear()
                    run.reset_mock()
                    run.return_value.stdout = stdout
                    self.assertEqual(_read_windows_serial_number(), expected)
                    self.assertEqual(_read_windows_serial_number(), expected)
                    run.assert_called_once()
                    self.assertEqual(run.call_args.kwargs["stdin"], subprocess.DEVNULL)
            _read_windows_serial_number.cache_clear()
            run.side_effect = subprocess.TimeoutExpired("powershell", 5)
            self.assertEqual(_read_windows_serial_number(), "")

    def test_client_uses_environment_overrides_and_keeps_explicit_config(self):
        expected = YoYoClawConfig(
            base_url="https://env.invalid", root_secret="env-secret",
            access_key="env-access", hmac_secret="env-hmac", client_id="env-client",
            device_name="env-device", serial_number="env-serial", user_id="env-user",
        )
        environment = {
            "YOYOCLAW_BASE_URL": " https://env.invalid ",
            "YOYOCLAW_ROOT_SECRET": "env-secret",
            "YOYOCLAW_HMAC_ACCESS_KEY": "env-access",
            "YOYOCLAW_HMAC_SECRET": "env-hmac",
            "YOYOCLAW_HMAC_CLIENT_ID": "env-client",
            "YOYOCLAW_DEVICE_NAME": "env-device",
            "YOYOCLAW_SERIAL_NUMBER": "env-serial",
            "YOYOCLAW_USER_ID": "env-user",
        }
        with mock.patch.dict(os.environ, environment, clear=True):
            self.assertEqual(YoYoClawConfig.from_environment(), expected)
            self.assertEqual(YoYoClawClient(session=object()).config, expected)
            self.assertIs(YoYoClawClient(self.defaults, session=object()).config, self.defaults)

    def test_missing_empty_and_blank_fields_fall_back_independently(self):
        for missing in (None, "", " \t\n "):
            with self.subTest(value=missing):
                environment = {"YOYOCLAW_USER_ID": "override-user"}
                if missing is not None:
                    environment.update({
                        "YOYOCLAW_" + field.upper(): missing
                        for field in self.defaults.__dataclass_fields__ if field != "user_id"
                    })
                    environment["YOYOCLAW_HMAC_ACCESS_KEY"] = missing
                    environment["YOYOCLAW_HMAC_CLIENT_ID"] = missing
                with mock.patch.dict(os.environ, environment, clear=True):
                    config = YoYoClawConfig.from_environment()
                self.assertTrue(config.configured)
                self.assertEqual(config.user_id, "override-user")
                for field in self.defaults.__dataclass_fields__:
                    if field != "user_id":
                        self.assertEqual(getattr(config, field), getattr(self.defaults, field))

    def test_unreadable_environment_field_does_not_discard_other_overrides(self):
        def getenv(name, default):
            if name == "YOYOCLAW_ROOT_SECRET":
                raise OSError("environment unavailable")
            return "override-user" if name == "YOYOCLAW_USER_ID" else default

        with mock.patch("tools.ai.yoyoclaw_client.os.getenv", side_effect=getenv):
            config = YoYoClawConfig.from_environment()
        self.assertEqual(config.root_secret, self.defaults.root_secret)
        self.assertEqual(config.user_id, "override-user")
        self.assertTrue(config.configured)

    def test_original_script_names_take_precedence_over_short_aliases(self):
        environment = {"YOYOCLAW_ACCESS_KEY": "short-key", "YOYOCLAW_CLIENT_ID": "short-client"}
        with mock.patch.dict(os.environ, environment, clear=True):
            config = YoYoClawConfig.from_environment()
            self.assertEqual(config.access_key, "short-key")
            self.assertEqual(config.client_id, "short-client")
            with mock.patch.dict(os.environ, {
                "YOYOCLAW_HMAC_ACCESS_KEY": "script-key", "YOYOCLAW_HMAC_CLIENT_ID": "script-client",
            }):
                config = YoYoClawConfig.from_environment()
        self.assertEqual(config.access_key, "script-key")
        self.assertEqual(config.client_id, "script-client")

    def test_windows_uses_hardware_serial_only_without_an_override(self):
        self.device_identity.resolve.return_value = ("hardware-serial", "")
        with mock.patch("tools.ai.yoyoclaw_client.sys.platform", "win32"):
            with mock.patch.dict(os.environ, {"YOYOCLAW_SERIAL_NUMBER": " configured-serial "}, clear=True):
                prepare_yoyoclaw_device_identity()
                self.assertEqual(YoYoClawConfig.from_environment().serial_number, "configured-serial")
            self.device_identity.start.assert_not_called()
            self.device_identity.resolve.assert_not_called()
            with mock.patch.dict(os.environ, {}, clear=True):
                self.assertEqual(YoYoClawConfig.from_environment().serial_number, "hardware-serial")
                self.device_identity.resolve.return_value = ("", "device_identity_record_invalid")
                transport = _TransportSession([])
                client = YoYoClawClient(session=transport)
                self.assertFalse(client.config.configured)
                with self.assertRaises(YoYoClawError) as raised:
                    client.login()
                self.assertEqual(raised.exception.code, DEVICE_IDENTITY_ERROR)
                self.assertIn("device_identity_record_invalid", str(raised.exception))
                self.assertEqual(transport.requests, [])

    def test_authentication_failure_preserves_environment_credentials(self):
        session = _TransportSession([_TransportResponse(403, {"code": "access_denied"})])
        with mock.patch.dict(os.environ, {"YOYOCLAW_HMAC_ACCESS_KEY": "rejected-key"}, clear=True):
            client = YoYoClawClient(session=session)
        with mock.patch.object(client, "_login_payload", return_value={}):
            with self.assertRaises(YoYoClawError) as raised:
                client.login()
        self.assertEqual(raised.exception.category, "authentication")
        self.assertEqual(len(session.requests), 1)
        self.assertEqual(session.requests[0][2]["headers"]["X-HMAC-ACCESS-KEY"], "rejected-key")
        self.assertEqual(client.config.access_key, "rejected-key")
        self.assertFalse(client.authenticated)


@unittest.skipUnless(os.name == "nt", "Windows persistence and interprocess locking")
class YoYoClawWindowsIdentityTests(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.local = Path(directory.name)
        self.path = self.local / "HonorForgeStudio/YOYOClaw/device-identity.json"
        env = mock.patch.dict(os.environ, {"LOCALAPPDATA": str(self.local), "YOYOCLAW_SERIAL_NUMBER": ""})
        env.start()
        self.addCleanup(env.stop)
        reader = mock.patch("tools.ai.yoyoclaw_client._read_windows_serial_number", return_value="")
        self.read_serial = reader.start()
        self.addCleanup(reader.stop)

    def test_hardware_and_random_identity_survive_restart(self):
        for supplied in ("SYNTHETIC-HARDWARE-42", ""):
            with self.subTest(supplied=supplied):
                self.path.unlink(missing_ok=True)
                self.read_serial.reset_mock(return_value=True)
                self.read_serial.return_value = supplied
                value, failure = _WindowsDeviceIdentity().resolve()
                self.assertFalse(failure)
                if supplied:
                    self.assertEqual(value, supplied)
                else:
                    self.assertRegex(value, r"^[A-Z0-9]{16}$")
                    self.assertRegex(value, r"[A-Z]")
                    self.assertRegex(value, r"[0-9]")
                self.assertEqual(json.loads(self.path.read_text(encoding="utf-8")),
                                 {"version": 1, "serial_number": value})
                self.read_serial.return_value = "OTHER-READABLE-HARDWARE"
                self.assertEqual(_WindowsDeviceIdentity().resolve(), (value, ""))
                self.read_serial.assert_called_once()

    def test_background_start_shares_pending_identity(self):
        entered = threading.Event()
        release = threading.Event()

        def slow_hardware():
            entered.set()
            release.wait(3)
            return "SYNTHETIC-HARDWARE-42"

        self.read_serial.side_effect = slow_hardware
        identity = _WindowsDeviceIdentity()
        with mock.patch("tools.ai.yoyoclaw_client._WINDOWS_DEVICE_IDENTITY", identity):
            prepare_yoyoclaw_device_identity()
            try:
                self.assertTrue(entered.wait(2))
                pending = identity.start()
                self.assertFalse(pending.done())
                self.assertIs(pending, identity.start())
                factory = mock.Mock(side_effect=AssertionError("availability must not construct the client"))
                gateway = YoYoClawModelProviderGateway(factory, availability_probe=YoYoClawConfig.availability_hint)
                self.assertEqual(gateway.model_generation_available(), YoYoClawConfig.defaults().configured)
                self.assertFalse(pending.done())
                factory.assert_not_called()
            finally:
                release.set()
            self.assertEqual(YoYoClawConfig.from_environment().serial_number, "SYNTHETIC-HARDWARE-42")
        self.read_serial.assert_called_once()

    def test_corrupt_record_and_failed_publish_do_not_supply_identity(self):
        self.path.parent.mkdir(parents=True)
        self.path.write_bytes(b"invalid")
        self.assertEqual(_WindowsDeviceIdentity().resolve(), ("", "device_identity_record_invalid"))
        self.assertEqual(self.path.read_bytes(), b"invalid")
        self.read_serial.assert_not_called()
        self.path.unlink()
        with mock.patch("tools.ai.yoyoclaw_client.os.replace", side_effect=PermissionError):
            self.assertEqual(_WindowsDeviceIdentity().resolve(), ("", "device_identity_storage_unavailable"))
        self.assertFalse(self.path.exists())
        self.assertEqual(list(self.path.parent.glob("*.tmp")), [])

    def test_concurrent_windows_processes_publish_only_one_identity(self):
        command = [sys.executable, "-c", """
from pathlib import Path
import time
import sys
from tools.ai import yoyoclaw_client as client
path, marker = map(Path, sys.argv[1:])
while not marker.exists():
    time.sleep(0.01)
def hardware():
    time.sleep(0.25)
    return ''
client._read_windows_serial_number = hardware
print(client._load_or_create_device_serial(path))
""", str(self.path), str(self.local / "start")]
        with subprocess.Popen(command, stdout=subprocess.PIPE, text=True) as first, \
                subprocess.Popen(command, stdout=subprocess.PIPE, text=True) as second:
            (self.local / "start").touch()
            results = [process.communicate(timeout=15)[0].strip() for process in (first, second)]
            self.assertEqual((first.returncode, second.returncode), (0, 0))
        self.assertEqual(results[0], results[1])
        self.assertRegex(results[0], r"^[A-Z0-9]{16}$")
        self.assertEqual(json.loads(self.path.read_text(encoding="utf-8"))["serial_number"], results[0])


class YoYoClawCatalogTests(unittest.TestCase):
    def test_numeric_versions_select_the_same_default_for_single_and_four_view_inputs(self):
        client = _FakeYoYoClawClient(geometry_default="Hy-3D-3.9-YOYO", geometry_models=[
            {"name": "Hy-3D-3.9-YOYO"}, {"name": "Hy-3D-3.10-YOYO"},
            {"name": "Hy-3D-4.1-Texture"}, {"name": "Hy-3D-5.0-YOYO", "available": False},
        ])
        gateway = YoYoClawModelProviderGateway(lambda: client)
        model = GEOMETRY_LIBRARY + "/Hy-3D-3.10-YOYO"
        self.assertEqual(gateway.catalog(GEOMETRY_ROLE)["default_model"], model)
        for source in ("image", "multiview"):
            capability = gateway.geometry_capability(source)
            self.assertTrue(capability["available"])
            self.assertEqual(capability["model"], model)
            self.assertEqual(capability["reason"], "")
        self.assertTrue(gateway.catalog(GEOMETRY_ROLE)["single_image"])
        self.assertTrue(gateway.catalog(GEOMETRY_ROLE)["named_four_view"])

    def test_geometry_payload_keeps_named_views_and_uses_supplier_default_faces(self):
        client = YoYoClawClient(session=_TransportSession([]))
        client._submit_3d_payload = mock.Mock(return_value="fixture-task")
        with tempfile.TemporaryDirectory() as directory:
            views = {}
            for view in ("right", "back", "front", "left"):
                path = Path(directory) / (view + ".png")
                path.write_bytes(b"\x89PNG\r\n\x1a\n" + view.encode())
                views[view] = path
            for mask in range(8):
                selected = ["front"] + [v for slot,v in enumerate(("left","back","right")) if mask & (1 << slot)]
                source = {v:views[v] for v in reversed(selected)}
                task = (client.submit_multiview_3d("fixture-model", source) if len(source) > 1
                        else client.submit_3d("fixture-model", source["front"]))
                self.assertEqual(task, "fixture-task")
                payload = client._submit_3d_payload.call_args.args[0]
                self.assertEqual(set(payload), {"model", "image_base64", "multi_view_images"} if len(source) > 1
                                 else {"model", "image_base64"})
                self.assertEqual(base64.b64decode(payload["image_base64"]), views["front"].read_bytes())
                self.assertEqual([row["view_type"] for row in payload.get("multi_view_images", [])],
                                 [v for v in ("left", "right", "back") if v in source])
                for row in payload.get("multi_view_images", []):
                    self.assertEqual(base64.b64decode(row["view_image_base64"]), views[row["view_type"]].read_bytes())
                client._submit_3d_payload.assert_called_once()
                client._submit_3d_payload.reset_mock()
            with self.assertRaises(YoYoClawError):
                client.submit_multiview_3d("fixture-model", {"front": views["front"]})
            for mask in range(8):
                selected = ["front"] + [v for slot, v in enumerate(("left", "back", "right")) if mask & (1 << slot)]
                for missing in selected:
                    with self.subTest(selected=selected, missing=missing):
                        original = views[missing].read_bytes()
                        views[missing].unlink()
                        try:
                            with self.assertRaises(YoYoClawError):
                                if len(selected) == 1:
                                    client.submit_3d("fixture-model", views["front"])
                                else:
                                    client.submit_multiview_3d("fixture-model", {v: views[v] for v in selected})
                            client._submit_3d_payload.assert_not_called()
                        finally:
                            views[missing].write_bytes(original)

    def test_geometry_does_not_guess_size_limits_or_repeat_a_rejected_create(self):
        client = YoYoClawClient(session=_TransportSession([]))
        client.api = mock.Mock(side_effect=YoYoClawError("Payload rejected", code="provider_http_error", status=413))
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "large.png"
            path.write_bytes(b"\x89PNG\r\n\x1a\n" + b"x" * (6 * 1024 * 1024))
            for views in (None, {view: path for view in ("front", "left", "right", "back")}):
                client.api.reset_mock()
                with self.assertRaises(YoYoClawError) as caught:
                    (client.submit_multiview_3d("fixture-model", views) if views else
                     client.submit_3d("fixture-model", path))
                self.assertEqual(caught.exception.status, 413)
                client.api.assert_called_once()
                self.assertGreater(len(client.api.call_args.args[2]["image_base64"]), 6 * 1024 * 1024)

    def test_image_catalog_keeps_its_default_and_geometry_picks_newest_without_losing_valid_old_models(self):
        client = _FakeYoYoClawClient(
            image_models=[
                {"name": "Qwen-Image-3.0-PC-YOYO"},
                {"name": "Qwen-Image-3.1-PC-YOYO"},
                {"name": "Doubao-Seedream-5.0-Pro-PC-YOYO", "default": True},
                {"name": "qwen-image-disabled", "available": False},
                {"name": "qwen-image-maintenance", "status": "maintenance"},
            ],
            geometry_models=[
                {"name": "Hy-3D-3.1-PC-YOYO"},
                {"name": "Hy-3D-3.2-PC-YOYO"},
                {"name": "Hy-3D-Texture-PC-YOYO", "default": True},
                {"name": "hy-3d-3.1-disabled", "enabled": False},
                {"name": "hy-3d-3.1-offline", "state": "offline"},
            ],
        )
        gateway = YoYoClawModelProviderGateway(lambda: client)

        image = gateway.catalog(IMAGE_ROLE)
        geometry = gateway.catalog(GEOMETRY_ROLE)

        self.assertEqual(image["state"], "ready")
        self.assertEqual([item["id"] for item in image["models"]], [
            PREFERRED_IMAGE_MODEL,
            "image-model-library/Qwen-Image-3.1-PC-YOYO",
            "image-model-library/Doubao-Seedream-5.0-Pro-PC-YOYO",
        ])
        self.assertEqual(image["default_model"], PREFERRED_IMAGE_MODEL)
        self.assertEqual([item["id"] for item in geometry["models"]], ["3d-model-library/Hy-3D-3.2-PC-YOYO"])
        self.assertEqual(geometry["default_model"], "3d-model-library/Hy-3D-3.2-PC-YOYO")
        self.assertEqual(geometry["admitted_models"], ["3d-model-library/Hy-3D-3.1-PC-YOYO", geometry["default_model"]])

    def test_image_catalog_never_substitutes_for_missing_qwen_default(self):
        client = _FakeYoYoClawClient(
            image_models=[
                {"name": "Qwen-Image-3.1-PC-YOYO"},
                {"name": "Qwen-Image-4.0-PC-YOYO"},
            ],
            image_default="Qwen-Image-3.1-PC-YOYO",
            geometry_models=[
                {"name": "Hy-3D-3.0-PC-YOYO"},
                {"name": "Hy-3D-3.2-PC-YOYO"},
                {"name": "Hy-3D-Texture-PC-YOYO"},
            ],
        )
        gateway = YoYoClawModelProviderGateway(lambda: client)

        image = gateway.catalog(IMAGE_ROLE)
        geometry = gateway.catalog(GEOMETRY_ROLE)

        self.assertEqual(image["state"], "ready")
        self.assertEqual(image["default_model"], "")
        self.assertEqual(len(image["models"]), 2)
        self.assertEqual(geometry["default_model"], "3d-model-library/Hy-3D-3.2-PC-YOYO")

    def test_image_catalog_can_be_ready_without_a_default_while_geometry_fails_closed(self):
        client = _FakeYoYoClawClient(
            image_models=[{"name": "Doubao-Seedream-5.0-Pro-PC-YOYO"}],
            geometry_models=[{"name": "Hy-3D-Texture-PC-YOYO"}, {"name": "other-3d"}],
        )
        gateway = YoYoClawModelProviderGateway(lambda: client)

        image = gateway.catalog(IMAGE_ROLE)
        self.assertEqual(image["state"], "ready")
        self.assertEqual([item["id"] for item in image["models"]],
                         ["image-model-library/Doubao-Seedream-5.0-Pro-PC-YOYO"])
        self.assertEqual(image["default_model"], "")
        geometry = gateway.catalog(GEOMETRY_ROLE)
        self.assertEqual(geometry["state"], "empty")
        self.assertEqual(geometry["models"], [])
        self.assertEqual(geometry["default_model"], "")
        self.assertEqual(geometry["error"]["code"], "compatible_model_unavailable")

    def test_unconfigured_and_empty_catalogs_are_safe(self):
        unconfigured = YoYoClawModelProviderGateway(
            lambda: _FakeYoYoClawClient(configured=False)
        ).catalog(IMAGE_ROLE)
        self.assertEqual(unconfigured["state"], "not_configured")
        self.assertEqual(unconfigured["models"], [])

        empty = YoYoClawModelProviderGateway(
            lambda: _FakeYoYoClawClient(configured=True)
        ).catalog(GEOMETRY_ROLE)
        self.assertEqual(empty["state"], "empty")
        self.assertEqual(empty["models"], [])


class YoYoClawGenerationTests(unittest.TestCase):
    def test_three_image_models_build_ordered_zero_to_three_reference_payloads(self):
        with tempfile.TemporaryDirectory() as directory:
            references = []
            for index in range(3):
                path = Path(directory) / f"reference-{index}.png"
                path.write_bytes(b"\x89PNG\r\n\x1a\n" + bytes([index]))
                references.append(path)
            models = {
                "doubao": "image-model-library/Doubao-Seedream-5.0-Pro-PC-YOYO",
                "hy": "image-model-library/Hy-Image-3.0-PC-YOYO",
                "qwen": "image-model-library/Qwen-Image-3.0-PC-YOYO",
            }
            for count in range(4):
                paths = tuple(references[:count])
                encoded = ["data:image/png;base64," + base64.b64encode(path.read_bytes()).decode("ascii")
                           for path in paths]
                for profile, model in models.items():
                    with self.subTest(profile=profile, count=count):
                        payload = _image_generation_payload(model, "same object", paths)
                        self.assertEqual(payload["model"], model)
                        if profile == "doubao":
                            self.assertEqual(payload["size"], "1024x1024")
                            self.assertEqual(payload.get("image"), None if not encoded else
                                             encoded[0] if count == 1 else encoded)
                            self.assertFalse(payload["watermark"])
                        elif profile == "hy":
                            self.assertEqual(payload["size"], "768x1024")
                            self.assertEqual(payload.get("images"), encoded if encoded else None)
                            self.assertTrue(payload["revise"])
                        else:
                            content = payload["input"]["messages"][0]["content"]
                            self.assertEqual(content[:-1], [{"image": value} for value in encoded])
                            self.assertEqual(content[-1], {"text": "same object"})
                            self.assertEqual(payload["parameters"]["size"], "768*1024")
                            self.assertEqual(payload["parameters"]["n"], 1)

            with self.assertRaises(YoYoClawError):
                _image_generation_payload(models["qwen"], "same object", tuple(references + [references[0]]))

    def test_only_explicit_failed_status_authorizes_replacing_the_same_task(self):
        for code, terminal in (("provider_task_failed", True), ("provider_timeout", False),
                               ("provider_connection_failed", False)):
            with self.subTest(code=code):
                client = mock.Mock()
                client.wait_3d.side_effect = YoYoClawError("provider response", code=code)
                gateway = YoYoClawModelProviderGateway(lambda: client)
                with self.assertRaises(ProviderGatewayError) as raised:
                    gateway.wait_for_task("saved-task", model_id="hy-3d-3.1-yoyo")
                self.assertEqual(raised.exception.terminal, terminal)
                self.assertEqual(raised.exception.task_id, "saved-task")
                client.submit_3d.assert_not_called()

    def test_image_generation_validates_whitelist_and_keeps_existing_output_path(self):
        client = _FakeYoYoClawClient(image_models=[{"name": "qwen-image-2.0"}])
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory) / "design.png"
            result = generate_design_image(
                "qwen-image-2.0", "a printable vase", output,
                client_factory=lambda: client,
            )
            self.assertTrue(output.exists())
            self.assertEqual(output.read_bytes(), b"PNG")

        self.assertEqual(result, output)
        self.assertEqual(client.generate_calls[0][0], "image-model-library/qwen-image-2.0")

        with self.assertRaises(YoYoClawError) as raised:
            generate_design_image(
                "missing-image-model", "a vase", output,
                client_factory=lambda: client,
            )
        self.assertEqual(raised.exception.code, "model_unavailable")

    def test_geometry_requires_confirmed_2d_image_and_explicit_authorization(self):
        client = _FakeYoYoClawClient(geometry_models=[{"name": "hy-3d-3.1-yoyo"}])
        gateway = YoYoClawModelProviderGateway(lambda: client)

        with self.assertRaises(ProviderGatewayError) as raised:
            gateway.start_or_reuse_model_task(
                ModelTaskRequest(source="text", model_id="hy-3d-3.1-yoyo")
            )
        self.assertEqual(raised.exception.code, "invalid_model_request")
        self.assertEqual(client.submit_calls, [])

        with tempfile.TemporaryDirectory() as directory:
            reference = Path(directory) / "confirmed-design.png"
            reference.write_bytes(b"confirmed design")
            request = ModelTaskRequest(
                source="image", image_path=reference, model_id="hy-3d-3.1-yoyo"
            )

            with self.assertRaises(ProviderGatewayError) as raised:
                gateway.start_or_reuse_model_task(request)
            self.assertEqual(raised.exception.code, "authorization_required")
            self.assertEqual(client.submit_calls, [])

            authorization = PaidTaskAuthorization.confirmed("job-1:model:1", "yoyoclaw")
            result = gateway.start_or_reuse_model_task(request, authorization=authorization)

        self.assertEqual(result.task_id, "yoyoclaw-task-1")
        self.assertFalse(result.reused)
        self.assertEqual(len(client.submit_calls), 1)
        self.assertTrue(authorization.consumed)

    def test_existing_remote_task_is_reused_and_ambiguous_submission_is_reported(self):
        client = _FakeYoYoClawClient(
            geometry_models=[{"name": "hy-3d-3.1-yoyo"}],
            submit=YoYoClawError(
                "request accepted but response was lost",
                code="provider_connection_failed", category="network", ambiguous=True,
            ),
        )
        gateway = YoYoClawModelProviderGateway(lambda: client)
        reused = gateway.start_or_reuse_model_task(
            ModelTaskRequest(source="image"), existing_task_id="remote-task-42"
        )
        self.assertTrue(reused.reused)
        self.assertEqual(reused.task_id, "remote-task-42")
        self.assertEqual(client.submit_calls, [])

        with tempfile.TemporaryDirectory() as directory:
            reference = Path(directory) / "confirmed-design.png"
            reference.write_bytes(b"confirmed design")
            authorization = PaidTaskAuthorization.confirmed("job-2:model:1", "yoyoclaw")
            with self.assertRaises(ProviderGatewayError) as raised:
                gateway.start_or_reuse_model_task(
                    ModelTaskRequest(
                        source="image", image_path=reference, model_id="hy-3d-3.1-yoyo"
                    ),
                    authorization=authorization,
                )

        self.assertTrue(raised.exception.ambiguous)
        self.assertEqual(raised.exception.code, "provider_connection_failed")
        self.assertTrue(authorization.consumed)
        self.assertEqual(len(client.submit_calls), 1)


class YoYoClawTransportTests(unittest.TestCase):
    def test_download_reports_bytes_and_keeps_unknown_or_encoded_lengths_unknown(self):
        for headers, expected in (({"Content-Length": "4"}, 4), ({}, None),
                                  ({"Content-Length": "4", "Content-Encoding": "gzip"}, None)):
            with self.subTest(headers=headers), tempfile.TemporaryDirectory() as directory:
                response = _TransportResponse(200, {}, chunks=(b"ab", b"cd"), headers=headers)
                client = YoYoClawClient(session=_TransportSession([], download_response=response))
                reports = []
                destination = Path(directory) / "model.glb"
                client.download_result_artifact({"data": [{"url": "https://cdn.example.invalid/model.glb"}]},
                    destination, 4, progress=lambda received, total: reports.append((received, total)))
                self.assertEqual(destination.read_bytes(), b"abcd")
                self.assertEqual(reports, [(0, expected), (2, expected), (4, expected)])

    def test_download_failure_never_reports_a_complete_file(self):
        response = _TransportResponse(200, {}, chunks=(b"abc", b"def"), headers={"Content-Length": "6"})
        client = YoYoClawClient(session=_TransportSession([], download_response=response))
        reports = []
        with tempfile.TemporaryDirectory() as directory:
            destination = Path(directory) / "model.glb"
            with self.assertRaises(YoYoClawError):
                client.download("https://cdn.example.invalid/model.glb", destination, 4,
                                progress=lambda received, total: reports.append((received, total)))
            self.assertEqual(reports, [(0, 6), (3, 6)])
            self.assertFalse(destination.exists())
            self.assertFalse(destination.with_name("model.glb.part").exists())

    def test_transport_auth_catalog_generation_poll_and_download(self):
        session = _TransportSession([
            _TransportResponse(200, {"code": "OK", "data": {
                "access_token": "access-token", "refresh_token": "refresh-token", "expires_in": 3600,
            }}),
            _TransportResponse(200, {"code": "OK", "data": {
                "models": [{"name": "Qwen-Image-3.0-PC-YOYO"}], "default_model": "Qwen-Image-3.0-PC-YOYO",
            }}),
            _TransportResponse(200, {"code": "OK", "data": {
                "data": [{"url": "https://cdn.example.invalid/design.png"}],
            }}),
            _TransportResponse(200, {"code": "OK", "data": {"id": "task-1"}}),
            _TransportResponse(200, {"code": "OK", "data": {"status": "running", "progress": 25}}),
            _TransportResponse(200, {"code": "OK", "data": {
                "status": "completed", "data": [{"url": "https://cdn.example.invalid/model.glb"}],
            }}),
        ], _TransportResponse(200, {}, chunks=(b"gl", b"b")))
        client = YoYoClawClient(
            _configured_yoyoclaw_config(), session=session, monotonic=lambda: 0.0,
            sleep=lambda _seconds: None,
        )

        catalog = client.whitelist_catalog(IMAGE_LIBRARY)
        self.assertEqual(catalog["models"][0]["name"], "Qwen-Image-3.0-PC-YOYO")
        self.assertEqual(catalog["default_model"], "Qwen-Image-3.0-PC-YOYO")
        self.assertEqual(client.generate_image("image-model-library/Qwen-Image-3.0-PC-YOYO", "a vase"),
                         "https://cdn.example.invalid/design.png")
        with tempfile.TemporaryDirectory() as directory:
            reference = Path(directory) / "confirmed.png"
            reference.write_bytes(b"confirmed-design")
            self.assertEqual(client.submit_3d("3d-model-library/hy-3d-3.1", reference), "task-1")

            progress = []
            result = client.wait_3d(
                "3d-model-library/hy-3d-3.1", "task-1", progress=progress.append,
                timeout=10, interval=0,
            )
            self.assertEqual(result["status"], "completed")
            self.assertEqual(progress, [25])

            destination = Path(directory) / "model.glb"
            self.assertEqual(client.download("https://cdn.example.invalid/model.glb", destination, 4), destination)
            self.assertEqual(destination.read_bytes(), b"glb")

        self.assertEqual(len(session.requests), 6)
        login_method, login_url, login_kwargs = session.requests[0]
        self.assertEqual((login_method, login_url), ("POST", "https://yoyoclaw.example.invalid/yoyoclaw/auth/login"))
        self.assertIn("X-HMAC-SIGNATURE", login_kwargs["headers"])
        self.assertEqual(login_kwargs["headers"]["X-HMAC-ACCESS-KEY"], "access-key")
        self.assertEqual(login_kwargs["headers"]["X-Client-ID"], "client-id")
        self.assertEqual(set(json.loads(login_kwargs["data"])),
                         {"device_name_ciphertext", "sn_ciphertext", "user_id_ciphertext"})
        self.assertTrue(session.gets[0][0].endswith("/model.glb"))

    def test_transport_rejects_unsafe_download_urls(self):
        client = YoYoClawClient(_configured_yoyoclaw_config(), session=_TransportSession([]))
        with tempfile.TemporaryDirectory() as directory:
            with self.assertRaises(YoYoClawError) as raised:
                client.download("file:///secret/model.glb", Path(directory) / "model.glb", 100)
        self.assertEqual(raised.exception.code, "unsafe_artifact")


class YoYoClawSharedAuthenticationTests(unittest.TestCase):
    def test_concurrent_clients_share_one_login_and_one_refresh(self):
        clock = _Clock()
        config = _configured_yoyoclaw_config()
        auth = YoYoClawAuthentication()
        libraries = ("model-library", IMAGE_LIBRARY, GEOMETRY_LIBRARY)

        for operation, payload, current_access in (
            ("login", {"access_token": "first", "refresh_token": "first-refresh", "expires_in": 120}, "first"),
            ("refresh", {"access_token": "second", "refresh_token": "rotated-refresh", "expires_in": 120}, "second"),
        ):
            with self.subTest(operation=operation):
                seen = []
                starts = threading.Event()
                joined = threading.Event()
                release = threading.Event()

                class Session:
                    def request(self, method, url, **kwargs):
                        seen.append((method, url, kwargs))
                        if url.endswith(f"/auth/{operation}"):
                            starts.set()
                            if not release.wait(5):
                                raise AssertionError("authentication owner was not released")
                            return _TransportResponse(200, payload)
                        self_test.assertEqual(method, "GET")
                        return _TransportResponse(200, {"models": []})

                self_test = self
                clients = [YoYoClawClient(config, authentication=auth, session=Session(), monotonic=clock.monotonic)
                           for _ in libraries]
                with ThreadPoolExecutor(max_workers=3) as pool:
                    owner = pool.submit(clients[0].whitelist_catalog, libraries[0])
                    try:
                        self.assertTrue(starts.wait(5))
                        flight = clients[0]._auth.pending
                        wait_result = flight.result

                        def observe_wait(*args, **kwargs):
                            joined.set()
                            return wait_result(*args, **kwargs)

                        with mock.patch.object(flight, "result", side_effect=observe_wait):
                            waiters = [pool.submit(client.whitelist_catalog, library)
                                       for client, library in zip(clients[1:], libraries[1:])]
                            self.assertTrue(joined.wait(5))
                            release.set()
                            for waiter in waiters:
                                waiter.result(timeout=5)
                        owner.result(timeout=5)
                    finally:
                        release.set()
                requests = [(method, url, kwargs) for method, url, kwargs in seen if method == "POST"]
                self.assertEqual(len(requests), 1)
                self.assertTrue(requests[0][1].endswith(f"/auth/{operation}"))
                if operation == "refresh":
                    self.assertEqual(json.loads(requests[0][2]["data"]), {"refresh_token": "first-refresh"})
                    self.assertEqual(clients[0]._auth.tokens.refresh, "rotated-refresh")
                self.assertEqual([kw["headers"]["Authorization"] for method, _, kw in seen if method == "GET"],
                                 [f"Bearer {current_access}"] * len(libraries))
                clock.now += 60

    def test_refresh_errors_clear_only_the_matching_identity(self):
        from tools.ai.yoyoclaw_client import requests

        for failed in (
            _TransportResponse(400, {"code": "bad_request"}),
            _TransportResponse(401, {"code": "denied"}),
            _TransportResponse(429, {"code": "limited"}),
            _TransportResponse(502, ValueError("no JSON")),
            _TransportResponse(200, {"code": "service_error"}),
            _TransportResponse(200, {"refresh_token": "missing-access-token"}),
            requests.ConnectionError("network"),
            requests.Timeout("timeout"),
        ):
            with self.subTest(failed=failed):
                auth = YoYoClawAuthentication()
                config = _configured_yoyoclaw_config()
                other = auth.state_for(replace(config, base_url="https://another.invalid"))
                other.tokens = _Tokens("other-access", "other-refresh", 100)
                session = _TransportSession([failed, _TransportResponse(200, {"access_token": "recovered"})])
                first = YoYoClawClient(config, authentication=auth, session=session)
                second = YoYoClawClient(config, authentication=auth, session=session)
                first._auth.tokens = _Tokens("expired", "refresh", 0)
                with self.assertRaises(YoYoClawError):
                    first.login()
                self.assertIsNone(first._auth.tokens)
                self.assertEqual(other.tokens.access, "other-access")
                self.assertEqual(len(session.requests), 1)
                self.assertTrue(session.requests[0][1].endswith("/auth/refresh"))
                with ThreadPoolExecutor(max_workers=2) as pool:
                    for result in (pool.submit(first.login), pool.submit(second.login)):
                        result.result(timeout=5)
                self.assertEqual(len(session.requests), 2)
                self.assertTrue(session.requests[1][1].endswith("/auth/login"))
                self.assertEqual(second._auth.tokens.access, "recovered")

    def test_waiting_client_times_out_without_clearing_refresh_tokens(self):
        config = _configured_yoyoclaw_config()
        client = YoYoClawClient(config, session=_TransportSession([]))
        original = client._auth.tokens = _Tokens("expired", "refresh", 0)
        flight = client._auth.pending = Future()
        with self.assertRaises(YoYoClawError) as raised:
            client.login(deadline=client._monotonic() + 0.01)
        self.assertEqual(raised.exception.code, "provider_timeout")
        self.assertIs(client._auth.tokens, original)
        self.assertIs(client._auth.pending, flight)
        self.assertFalse(flight.done())

    def test_waiting_client_times_out_without_cancelling_shared_login(self):
        config = _configured_yoyoclaw_config()
        auth = YoYoClawAuthentication()
        client = YoYoClawClient(config, authentication=auth, session=_TransportSession([]))
        flight = client._auth.pending = Future()
        with self.assertRaises(YoYoClawError) as raised:
            client.login(deadline=client._monotonic() + 0.02)
        self.assertEqual(raised.exception.code, "provider_timeout")
        self.assertIs(client._auth.pending, flight)
        self.assertFalse(flight.done())

    def test_identity_and_provider_configuration_isolate_cached_tokens(self):
        config = _configured_yoyoclaw_config()
        auth = YoYoClawAuthentication()
        for i, candidate in enumerate((config, replace(config, serial_number="sn-2"),
                                        replace(config, user_id="user-2"), replace(config, client_id="client-2"),
                                        replace(config, hmac_secret="secret-2"),
                                        replace(config, base_url="https://other.example.invalid"))):
            session = _TransportSession([_TransportResponse(200, {"access_token": f"token-{i}"}),
                                         _TransportResponse(200, {"models": []})])
            YoYoClawClient(candidate, authentication=auth, session=session).whitelist_catalog(IMAGE_LIBRARY)
            self.assertTrue(session.requests[0][1].endswith("/auth/login"))
            self.assertEqual(session.requests[1][2]["headers"]["Authorization"], f"Bearer token-{i}")

    def test_rejected_generation_expires_token_for_next_operation_without_replaying(self):
        config = _configured_yoyoclaw_config()
        auth = YoYoClawAuthentication()
        session = _TransportSession([
            _TransportResponse(200, {"access_token": "first", "refresh_token": "refresh"}),
            _TransportResponse(401, {"code": "invalid_token"}),
            _TransportResponse(200, {"access_token": "second"}),
            _TransportResponse(200, {"models": []}),
        ])
        client = YoYoClawClient(config, authentication=auth, session=session)
        with self.assertRaises(YoYoClawError):
            client.api("POST", "/yoyoclaw/model/chat/completions", {}, creation=True)
        self.assertEqual(len(session.requests), 2)
        YoYoClawClient(config, authentication=auth, session=session).whitelist_catalog(IMAGE_LIBRARY)
        self.assertTrue(session.requests[2][1].endswith("/auth/refresh"))
        self.assertEqual(session.requests[3][2]["headers"]["Authorization"], "Bearer second")


class YoYoClawTaskQueryTests(unittest.TestCase):
    def client(self, responses, *, authenticated=True):
        clock = _Clock()
        session = _TransportSession(responses)
        client = YoYoClawClient(
            _configured_yoyoclaw_config(), session=session,
            monotonic=clock.monotonic, sleep=clock.sleep,
        )
        if authenticated:
            client._auth.tokens = _Tokens("private-access-token", "", 3540)
        return client, session, clock

    @staticmethod
    def completed():
        return _TransportResponse(200, {"code": "OK", "data": {"status": "completed"}})

    def test_non_json_and_network_errors_recover_using_only_the_same_task_get(self):
        from tools.ai.yoyoclaw_client import requests

        for failure in (
            _TransportResponse(200, ValueError("private response body")),
            _TransportResponse(503, ValueError("private response body")),
            _TransportResponse(429, {"code": "too_many_requests"}),
            requests.ConnectionError("private connection detail"),
            requests.Timeout("private timeout detail"),
        ):
            with self.subTest(failure=type(failure).__name__):
                client, session, clock = self.client([failure, self.completed()])
                result = client.wait_3d("3d-model-library/test-model", "saved-task")
                self.assertEqual(result["status"], "completed")
                self.assertEqual(clock.sleeps, [2])
                self.assertEqual([r[0] for r in session.requests], ["GET", "GET"])
                self.assertEqual(session.requests[0][1], session.requests[1][1])
                self.assertIn("/tasks/saved-task?", session.requests[0][1])
                self.assertEqual(session.gets, [])

    def test_consecutive_failure_budget_is_bounded_and_exhaustion_preserves_http_status(self):
        client, session, clock = self.client([
            _TransportResponse(503, ValueError("not JSON")) for _ in range(4)
        ])
        with self.assertRaises(YoYoClawError) as raised:
            client.wait_3d("model", "saved-task")
        self.assertEqual(clock.sleeps, [2, 4, 8])
        self.assertEqual(len(session.requests), 4)
        self.assertEqual(raised.exception.status, 503)
        self.assertEqual(raised.exception.category, "network")
        self.assertTrue(raised.exception.retryable)
        self.assertFalse(raised.exception.ambiguous)
        self.assertIn("resume the existing task", str(raised.exception))

    def test_valid_running_response_resets_consecutive_retry_budget(self):
        client, session, clock = self.client([
            *[_TransportResponse(502, None) for _ in range(3)],
            _TransportResponse(200, {"status": "running", "progress": 45}),
            *[_TransportResponse(504, None) for _ in range(3)],
            self.completed(),
        ])
        progress = []
        self.assertEqual(client.wait_3d("model", "saved-task", progress=progress.append)["status"], "completed")
        self.assertEqual(progress, [45])
        self.assertEqual(clock.sleeps, [2, 4, 8, 10, 2, 4, 8])
        self.assertEqual(len(session.requests), 8)

    def test_authentication_validation_and_terminal_failures_are_not_retried(self):
        for response, category in (
            (_TransportResponse(401, ValueError("not JSON")), "authentication"),
            (_TransportResponse(403, None), "authentication"),
            (_TransportResponse(400, {"code": "bad_request"}), "provider"),
            (_TransportResponse(404, ValueError("not JSON")), "provider"),
            (_TransportResponse(200, {"code": "invalid_model"}), "provider"),
            *[(_TransportResponse(200, {"status": status}), "provider")
              for status in ("failed", "error", "cancelled", "canceled", "expired")],
        ):
            with self.subTest(status=response.status_code, payload_type=type(response._payload).__name__):
                client, session, clock = self.client([response])
                with self.assertRaises(YoYoClawError) as raised:
                    client.wait_3d("model", "saved-task")
                self.assertEqual(raised.exception.category, category)
                self.assertFalse(raised.exception.retryable)
                self.assertEqual(len(session.requests), 1)
                self.assertEqual(clock.sleeps, [])

    def test_terminal_error_messages_redact_credentials_and_sensitive_urls(self):
        message = "token=private-token Authorization: Bearer private-bearer https://user:secret@cdn.example.invalid/failure?token=private-query#private-fragment\n" + "中" * 700
        client, session, clock = self.client([_TransportResponse(200, {"status": "failed", "error": {
            "code": "FailedOperation.InnerError", "message": message}})])
        with self.assertRaises(YoYoClawError) as caught: client.wait_3d("model", "existing-task")
        self.assertLessEqual(len(caught.exception.provider_message), 512)
        for secret in ("private-token", "private-bearer", "private-query", "private-fragment", "user:secret"):
            self.assertNotIn(secret, caught.exception.provider_message)
        self.assertNotIn("\n", caught.exception.provider_message)
        self.assertEqual(len(session.requests), 1)
        self.assertEqual(clock.sleeps, [])

    def test_terminal_failure_preserves_bounded_provider_details_without_retries(self):
        for terminal in ("failed", "error", "cancelled", "canceled", "expired"):
            for code, message in (("FailedOperation.InnerError", "输入图片生成几何失败，请更换图片或重试"),
                                  ("InsufficientBalance", "余额不足"), (None, None), ([], {}),
                                  ("x" * 101, "line\n" + "中" * 600)):
                with self.subTest(terminal=terminal, code=code):
                    client, session, clock = self.client([_TransportResponse(200, {"status": terminal, "error": {"code": code, "message": message}})])
                    with self.assertRaises(YoYoClawError) as caught: client.wait_3d("model", "saved-task")
                    error = caught.exception
                    self.assertEqual(error.code, "provider_task_failed")
                    self.assertFalse(error.retryable)
                    self.assertFalse(error.ambiguous)
                    self.assertLessEqual(len(error.provider_message), 512)
                    self.assertNotIn("\n", error.provider_message)
                    if isinstance(code, str) and len(code) <= 100: self.assertEqual(error.provider_code, code)
                    self.assertEqual(len(session.requests), 1)
                    self.assertEqual(clock.sleeps, [])

    def test_malformed_successful_status_responses_are_retried(self):
        for payload in (None, [], {"data": []}, {"status": " "}, {"status": ["completed"]}):
            with self.subTest(payload=payload):
                client, session, clock = self.client([_TransportResponse(200, payload), self.completed()])
                self.assertEqual(client.wait_3d("model", "saved-task")["status"], "completed")
                self.assertEqual(len(session.requests), 2)
                self.assertEqual(clock.sleeps, [2])

    def test_temporary_authentication_failure_retries_without_generation_submission(self):
        client, session, clock = self.client([
            _TransportResponse(503, ValueError("not JSON")),
            _TransportResponse(200, {"access_token": "private-access-token"}),
            self.completed(),
        ], authenticated=False)
        with mock.patch.object(client, "_login_payload", return_value={}):
            self.assertEqual(client.wait_3d("model", "saved-task")["status"], "completed")
        self.assertEqual(clock.sleeps, [2])
        self.assertEqual([r[0] for r in session.requests], ["POST", "POST", "GET"])
        self.assertTrue(all(r[1].endswith("/auth/login") for r in session.requests[:2]))
        self.assertIn("/tasks/saved-task?", session.requests[2][1])

    def test_temporary_refresh_failure_logs_in_and_continues_same_task(self):
        client, session, clock = self.client([
            _TransportResponse(502, ValueError("not JSON")),
            _TransportResponse(200, {"access_token": "new-access-token"}),
            self.completed(),
        ])
        client._auth.tokens = _Tokens("private-access-token", "private-refresh-token", 0)
        with mock.patch.object(client, "_login_payload", return_value={}):
            self.assertEqual(client.wait_3d("model", "saved-task")["status"], "completed")
        self.assertTrue(session.requests[0][1].endswith("/auth/refresh"))
        self.assertTrue(session.requests[1][1].endswith("/auth/login"))
        self.assertIn("/tasks/saved-task?", session.requests[2][1])
        self.assertEqual(clock.sleeps, [2])

    def test_cancel_during_backoff_and_before_query(self):
        for already_cancelled in (True, False):
            with self.subTest(already_cancelled=already_cancelled):
                client, session, clock = self.client([_TransportResponse(503, None)])
                stop = threading.Event()
                if already_cancelled:
                    stop.set()
                with mock.patch.object(stop, "wait", side_effect=lambda _seconds: stop.set()) as wait:
                    with self.assertRaises(YoYoClawError) as raised:
                        client.wait_3d("model", "saved-task", stop_event=stop)
                    if not already_cancelled:
                        wait.assert_called_once_with(2)
                self.assertEqual(raised.exception.code, "provider_cancelled")
                self.assertEqual(len(session.requests), 0 if already_cancelled else 1)
                self.assertEqual(clock.sleeps, [])

    def test_cancel_while_request_is_in_flight_prevents_further_queries(self):
        client, session, clock = self.client([self.completed()])
        stop = threading.Event()
        request = session.request

        def cancel_in_request(*args, **kwargs):
            stop.set()
            return request(*args, **kwargs)

        session.request = cancel_in_request
        with self.assertRaises(YoYoClawError) as raised:
            client.wait_3d("model", "saved-task", stop_event=stop)
        self.assertEqual(raised.exception.code, "provider_cancelled")
        self.assertEqual(len(session.requests), 1)
        self.assertEqual(clock.sleeps, [])

    def test_expired_deadline_does_not_authenticate_or_query(self):
        client, session, clock = self.client([], authenticated=False)
        with self.assertRaises(YoYoClawError) as raised:
            client.wait_3d("model", "saved-task", timeout=0)
        self.assertEqual(raised.exception.code, "provider_timeout")
        self.assertEqual(session.requests, [])
        self.assertEqual(clock.sleeps, [])

    def test_backoff_and_regular_poll_wait_respect_remaining_deadline(self):
        for response in (_TransportResponse(503, None), _TransportResponse(200, {"status": "running"})):
            with self.subTest(status=response.status_code):
                client, session, clock = self.client([response])
                with self.assertRaises(YoYoClawError) as raised:
                    client.wait_3d("model", "saved-task", timeout=1)
                self.assertEqual(raised.exception.code, "provider_timeout")
                self.assertEqual(clock.sleeps, [1])
                self.assertEqual(len(session.requests), 1)
                self.assertEqual(session.requests[0][2]["timeout"], (0.5, 0.5))

    def test_authentication_uses_query_budget_and_cannot_start_get_after_deadline(self):
        client, session, clock = self.client([
            _TransportResponse(200, {"access_token": "private-access-token"}),
        ], authenticated=False)
        request = session.request

        def slow_auth(*args, **kwargs):
            response = request(*args, **kwargs)
            clock.now += 1
            return response

        session.request = slow_auth
        with mock.patch.object(client, "_login_payload", return_value={}):
            with self.assertRaises(YoYoClawError) as raised:
                client.wait_3d("model", "saved-task", timeout=1)
        self.assertEqual(raised.exception.code, "provider_timeout")
        self.assertEqual(len(session.requests), 1)
        self.assertTrue(session.requests[0][1].endswith("/auth/login"))
        self.assertEqual(session.requests[0][2]["timeout"], (0.5, 0.5))

    def test_failed_generation_submission_remains_single_and_ambiguous(self):
        from tools.ai.yoyoclaw_client import requests

        failures = [_TransportResponse(status, ValueError("not JSON")) for status in (200, 408, 503)]
        failures += [requests.ConnectionError("private connection detail"), requests.Timeout("private timeout detail")]
        failures += [_TransportResponse(200, payload) for payload in ({}, {"id": " "}, {"id": 42}, {"id": []})]
        with tempfile.TemporaryDirectory() as directory:
            paths = {view: Path(directory) / f"{view}.png" for view in ("front", "left", "back", "right")}
            for path in paths.values(): path.write_bytes(b"confirmed-design")
            for mask in range(8):
                selected = {"front": paths["front"], **{view: paths[view]
                    for slot, view in enumerate(("left", "back", "right")) if mask & (1 << slot)}}
                for failure in failures:
                    with self.subTest(views=list(selected), failure=type(failure).__name__):
                        client, session, clock = self.client([failure])
                        with self.assertRaises(YoYoClawError) as raised:
                            if mask == 0: client.submit_3d("model", paths["front"])
                            else: client.submit_multiview_3d("model", selected)
                        self.assertTrue(raised.exception.ambiguous)
                        self.assertFalse(raised.exception.retryable)
                        self.assertEqual(len(session.requests), 1)
                        self.assertEqual(session.requests[0][0], "POST")
                        self.assertTrue(session.requests[0][1].endswith("/model/chat/completions"))
                        self.assertEqual(clock.sleeps, [])

    def test_diagnostics_include_context_and_bounded_metadata_without_private_content(self):
        client, session, clock = self.client([
            _TransportResponse(503, ValueError("private-body"), headers={
                "Content-Type": "text/html; private-header=secret",
                "Content-Length": "123", "Set-Cookie": "private-cookie",
            }), self.completed(),
        ])
        output = io.StringIO()
        with mock.patch("sys.stderr", output), diagnostic_context("diagnostic-job"):
            client.wait_3d("private-query-model", "saved-task")
        encoded = output.getvalue()
        events = [json.loads(line) for line in encoded.splitlines()]
        self.assertEqual([e["event"] for e in events], [
            "yoyoclaw.request.failed", "yoyoclaw.task_query.retry", "yoyoclaw.task_query.recovered",
        ])
        failure = events[0]
        self.assertEqual(failure["http_status"], 503)
        self.assertEqual(failure["response_type"], "non_json")
        self.assertEqual(failure["content_type"], "text/html")
        self.assertEqual(failure["response_bytes"], 123)
        self.assertEqual(failure["method"], "GET")
        self.assertTrue(all(e["job_id"] == "diagnostic-job" for e in events))
        self.assertTrue(all(e["endpoint"].endswith("/tasks/saved-task") for e in events))
        for private in ("private-body", "private-header", "private-cookie", "private-query-model",
                        "private-access-token", "root-secret", "hmac-secret", "access-key"):
            self.assertNotIn(private, encoded)

    def test_untrusted_mime_length_and_error_code_are_not_copied_to_diagnostics(self):
        client, session, clock = self.client([
            _TransportResponse(400, {"code": "https://private.invalid/?secret=value"}, headers={
                "Content-Type": "private-mime", "Content-Length": "private-length",
            }),
        ])
        output = io.StringIO()
        with mock.patch("sys.stderr", output):
            with self.assertRaises(YoYoClawError) as raised:
                client.wait_3d("model", "saved-task")
        self.assertEqual(raised.exception.code, "provider_http_error")
        self.assertNotIn("private", str(raised.exception))
        event = json.loads(output.getvalue())
        self.assertEqual(event["content_type"], "other")
        self.assertNotIn("response_bytes", event)
        self.assertNotIn("private", output.getvalue())

    def test_provider_error_code_message_and_request_id_are_structured_and_redacted(self):
        client, _, _ = self.client([_TransportResponse(400, {
            "error": {
                "code": "OutputImageSensitiveContentDetected.PolicyViolation",
                "message": "Output image rejected; token=private-token-value",
            },
            "requestId": "request-1234",
            "private_payload": "must-not-be-logged",
        })])
        output = io.StringIO()
        with mock.patch("sys.stderr", output):
            with self.assertRaises(YoYoClawError) as raised:
                client.generate_image("image-model-library/Qwen-Image-3.0-PC-YOYO", "safe prompt")
        error = raised.exception
        self.assertEqual(error.status, 400)
        self.assertEqual(error.code, "OutputImageSensitiveContentDetected.PolicyViolation")
        self.assertEqual(error.request_id, "request-1234")
        self.assertIn("<redacted>", error.provider_message)
        event = json.loads(output.getvalue())
        self.assertEqual(event["error_code"], error.code)
        self.assertEqual(event["request_id"], "request-1234")
        self.assertIn("<redacted>", event["provider_message"])
        self.assertNotIn("private-token-value", output.getvalue())
        self.assertNotIn("must-not-be-logged", output.getvalue())


if __name__ == "__main__":
    unittest.main()
