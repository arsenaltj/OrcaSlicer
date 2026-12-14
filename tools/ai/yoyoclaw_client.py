"""YoYoClaw transport for the Orca AI sidecar.

The client deliberately does not retry generation submissions.  A transport
failure after a paid request has been accepted is ambiguous, so callers must
persist the task identity (when one is returned) and resume it instead of
submitting a second task.
"""
from __future__ import annotations

import base64
from concurrent.futures import Future, TimeoutError as FutureTimeout
from contextlib import contextmanager, nullcontext
from dataclasses import dataclass
from datetime import datetime, timezone
import hashlib
import hmac
import json
import math
import os
from pathlib import Path
import re
import secrets
import subprocess
import sys
from tempfile import NamedTemporaryFile
from threading import Lock, Thread
import time
from email.utils import format_datetime
from functools import lru_cache
from typing import Any, Callable, Mapping
from urllib.parse import quote, urlencode, urlsplit

try:
    from .ai_diagnostics import event as diagnostic_event, redact_text, safe_endpoint
except ImportError:  # pragma: no cover - direct sidecar execution
    from ai_diagnostics import event as diagnostic_event, redact_text, safe_endpoint

try:
    import requests
except ImportError:  # pragma: no cover - exercised by the minimal bundled runtime
    requests = None  # type: ignore[assignment]

try:
    from cryptography.hazmat.primitives.ciphers.aead import AESGCM
except ImportError:  # pragma: no cover - exercised by the minimal bundled runtime
    AESGCM = None  # type: ignore[assignment,misc]


class _TextRequestTiming:
    def __init__(self, diagnostics: TextRequestDiagnostics, stage: str) -> None:
        self._diagnostics = diagnostics
        self._stage = stage

    def __enter__(self) -> None:
        self._started = self._diagnostics.clock()

    def __exit__(self, exc_type, exc_value, traceback) -> None:
        # Do not rewrite the traceback: application errors may be frozen dataclasses.
        self._diagnostics.record(self._stage, **{self._stage + "_ms": self._diagnostics.elapsed_ms(self._started)})


class TextRequestDiagnostics:
    """Opt-in timings and allowlisted metadata; never retain message content."""

    def __init__(self, observer: Callable[[str, dict[str, Any]], None], *, monotonic=time.monotonic):
        self.clock = monotonic
        self.metrics: dict[str, Any] = {}
        self._observer = observer

    def elapsed_ms(self, started: float) -> int:
        return max(0, round((self.clock() - started) * 1000))

    def record(self, stage: str, **fields: Any) -> None:
        self.metrics.update(fields)
        try:
            self._observer(stage, fields)
        except Exception:
            pass  # Diagnostics must not affect a paid request's outcome.

    def measure(self, stage: str) -> _TextRequestTiming:
        return _TextRequestTiming(self, stage)

    def mark(self, stage: str, started: float) -> None:
        key = stage + "_ms"
        if key not in self.metrics:
            self.record(stage, **{key: self.elapsed_ms(started)})

    def response_metadata(self, value: Any) -> None:
        if not isinstance(value, Mapping):
            return
        model = value.get("model")
        if isinstance(model, str) and model.strip() and len(model) <= 200:
            model = model.strip()
            if model != self.metrics.get("reported_model"):
                self.record("provider_model", reported_model=model)
        usage = value.get("usage")
        if isinstance(usage, Mapping):
            counts = {}
            for key in ("prompt_tokens", "completion_tokens", "total_tokens"):
                count = usage.get(key)
                if type(count) is int and 0 <= count <= 1_000_000_000:
                    counts[key] = count
            details = usage.get("completion_tokens_details")
            if isinstance(details, Mapping):
                count = details.get("reasoning_tokens")
                if type(count) is int and 0 <= count <= 1_000_000_000:
                    counts["reasoning_tokens"] = count
            if counts:
                self.record("usage", **counts)


DEFAULT_BASE_URL = "https://all-scenario-device-mirror.test.honor.com"
DEFAULT_DEVICE_NAME = "honor-3dprinter"
DEFAULT_SERIAL_NUMBER = "SN-LBR-61029"
DEFAULT_USER_ID = "61029"
# Local defaults match the verified standalone script. Environment overrides
# are resolved per field before authentication, never after a server failure.
DEFAULT_ROOT_SECRET = 'change-client-root-secret'
DEFAULT_ACCESS_KEY = 'change-hmac-access-key'
DEFAULT_HMAC_SECRET = 'change-hmac-secret'
DEFAULT_CLIENT_ID = 'change-hmac-client-id'
SIGNED_HEADERS = "date;x-client-id;x-request-nonce;x-content-sha256"
HKDF_SALT = b"hclaw-gateway-client-security"
MAX_IMAGE_BYTES = 20 * 1024 * 1024
MAX_MODEL_BYTES = 512 * 1024 * 1024
DEFAULT_POLL_INTERVAL_SECONDS = 10.0
DEFAULT_TASK_TIMEOUT_SECONDS = 1800.0
TASK_QUERY_RETRY_DELAYS = (2.0, 4.0, 8.0)


class YoYoClawError(RuntimeError):
    """A bounded provider error safe to expose in the sidecar status model."""

    def __init__(
        self,
        message: str,
        *,
        code: str = "provider_failed",
        category: str = "provider",
        retryable: bool = False,
        ambiguous: bool = False,
        status: int | None = None,
        provider_message: str = "",
        provider_code: str = "",
        request_id: str = "",
    ) -> None:
        super().__init__(message)
        self.code = code
        self.category = category
        self.retryable = retryable
        self.ambiguous = ambiguous
        self.status = status
        self.provider_message = provider_message
        self.provider_code = provider_code
        self.request_id = request_id


def _poll_timeout_error() -> YoYoClawError:
    return YoYoClawError(
        "YOYOClaw 3D task polling timed out; resume the existing task before retrying.",
        code="provider_timeout", category="availability", retryable=True,
    )


def _response_metadata(response: Any) -> dict[str, Any]:
    # Only record allowlisted MIME types and a numeric length, never headers or bodies.
    headers = getattr(response, "headers", {})
    mime = str(headers.get("Content-Type", "")).split(";", 1)[0].strip().lower()
    fields: dict[str, Any] = {"content_type": mime if mime in {
        "application/json", "application/problem+json", "text/html", "text/plain",
        "application/octet-stream",
    } else "other" if mime else "missing"}
    length = str(headers.get("Content-Length", ""))
    if re.fullmatch(r"[0-9]{1,12}", length):
        fields["response_bytes"] = int(length)
    return fields


def _require_requests() -> Any:
    if requests is None:
        raise YoYoClawError(
            "YOYOClaw support is unavailable because the bundled HTTP dependency is missing.",
            code="provider_dependencies_missing", category="configuration",
        )
    return requests


def _require_aesgcm() -> Any:
    if AESGCM is None:
        raise YoYoClawError(
            "YOYOClaw support is unavailable because the bundled encryption dependency is missing.",
            code="provider_dependencies_missing", category="configuration",
        )
    return AESGCM


def _is_requests_error(error: BaseException) -> bool:
    return requests is not None and isinstance(error, requests.RequestException)


def _is_requests_timeout(error: BaseException) -> bool:
    return requests is not None and isinstance(error, requests.Timeout)


_DEVICE_IDENTITY_SCHEMA = 1
_DEVICE_LOCK_TIMEOUT = 6.0
_DEVICE_IDENTITY_WAIT = 12.0
DEVICE_IDENTITY_ERROR = "provider_device_identity_unavailable"
_DEVICE_IDENTITY_HELP = "Set YOYOCLAW_SERIAL_NUMBER or check the local YOYOClaw device identity file."


@lru_cache(maxsize=1)
def _read_windows_serial_number() -> str:
    powershell = Path(os.environ.get("SystemRoot", r"C:\Windows")) / "System32/WindowsPowerShell/v1.0/powershell.exe"
    try:
        result = subprocess.run(
            [str(powershell), "-NoProfile", "-NonInteractive", "-Command",
             "$ErrorActionPreference = 'Stop'; "
             "(Get-CimInstance -ClassName Win32_ComputerSystemProduct).IdentifyingNumber"],
            # pythonw can inherit an invalid stdin handle from the desktop.
            stdin=subprocess.DEVNULL, capture_output=True, text=True, errors="replace", timeout=5, check=True,
            creationflags=subprocess.CREATE_NO_WINDOW,
        )
    except (OSError, subprocess.SubprocessError):
        return ""
    return _valid_device_serial(result.stdout.strip())


def _valid_device_serial(serial: str) -> str:
    if not serial or len(serial) > 128 or not serial.isprintable():
        return ""
    placeholder = re.sub(r"[^a-z0-9]", "", serial.casefold())
    if (not placeholder or re.fullmatch(r"(?:0+|f+|0123456789|123456789)", placeholder)
            or placeholder in {"tobefilledbyoem", "defaultstring", "systemserialnumber",
                               "serialnumber", "unknown", "none", "notspecified", "na",
                               "notapplicable", "notavailable", "oem"}):
        return ""
    return serial


@contextmanager
def _device_identity_lock(path: Path):
    import msvcrt

    deadline = time.monotonic() + _DEVICE_LOCK_TIMEOUT
    with path.open("a+b") as handle:
        handle.seek(0)
        while True:
            try:
                msvcrt.locking(handle.fileno(), msvcrt.LK_NBLCK, 1)
                break
            except OSError:
                if time.monotonic() >= deadline:
                    raise TimeoutError from None
                time.sleep(0.05)
        try:
            yield
        finally:
            handle.seek(0)
            msvcrt.locking(handle.fileno(), msvcrt.LK_UNLCK, 1)


def _random_device_serial() -> str:
    alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"
    while True:
        value = "".join(secrets.choice(alphabet) for _ in range(16))
        if any(ch.isalpha() for ch in value) and any(ch.isdigit() for ch in value):
            return value


def _load_or_create_device_serial(path: Path) -> str:
    path.parent.mkdir(parents=True, exist_ok=True)
    with _device_identity_lock(path.with_suffix(".lock")):
        try:
            data = json.loads(path.read_text(encoding="utf-8"))
        except FileNotFoundError:
            pass
        else:
            serial = data.get("serial_number") if isinstance(data, dict) else None
            if (not isinstance(serial, str) or serial != serial.strip() or not _valid_device_serial(serial)
                    or type(data.get("version")) is not int or data["version"] != _DEVICE_IDENTITY_SCHEMA):
                raise ValueError("invalid device identity record")
            return serial

        serial = _read_windows_serial_number() or _random_device_serial()
        temporary = None
        try:
            with NamedTemporaryFile(dir=path.parent, prefix="device-identity-", suffix=".tmp",
                                    mode="w", encoding="utf-8", delete=False) as output:
                temporary = Path(output.name)
                json.dump({"version": _DEVICE_IDENTITY_SCHEMA, "serial_number": serial}, output)
                output.flush()
                os.fsync(output.fileno())
            os.replace(temporary, path)
        finally:
            if temporary is not None:
                temporary.unlink(missing_ok=True)
        return serial


def _configured_device_serial() -> str:
    return os.environ.get("YOYOCLAW_SERIAL_NUMBER", "").strip()


class _WindowsDeviceIdentity:
    def __init__(self) -> None:
        self._lock = Lock()
        self._pending: Future[tuple[str, str]] | None = None

    def start(self) -> Future[tuple[str, str]]:
        with self._lock:
            if self._pending is None:
                self._pending = Future()
                Thread(target=self._prepare, args=(self._pending,), daemon=True,
                       name="yoyoclaw-device-identity").start()
            return self._pending

    @staticmethod
    def _prepare(pending: Future[tuple[str, str]]) -> None:
        try:
            local_data = Path(os.environ.get("LOCALAPPDATA", ""))
            if not local_data.is_absolute():
                pending.set_result(("", "local_app_data_unavailable"))
                return
            path = local_data / "HonorForgeStudio" / "YOYOClaw" / "device-identity.json"
            pending.set_result((_load_or_create_device_serial(path), ""))
        except TimeoutError:
            pending.set_result(("", "device_identity_lock_timeout"))
        except ValueError:
            pending.set_result(("", "device_identity_record_invalid"))
        except OSError:
            pending.set_result(("", "device_identity_storage_unavailable"))

    def resolve(self, *, wait: bool = True) -> tuple[str, str]:
        try:
            return self.start().result(timeout=_DEVICE_IDENTITY_WAIT if wait else 0)
        except FutureTimeout:
            return "", "device_identity_prepare_timeout" if wait else ""


_WINDOWS_DEVICE_IDENTITY = _WindowsDeviceIdentity()


def prepare_yoyoclaw_device_identity() -> None:
    if sys.platform == "win32" and not _configured_device_serial():
        _WINDOWS_DEVICE_IDENTITY.start()


@dataclass(frozen=True)
class YoYoClawConfig:
    base_url: str = DEFAULT_BASE_URL
    root_secret: str = DEFAULT_ROOT_SECRET
    access_key: str = DEFAULT_ACCESS_KEY
    hmac_secret: str = DEFAULT_HMAC_SECRET
    client_id: str = DEFAULT_CLIENT_ID
    device_name: str = DEFAULT_DEVICE_NAME
    serial_number: str = DEFAULT_SERIAL_NUMBER
    user_id: str = DEFAULT_USER_ID
    device_identity_failure: str = ""

    @classmethod
    def defaults(cls) -> "YoYoClawConfig":
        return cls(
            base_url=DEFAULT_BASE_URL,
            root_secret=DEFAULT_ROOT_SECRET,
            access_key=DEFAULT_ACCESS_KEY,
            hmac_secret=DEFAULT_HMAC_SECRET,
            client_id=DEFAULT_CLIENT_ID,
            device_name=DEFAULT_DEVICE_NAME,
            serial_number=DEFAULT_SERIAL_NUMBER,
            user_id=DEFAULT_USER_ID,
        )

    @classmethod
    def from_environment(cls, *, wait_for_device: bool = True) -> "YoYoClawConfig":
        """Use nonblank environment values, with independent code defaults."""
        def value(default: str, *names: str) -> str:
            for name in names:
                try:
                    configured = os.getenv(name, "").strip()
                except (OSError, ValueError, TypeError):
                    continue
                if configured:
                    return configured
            return default

        serial_number = _configured_device_serial()
        identity_failure = ""
        if not serial_number:
            if sys.platform == "win32":
                serial_number, identity_failure = _WINDOWS_DEVICE_IDENTITY.resolve(wait=wait_for_device)
                if identity_failure and wait_for_device:
                    diagnostic_event("yoyoclaw.device_identity.unavailable", reason=identity_failure)
            else:
                serial_number = DEFAULT_SERIAL_NUMBER

        return cls(
            base_url=value(DEFAULT_BASE_URL, "YOYOCLAW_BASE_URL"),
            root_secret=value(DEFAULT_ROOT_SECRET, "YOYOCLAW_ROOT_SECRET"),
            # Prefer the standalone script's names; retain the shorter aliases.
            access_key=value(DEFAULT_ACCESS_KEY, "YOYOCLAW_HMAC_ACCESS_KEY", "YOYOCLAW_ACCESS_KEY"),
            hmac_secret=value(DEFAULT_HMAC_SECRET, "YOYOCLAW_HMAC_SECRET"),
            client_id=value(DEFAULT_CLIENT_ID, "YOYOCLAW_HMAC_CLIENT_ID", "YOYOCLAW_CLIENT_ID"),
            device_name=value(DEFAULT_DEVICE_NAME, "YOYOCLAW_DEVICE_NAME"),
            serial_number=serial_number,
            device_identity_failure=identity_failure,
            user_id=value(DEFAULT_USER_ID, "YOYOCLAW_USER_ID"),
        )

    def configuration_error(self) -> YoYoClawError:
        if self.device_identity_failure:
            return YoYoClawError(f"YOYOClaw device identity is unavailable ({self.device_identity_failure}). "
                                 f"{_DEVICE_IDENTITY_HELP}", code=DEVICE_IDENTITY_ERROR, category="configuration")
        return YoYoClawError("YOYOClaw credentials are not configured.",
                             code="provider_not_configured", category="configuration")

    @classmethod
    def availability_hint(cls) -> bool:
        # The health capability is a configuration hint. A real request must
        # resolve the device identity before it can enter the authentication cache.
        config = cls.from_environment(wait_for_device=False)
        return config._credentials_configured and not config.device_identity_failure

    @property
    def configured(self) -> bool:
        return bool(self.serial_number) and self._credentials_configured

    @property
    def _credentials_configured(self) -> bool:
        return bool(
            self.base_url
            and self.root_secret
            and self.access_key
            and self.hmac_secret
            and self.client_id
            and self.device_name
            and self.user_id
        )


def _require_http_url(value: str, *, https: bool = False) -> str:
    parsed = urlsplit(str(value).strip())
    if parsed.scheme not in {"http", "https"} or not parsed.hostname or parsed.username or parsed.password:
        raise ValueError("YOYOClaw endpoint must be an HTTP/HTTPS URL without credentials.")
    if https and parsed.scheme != "https":
        raise ValueError("YOYOClaw authentication endpoint must use HTTPS.")
    return str(value).strip().rstrip("/")


def _json_bytes(value: Any) -> bytes:
    import json

    return json.dumps(value, ensure_ascii=False, separators=(",", ":")).encode("utf-8")


def _b64url(value: bytes) -> str:
    return base64.urlsafe_b64encode(value).rstrip(b"=").decode("ascii")


def _derive_key(root_secret: str, purpose: str) -> bytes:
    prk = hmac.new(HKDF_SALT, root_secret.encode("utf-8"), hashlib.sha256).digest()
    return hmac.new(prk, purpose.encode("utf-8") + b"\x01", hashlib.sha256).digest()


def _encrypt_field(root_secret: str, plaintext: str, purpose: str, aad: str) -> str:
    nonce = secrets.token_bytes(12)
    ciphertext = _require_aesgcm()(_derive_key(root_secret, purpose)).encrypt(
        nonce, plaintext.encode("utf-8"), aad.encode("utf-8")
    )
    return f"{_b64url(nonce)}.{_b64url(ciphertext)}"


def _image_data_url(path: str | os.PathLike[str]) -> str:
    image_path = Path(path)
    try:
        data = image_path.read_bytes()
    except OSError:
        raise YoYoClawError("The YOYOClaw image input could not be read.", code="invalid_model_request", category="validation") from None
    if not data or len(data) > MAX_IMAGE_BYTES:
        raise YoYoClawError("The YOYOClaw image input is empty or exceeds 20 MB.", code="invalid_model_request", category="validation")
    if data.startswith(b"\x89PNG\r\n\x1a\n"):
        mime = "image/png"
    elif data.startswith(b"\xff\xd8\xff"):
        mime = "image/jpeg"
    elif data.startswith(b"RIFF") and data[8:12] == b"WEBP":
        mime = "image/webp"
    else:
        raise YoYoClawError("The YOYOClaw image input must be PNG, JPEG, or WebP.", code="invalid_model_request", category="validation")
    return f"data:{mime};base64,{base64.b64encode(data).decode('ascii')}"


def _extract_image_url(result: Mapping[str, Any]) -> str | None:
    """Find provider image URLs through the known nested response envelopes."""
    def visit(value: Any, depth: int = 0) -> str | None:
        if depth > 8:
            return None
        if isinstance(value, Mapping):
            for key in ("url", "image"):
                candidate = value.get(key)
                if isinstance(candidate, str) and candidate.strip():
                    return candidate.strip()
            for key in ("data", "output", "images", "choices", "message", "content", "results"):
                if key in value:
                    candidate = visit(value[key], depth + 1)
                    if candidate:
                        return candidate
        elif isinstance(value, list):
            for item in value:
                candidate = visit(item, depth + 1)
                if candidate:
                    return candidate
        return None

    return visit(result)


def _safe_provider_error(result: Mapping[str, Any]) -> tuple[str, str, str]:
    error = result.get("error") if isinstance(result.get("error"), Mapping) else {}
    provider_code = error.get("code") or result.get("code") or "provider_http_error"
    if not isinstance(provider_code, str) or not re.fullmatch(r"[A-Za-z0-9_.-]{1,100}", provider_code):
        provider_code = "provider_http_error"
    raw_message = error.get("message") or result.get("message")
    provider_message = redact_text(raw_message).strip() if isinstance(raw_message, str) else ""
    provider_message = "".join(c if c.isprintable() else " " for c in provider_message)[:512]
    raw_request_id = (result.get("requestId") or result.get("request_id") or
                      error.get("requestId") or error.get("request_id"))
    request_id = raw_request_id.strip() if isinstance(raw_request_id, str) else ""
    if not re.fullmatch(r"[A-Za-z0-9_.:-]{1,200}", request_id):
        request_id = ""
    return provider_code, provider_message, request_id


def _image_model_profile(model: str) -> str:
    name = model.rsplit("/", 1)[-1].casefold()
    profiles = {
        "doubao-seedream-5.0-pro-pc-yoyo": "doubao",
        "hy-image-3.0-pc-yoyo": "hy",
        "qwen-image-3.0-pc-yoyo": "qwen",
    }
    profile = profiles.get(name, "")
    if not profile:
        raise YoYoClawError(
            "The selected YOYOClaw image model is not supported by this client.",
            code="model_unavailable", category="validation",
        )
    return profile


def _image_generation_payload(model: str, prompt: str, image_paths: tuple[Path, ...]) -> dict[str, Any]:
    if len(image_paths) > 3:
        raise YoYoClawError(
            "YOYOClaw image generation accepts at most three ordered references.",
            code="invalid_model_request", category="validation",
        )
    text = prompt.strip() if isinstance(prompt, str) else ""
    if not text:
        raise YoYoClawError(
            "YOYOClaw image generation requires a prompt.",
            code="invalid_model_request", category="validation",
        )
    images = [_image_data_url(path) for path in image_paths]
    profile = _image_model_profile(model)
    if profile == "doubao":
        payload: dict[str, Any] = {
            "model": model, "prompt": text, "size": "1024x1024",
            "output_format": "png", "response_format": "url", "watermark": False,
        }
        if images:
            payload["image"] = images[0] if len(images) == 1 else images
        return payload
    if profile == "hy":
        payload = {"model": model, "prompt": text, "size": "768x1024", "revise": True}
        if images:
            payload["images"] = images
        return payload
    return {
        "model": model,
        "input": {"messages": [{"role": "user", "content": [
            *({"image": image} for image in images), {"text": text},
        ]}]},
        "parameters": {
            "prompt_extend": True, "prompt_extend_mode": "direct", "enable_thinking": True,
            "n": 1, "size": "768*1024", "watermark": False,
        },
    }


@dataclass(frozen=True, repr=False)
class _Tokens:
    access: str
    refresh: str
    refresh_at: float


class _AuthenticationState:
    def __init__(self) -> None:
        self.lock = Lock()
        self.tokens: _Tokens | None = None
        self.pending: Future[_Tokens] | None = None


class YoYoClawAuthentication:
    """Own in-memory sessions scoped to the Sidecar and effective provider configuration."""

    def __init__(self) -> None:
        self._lock = Lock()
        self._states: dict[YoYoClawConfig, _AuthenticationState] = {}

    def state_for(self, config: YoYoClawConfig) -> _AuthenticationState:
        with self._lock:
            if config not in self._states:
                self._states[config] = _AuthenticationState()
            return self._states[config]


class YoYoClawClient:
    def __init__(
        self,
        config: YoYoClawConfig | None = None,
        *,
        session: Any | None = None,
        authentication: YoYoClawAuthentication | None = None,
        monotonic: Callable[[], float] = time.monotonic,
        sleep: Callable[[float], None] = time.sleep,
    ) -> None:
        self.config = config or YoYoClawConfig.from_environment()
        self.base_url = _require_http_url(self.config.base_url)
        self._session = session
        if self._session is None and requests is not None:
            self._session = requests.Session()
        self._monotonic = monotonic
        self._sleep = sleep
        self._auth = authentication.state_for(self.config) if authentication is not None else _AuthenticationState()
        self._fingerprint = hashlib.sha256(self.config.user_id.encode("utf-8")).hexdigest() if self.config.user_id else ""

    def close(self) -> None:
        close = getattr(self._session, "close", None)
        if callable(close):
            close()

    @property
    def authenticated(self) -> bool:
        with self._auth.lock:
            tokens = self._auth.tokens
            return tokens is not None and self._monotonic() < tokens.refresh_at

    def _login_payload(self) -> dict[str, str]:
        cfg = self.config
        return {
            "device_name_ciphertext": _encrypt_field(cfg.root_secret, cfg.device_name, "device-name-field", "device-name-field"),
            "sn_ciphertext": _encrypt_field(cfg.root_secret, cfg.serial_number, "sn-field", f"sn-field|{cfg.device_name}"),
            "user_id_ciphertext": _encrypt_field(cfg.root_secret, cfg.user_id, "user-id-field", f"user-id-field|{cfg.device_name}"),
        }

    def _login_headers(self, body: bytes) -> dict[str, str]:
        path = "/yoyoclaw/auth/login"
        date = format_datetime(datetime.now(timezone.utc), usegmt=True)
        nonce = secrets.token_hex(16)
        digest = hashlib.sha256(body).hexdigest()
        signing_string = (
            f"POST\n{path}\n\n{self.config.access_key}\n{date}\n"
            f"date:{date}\n"
            f"x-client-id:{self.config.client_id}\n"
            f"x-request-nonce:{nonce}\n"
            f"x-content-sha256:{digest}\n"
        )
        signature = base64.b64encode(
            hmac.new(self.config.hmac_secret.encode("utf-8"), signing_string.encode("utf-8"), hashlib.sha256).digest()
        ).decode("ascii")
        return {
            "Date": date,
            "X-HMAC-ALGORITHM": "hmac-sha256",
            "X-HMAC-ACCESS-KEY": self.config.access_key,
            "X-HMAC-SIGNED-HEADERS": SIGNED_HEADERS,
            "X-HMAC-SIGNATURE": signature,
            "X-Client-ID": self.config.client_id,
            "X-Request-Nonce": nonce,
            "X-Content-SHA256": digest,
        }

    @staticmethod
    def _response_data(response: Any) -> tuple[int, Any, str]:
        status = int(getattr(response, "status_code", 0) or 0)
        try:
            result = response.json()
        except (ValueError, TypeError):
            return status, None, "non_json"
        return status, result, "json_object" if isinstance(result, Mapping) else "json_other"

    def _request(
        self,
        method: str,
        path: str,
        *,
        body: bytes | None = None,
        headers: Mapping[str, str] | None = None,
        timeout: float = 180.0,
        creation: bool = False,
        stream: bool = False,
        deadline: float | None = None,
        unwrap_data: bool = True,
    ) -> Any:
        request_headers = {"Accept": "application/json", "Content-Type": "application/json"}
        if self._fingerprint:
            request_headers["X-HCLAW-Device-Fingerprint"] = self._fingerprint
        if headers:
            request_headers.update(headers)
        session = self._session
        if session is None:
            _require_requests()
            raise AssertionError("requests session initialization failed")
        if deadline is not None:
            remaining = deadline - self._monotonic()
            if remaining <= 0:
                raise _poll_timeout_error()
            # Connect and read share the remaining query budget, including authentication.
            timeout = min(timeout, remaining / 2)
        started = self._monotonic()
        endpoint = safe_endpoint(self.base_url + path)
        try:
            response = session.request(
                method, self.base_url + path, data=body, headers=request_headers,
                timeout=(min(15, timeout), timeout), allow_redirects=False, stream=stream,
            )
        except Exception as exc:
            if _is_requests_error(exc):
                diagnostic_event(
                    "yoyoclaw.request.failed", level="WARNING", endpoint=endpoint, method=method,
                    elapsed_ms=max(0, round((self._monotonic() - started) * 1000)),
                    error_code="provider_connection_failed", category="network",
                    retryable=not creation, ambiguous=creation,
                )
                raise YoYoClawError(
                    "YOYOClaw network request failed; the operation may have been accepted remotely.",
                    code="provider_connection_failed", category="network", retryable=not creation,
                    ambiguous=creation,
                ) from None
            raise
        status, result, response_type = self._response_data(response)
        valid_object = isinstance(result, Mapping)
        if not 200 <= status < 300 or not valid_object or result.get("code") not in (None, "OK"):
            temporary = status in {408, 429} or 500 <= status < 600
            invalid = 200 <= status < 300 and not valid_object
            provider_code, provider_message, request_id = (
                _safe_provider_error(result) if valid_object else ("provider_http_error", "", "")
            )
            category = "authentication" if status in {401, 403} else "rate_limit" if status == 429 else "network" if temporary else "provider"
            retryable = (temporary or invalid) and not creation
            ambiguous = creation and (invalid or 500 <= status < 600 or status in {0, 408, 409})
            code = "invalid_provider_response" if invalid else provider_code
            diagnostic_event(
                "yoyoclaw.request.failed", level="WARNING", endpoint=endpoint, method=method,
                http_status=status, response_type=response_type, **_response_metadata(response),
                elapsed_ms=max(0, round((self._monotonic() - started) * 1000)),
                error_code="invalid_provider_response" if invalid else provider_code,
                provider_message=provider_message, request_id=request_id,
                category=category, retryable=retryable, ambiguous=ambiguous,
            )
            message = (f"YOYOClaw returned an invalid JSON response (HTTP {status})." if invalid else
                       f"YOYOClaw request failed (HTTP {status}, code={provider_code}).")
            raise YoYoClawError(
                message, code=code, category=category, retryable=retryable,
                ambiguous=ambiguous, status=status, provider_message=provider_message,
                provider_code=provider_code if valid_object else "",
                request_id=request_id,
            )
        if stream:
            return response
        return result.get("data", result) if unwrap_data else dict(result)

    def _request_tokens(self, previous: _Tokens | None, *, deadline: float | None) -> _Tokens:
        if not self.config.configured:
            raise self.config.configuration_error()
        _require_http_url(self.base_url, https=True)
        refresh = previous.refresh if previous is not None else ""
        operation = "refresh" if refresh else "login"
        started = self._monotonic()
        body = _json_bytes({"refresh_token": refresh} if refresh else self._login_payload())
        data = self._request("POST", f"/yoyoclaw/auth/{operation}", body=body,
                             headers=None if refresh else self._login_headers(body), timeout=60, deadline=deadline)
        if not isinstance(data, Mapping) or not isinstance(data.get("access_token"), str) or not data["access_token"]:
            raise YoYoClawError("YOYOClaw authentication response did not contain an access token.",
                                code="authentication_failed", category="authentication")
        rotated = data.get("refresh_token")
        if isinstance(rotated, str) and rotated:
            refresh = rotated
        try:
            expires = float(data.get("expires_in", 3600))
        except (TypeError, ValueError, OverflowError):
            expires = 3600.0
        if not math.isfinite(expires) or expires <= 0:
            expires = 3600.0
        diagnostic_event("yoyoclaw.authentication.succeeded", operation=operation,
                         elapsed_ms=max(0, round((self._monotonic() - started) * 1000)))
        return _Tokens(data["access_token"], refresh, self._monotonic() + expires - min(60.0, expires / 2))

    def login(self, *, deadline: float | None = None) -> None:
        self._ensure_token(deadline=deadline)

    def _ensure_token(self, *, deadline: float | None = None) -> _Tokens:
        remaining = None if deadline is None else deadline - self._monotonic()
        if remaining is not None and remaining <= 0:
            raise _poll_timeout_error()
        with self._auth.lock:
            previous = self._auth.tokens
            if previous is not None and self._monotonic() < previous.refresh_at:
                return previous
            pending = self._auth.pending
            owner = pending is None
            if pending is None:
                pending = self._auth.pending = Future()
        if not owner:
            try:
                return pending.result(timeout=remaining)
            except FutureTimeout:
                raise _poll_timeout_error() from None
        try:
            tokens = self._request_tokens(previous, deadline=deadline)
        except BaseException as error:
            with self._auth.lock:
                if isinstance(error, YoYoClawError) and (
                    (previous is not None and previous.refresh) or error.category == "authentication"
                ):
                    self._auth.tokens = None
                self._auth.pending = None
                pending.set_exception(error)
            raise
        with self._auth.lock:
            self._auth.tokens = tokens
            self._auth.pending = None
            pending.set_result(tokens)
        return tokens

    def _expire_rejected_token(self, tokens: _Tokens) -> None:
        with self._auth.lock:
            if self._auth.tokens is tokens:
                self._auth.tokens = _Tokens(tokens.access, tokens.refresh, 0.0)

    def api(self, method: str, path: str, payload: Mapping[str, Any] | None = None, *, timeout: float = 180, creation: bool = False, deadline: float | None = None, unwrap_data: bool = True) -> Any:
        tokens = self._ensure_token(deadline=deadline)
        try:
            return self._request(
                method, path,
                body=None if payload is None else _json_bytes(payload),
                headers={"Authorization": f"Bearer {tokens.access}"},
                timeout=timeout,
                creation=creation,
                deadline=deadline,
                unwrap_data=unwrap_data,
            )
        except YoYoClawError as error:
            if error.status == 401:
                self._expire_rejected_token(tokens)
            raise

    def whitelist_catalog(self, library: str) -> dict[str, Any]:
        if library not in {"model-library", "image-model-library", "3d-model-library"}:
            raise YoYoClawError("Unsupported YOYOClaw model library.", code="invalid_model_request", category="validation")
        data = self.api("GET", f"/yoyoclaw/model/{library}/whitelist", timeout=60)
        if isinstance(data, list):
            models = data
            default_model = ""
        elif isinstance(data, Mapping):
            models = data.get("models")
            if not isinstance(models, list):
                models = data.get("items")
            if not isinstance(models, list):
                models = data.get("list")
            default_model = data.get("default_model")
            if not isinstance(default_model, str) or not default_model.strip():
                default_model = data.get("defaultModel")
            if not isinstance(default_model, str):
                default_model = ""
        else:
            models = None
            default_model = ""
        if not isinstance(models, list):
            raise YoYoClawError("YOYOClaw whitelist response is invalid.", code="invalid_provider_response", category="provider")
        return {
            "models": [dict(item) for item in models if isinstance(item, Mapping)],
            "default_model": default_model.strip(),
        }

    def whitelist(self, library: str) -> list[dict[str, Any]]:
        """Return the model rows while keeping the legacy client contract."""
        return self.whitelist_catalog(library)["models"]

    @staticmethod
    def _text_from_non_stream_response(result: Any, diagnostics: TextRequestDiagnostics | None = None) -> str:
        if not isinstance(result, Mapping):
            raise YoYoClawError(
                "YOYOClaw returned an invalid text response.",
                code="invalid_provider_response", category="provider",
            )
        if result.get("code") not in (None, "OK"):
            raise YoYoClawError(
                "YOYOClaw text request failed.",
                code=str(result.get("code") or "provider_http_error")[:100],
                category="provider",
            )
        value = result.get("data", result)
        if diagnostics is not None:
            diagnostics.response_metadata(result)
            if value is not result:
                diagnostics.response_metadata(value)
        choices = value.get("choices", []) if isinstance(value, Mapping) else []
        chunks: list[str] = []
        if isinstance(choices, list):
            for choice in choices:
                if not isinstance(choice, Mapping):
                    continue
                message = choice.get("message", choice.get("delta", {}))
                content = message.get("content") if isinstance(message, Mapping) else None
                if isinstance(content, str):
                    chunks.append(content)
        if not chunks:
            raise YoYoClawError(
                "YOYOClaw text response did not contain message content.",
                code="invalid_provider_response", category="provider",
            )
        return "".join(chunks)

    @staticmethod
    def _text_from_sse_response(
        response: Any, diagnostics: TextRequestDiagnostics | None = None, started: float = 0.0,
    ) -> str:
        answer: list[str] = []
        event_data: list[str] = []
        saw_done = False

        def consume(data: str) -> None:
            nonlocal saw_done
            if not data:
                return
            if diagnostics is not None:
                diagnostics.mark("first_event", started)
            if data.strip() == "[DONE]":
                saw_done = True
                if diagnostics is not None:
                    diagnostics.mark("done", started)
                return
            try:
                event = json.loads(data)
            except (TypeError, json.JSONDecodeError):
                raise YoYoClawError(
                    "YOYOClaw returned malformed SSE data.",
                    code="invalid_provider_response", category="provider",
                ) from None
            if not isinstance(event, Mapping):
                raise YoYoClawError(
                    "YOYOClaw returned an invalid SSE event.",
                    code="invalid_provider_response", category="provider",
                )
            if event.get("code") not in (None, "OK"):
                raise YoYoClawError(
                    "YOYOClaw text stream reported an error.",
                    code=str(event.get("code") or "provider_http_error")[:100],
                    category="provider",
                )
            value = event.get("data", event)
            if diagnostics is not None:
                diagnostics.response_metadata(event)
                if value is not event:
                    diagnostics.response_metadata(value)
            choices = value.get("choices", []) if isinstance(value, Mapping) else []
            if not isinstance(choices, list):
                return
            for choice in choices:
                if not isinstance(choice, Mapping):
                    continue
                delta = choice.get("delta", {})
                content = delta.get("content") if isinstance(delta, Mapping) else None
                if diagnostics is not None and isinstance(delta, Mapping) and delta.get("reasoning_content"):
                    diagnostics.mark("first_reasoning", started)
                if isinstance(content, str) and content:
                    if diagnostics is not None:
                        diagnostics.mark("first_content", started)
                        diagnostics.metrics["last_content_ms"] = diagnostics.elapsed_ms(started)
                    answer.append(content)

        try:
            lines = response.iter_lines(decode_unicode=True)
            for raw_line in lines:
                if raw_line is None:
                    continue
                line = raw_line.decode("utf-8") if isinstance(raw_line, bytes) else str(raw_line)
                if line == "":
                    consume("\n".join(event_data))
                    event_data.clear()
                    continue
                if line.startswith(":"):
                    continue
                if line.startswith("data:"):
                    event_data.append(line[5:].lstrip())
            if event_data:
                consume("\n".join(event_data))
            if diagnostics is not None:
                eof_ms = diagnostics.elapsed_ms(started)
                fields = {"stream_eof_ms": eof_ms}
                if "first_content_ms" in diagnostics.metrics:
                    fields["content_receive_ms"] = diagnostics.metrics["last_content_ms"] - diagnostics.metrics["first_content_ms"]
                if "done_ms" in diagnostics.metrics:
                    fields["done_to_eof_ms"] = max(0, eof_ms - diagnostics.metrics["done_ms"])
                diagnostics.record("stream_finished", **fields)
        except YoYoClawError:
            raise
        except Exception as exc:
            if _is_requests_error(exc):
                raise YoYoClawError(
                    "YOYOClaw text stream timed out." if _is_requests_timeout(exc)
                    else "YOYOClaw text stream was interrupted.",
                    code="provider_timeout" if _is_requests_timeout(exc) else "provider_connection_failed",
                    category="availability" if _is_requests_timeout(exc) else "network",
                ) from None
            raise
        if not saw_done:
            raise YoYoClawError(
                "YOYOClaw text stream ended before its completion marker.",
                code="incomplete_provider_response", category="network",
            )
        if not answer:
            raise YoYoClawError(
                "YOYOClaw text stream did not contain answer content.",
                code="invalid_provider_response", category="provider",
            )
        return "".join(answer)

    def text_chat(
        self, model: str, messages: list[dict[str, Any]], *, timeout: float = 180.0,
        diagnostics: TextRequestDiagnostics | None = None,
    ) -> str:
        tokens = self._ensure_token()
        payload = {
            "provider": "model-library",
            "model": model,
            "messages": messages,
            "stream": True,
        }
        session = self._session
        if session is None:
            _require_requests()
            raise AssertionError("requests session initialization failed")
        headers = {
            "Accept": "text/event-stream, application/json",
            "Content-Type": "application/json",
            "Authorization": f"Bearer {tokens.access}",
        }
        if self._fingerprint:
            headers["X-HCLAW-Device-Fingerprint"] = self._fingerprint
        started = diagnostics.clock() if diagnostics is not None else 0.0
        if diagnostics is not None:
            diagnostics.record("chat_started", requested_model=model, reported_model=None)
        try:
            with diagnostics.measure("headers_wait") if diagnostics is not None else nullcontext():
                response = session.request(
                    "POST", self.base_url + "/yoyoclaw/model/chat/completions",
                    data=_json_bytes(payload), headers=headers, timeout=(15, timeout),
                    allow_redirects=False, stream=True,
                )
        except Exception as exc:
            if _is_requests_error(exc):
                raise YoYoClawError(
                    "YOYOClaw text request timed out." if _is_requests_timeout(exc)
                    else "YOYOClaw text request failed.",
                    code="provider_timeout" if _is_requests_timeout(exc) else "provider_connection_failed",
                    category="availability" if _is_requests_timeout(exc) else "network",
                ) from None
            raise

        try:
            status = int(getattr(response, "status_code", 0) or 0)
            if diagnostics is not None:
                diagnostics.record("http_response", http_status=status)
            if not 200 <= status < 300:
                if status == 401:
                    self._expire_rejected_token(tokens)
                try:
                    result = response.json()
                except (ValueError, TypeError):
                    result = {}
                error = result.get("error") if isinstance(result, Mapping) and isinstance(result.get("error"), Mapping) else {}
                provider_code = error.get("code") or (result.get("code") if isinstance(result, Mapping) else None)
                provider_code = provider_code if isinstance(provider_code, str) and len(provider_code) <= 100 else "provider_http_error"
                category = "authentication" if status in {401, 403} else "rate_limit" if status == 429 else "network" if status >= 500 else "provider"
                raise YoYoClawError(
                    f"YOYOClaw text request failed (HTTP {status}, code={provider_code}).",
                    code=provider_code, category=category, retryable=False, status=status,
                )
            content_type = str(getattr(response, "headers", {}).get("Content-Type", "")).lower()
            if "json" in content_type:
                try:
                    result = self._text_from_non_stream_response(response.json(), diagnostics)
                    if diagnostics is not None:
                        diagnostics.mark("json_body_complete", started)
                    return result
                except (ValueError, TypeError):
                    raise YoYoClawError(
                        "YOYOClaw returned a non-JSON text response.",
                        code="invalid_provider_response", category="provider",
                    ) from None
            return self._text_from_sse_response(response, diagnostics, started)
        finally:
            close = getattr(response, "close", None)
            if callable(close):
                close()

    def generate_image_response(
        self, model: str, prompt: str, image_paths: tuple[Path, ...] = (),
    ) -> dict[str, Any]:
        payload = _image_generation_payload(model, prompt, tuple(Path(path) for path in image_paths))
        result = self.api(
            "POST", "/yoyoclaw/model/chat/completions", payload,
            timeout=600, creation=True, unwrap_data=False,
        )
        if not isinstance(result, Mapping):
            raise YoYoClawError("YOYOClaw image response is invalid.", code="invalid_provider_result", category="validation", ambiguous=True)
        if not _extract_image_url(result):
            raise YoYoClawError("YOYOClaw image response did not contain an image URL.", code="invalid_provider_result", category="validation", ambiguous=True)
        return dict(result)

    def generate_image(self, model: str, prompt: str, image_path: Path | None = None) -> str:
        result = self.generate_image_response(model, prompt, (image_path,) if image_path is not None else ())
        image_url = _extract_image_url(result)
        assert image_url is not None
        try:
            return _require_http_url(image_url)
        except ValueError:
            raise YoYoClawError("YOYOClaw returned an invalid image URL.", code="invalid_provider_result", category="validation", ambiguous=True) from None

    def download_generated_image(self, result: Mapping[str, Any], destination: Path) -> Path:
        image_url = _extract_image_url(result)
        if not image_url:
            raise YoYoClawError("YOYOClaw image response did not contain an image URL.", code="invalid_provider_result", category="validation")
        try:
            image_url = _require_http_url(image_url)
        except ValueError:
            raise YoYoClawError("YOYOClaw returned an invalid image URL.", code="invalid_provider_result", category="validation") from None
        return self.download(image_url, destination, MAX_IMAGE_BYTES)

    def submit_3d(self, model: str, image_path: Path) -> str:
        return self._submit_3d_payload({"model": model, "image_base64": self._encode_3d_image(image_path)})

    @staticmethod
    def _encode_3d_image(path: Path) -> str:
        try:
            raw = Path(path).read_bytes()
        except OSError:
            raise YoYoClawError("The YOYOClaw 3D reference image could not be read.", code="invalid_model_request", category="validation") from None
        if not raw:
            raise YoYoClawError("The YOYOClaw 3D reference image is empty.", code="invalid_model_request", category="validation")
        return base64.b64encode(raw).decode("ascii")

    def submit_multiview_3d(self, model: str, views: Mapping[str, Path]) -> str:
        if (not isinstance(views, Mapping) or "front" not in views or not 2 <= len(views) <= 4
                or not set(views).issubset({"front", "left", "right", "back"})):
            raise YoYoClawError("A front and one to three named auxiliary views are required.", code="invalid_model_request", category="validation")
        # Follow the existing integration script. The supplier chooses face
        # count and validates its own image/request limits on this single POST.
        payload = {"model": model, "image_base64": self._encode_3d_image(views["front"]),
                   "multi_view_images": [{"view_type": view, "view_image_base64": self._encode_3d_image(views[view])}
                                         for view in ("left", "right", "back") if view in views]}
        return self._submit_3d_payload(payload)

    def _submit_3d_payload(self, payload: Mapping[str, Any]) -> str:
        result = self.api("POST", "/yoyoclaw/model/chat/completions", payload, timeout=180, creation=True)
        task_id = result.get("id") if isinstance(result, Mapping) else None
        if not isinstance(task_id, str) or not task_id.strip():
            raise YoYoClawError("YOYOClaw did not return a 3D task reference.", code="missing_task_reference", category="validation", ambiguous=True)
        return task_id.strip()

    def wait_3d(
        self,
        model: str,
        task_id: str,
        *,
        stop_event: Any = None,
        progress: Callable[[int | float | None], None] | None = None,
        timeout: float = DEFAULT_TASK_TIMEOUT_SECONDS,
        interval: float = DEFAULT_POLL_INTERVAL_SECONDS,
    ) -> dict[str, Any]:
        task_id = task_id.strip() if isinstance(task_id, str) else ""
        if not task_id:
            raise YoYoClawError("A YOYOClaw task reference is required.", code="invalid_task_reference", category="validation")
        path = "/yoyoclaw/model/3d-model-library/tasks/" + quote(task_id, safe="") + "?" + urlencode({"model": model})
        deadline = self._monotonic() + timeout
        endpoint = safe_endpoint(self.base_url + path)
        retries = 0

        def check_cancelled() -> None:
            if stop_event is not None and stop_event.is_set():
                raise YoYoClawError("YOYOClaw task polling was cancelled locally.", code="provider_cancelled", category="cancellation")

        def pause(seconds: float) -> None:
            check_cancelled()
            seconds = min(seconds, max(0, deadline - self._monotonic()))
            if stop_event is not None:
                stop_event.wait(seconds)
            else:
                self._sleep(seconds)
            check_cancelled()

        while self._monotonic() < deadline:
            check_cancelled()
            try:
                result = self.api("GET", path, timeout=60, deadline=deadline)
                status = result.get("status") if isinstance(result, Mapping) else None
                if not isinstance(status, str) or not status.strip():
                    raise YoYoClawError(
                        "YOYOClaw 3D task response omitted a valid status.",
                        code="invalid_provider_response", category="provider", retryable=True,
                    )
                status = status.strip().lower()
            except YoYoClawError as error:
                check_cancelled()
                if not error.retryable:
                    raise
                if self._monotonic() >= deadline:
                    break
                if retries >= len(TASK_QUERY_RETRY_DELAYS):
                    diagnostic_event(
                        "yoyoclaw.task_query.exhausted", level="WARNING", endpoint=endpoint,
                        retries=retries, http_status=error.status, category=error.category,
                    )
                    raise YoYoClawError(
                        f"{error} Status queries stopped after repeated temporary errors; resume the existing task.",
                        code=error.code, category=error.category, retryable=True, status=error.status,
                    ) from None
                delay = min(TASK_QUERY_RETRY_DELAYS[retries], max(0, deadline - self._monotonic()))
                retries += 1
                diagnostic_event(
                    "yoyoclaw.task_query.retry", level="WARNING", endpoint=endpoint,
                    retry=retries, max_retries=len(TASK_QUERY_RETRY_DELAYS), delay_seconds=delay,
                    http_status=error.status, category=error.category,
                )
                pause(delay)
                continue
            check_cancelled()
            if self._monotonic() >= deadline:
                break
            if retries:
                diagnostic_event("yoyoclaw.task_query.recovered", endpoint=endpoint, retries=retries)
                retries = 0
            if progress is not None:
                value = result.get("progress")
                if isinstance(value, (int, float)):
                    progress(value)
            if status in {"completed", "succeeded", "success"}:
                return dict(result)
            if status in {"failed", "error", "cancelled", "canceled", "expired"}:
                provider_code, provider_message, request_id = _safe_provider_error(result)
                raise YoYoClawError(
                    f"YOYOClaw 3D task failed ({status}).", code="provider_task_failed", category="provider",
                    provider_code=provider_code, provider_message=provider_message, request_id=request_id,
                )
            pause(interval)
        diagnostic_event("yoyoclaw.task_query.timed_out", level="WARNING", endpoint=endpoint)
        raise _poll_timeout_error()

    def download(self, url: str, destination: str | os.PathLike[str], max_bytes: int,
                 *, progress: Callable[[int, int | None], None] | None = None) -> Path:
        try:
            target_url = _require_http_url(url)
        except ValueError:
            raise YoYoClawError("YOYOClaw returned an invalid download URL.", code="unsafe_artifact", category="security") from None
        path = Path(destination)
        temporary = path.with_name(path.name + ".part")
        total = 0
        try:
            session = self._session
            if session is None:
                _require_requests()
                raise AssertionError("requests session initialization failed")
            response = session.get(target_url, stream=True, timeout=(15, 180), allow_redirects=False)
            status = int(getattr(response, "status_code", 0) or 0)
            if status != 200:
                raise YoYoClawError(f"YOYOClaw artifact download failed (HTTP {status}).", code="artifact_download_failed",
                                   category="network", retryable=status >= 500, status=status)
            headers = getattr(response, "headers", {})
            length = str(headers.get("Content-Length", ""))
            expected_size = int(length) if length.isascii() and length.isdigit() and len(length) <= 20 else 0
            # requests may decode the body, so an encoded wire length cannot
            # measure decoded file progress.
            if headers.get("Content-Encoding", "identity").lower() != "identity":
                expected_size = 0
            if progress is not None:
                progress(0, expected_size or None)
            path.parent.mkdir(parents=True, exist_ok=True)
            temporary.unlink(missing_ok=True)
            with temporary.open("wb") as stream:
                for chunk in response.iter_content(1024 * 1024):
                    if not chunk:
                        continue
                    total += len(chunk)
                    if total > max_bytes:
                        raise YoYoClawError("YOYOClaw artifact exceeds the local size limit.", code="artifact_too_large", category="validation")
                    stream.write(chunk)
                    if progress is not None:
                        progress(total, expected_size or None)
            if total == 0:
                raise YoYoClawError("YOYOClaw artifact is empty.", code="invalid_provider_result", category="validation")
            temporary.replace(path)
            return path
        except YoYoClawError:
            temporary.unlink(missing_ok=True)
            raise
        except Exception as exc:
            temporary.unlink(missing_ok=True)
            if _is_requests_error(exc):
                raise YoYoClawError("YOYOClaw artifact download failed; do not resubmit the task.", code="artifact_download_failed", category="network", retryable=True) from None
            raise

    def download_result_artifact(
        self,
        task_result: Mapping[str, Any],
        output_path: str | os.PathLike[str],
        max_bytes: int = MAX_MODEL_BYTES,
        *,
        output_format: str = "glb",
        progress: Callable[[int, int | None], None] | None = None,
    ) -> Path:
        assets = task_result.get("data") if isinstance(task_result, Mapping) else None
        if not isinstance(assets, list):
            raise YoYoClawError("YOYOClaw 3D result did not contain an asset list.", code="invalid_provider_result", category="validation")
        wanted = output_format.lower().strip()
        candidates: list[str] = []
        for item in assets:
            if not isinstance(item, Mapping) or not isinstance(item.get("url"), str):
                continue
            url = item["url"].strip()
            suffix = Path(urlsplit(url).path).suffix.lower()
            if wanted == "glb" and suffix == ".glb":
                candidates.insert(0, url)
            elif wanted == "obj" and suffix in {".zip", ".obj"}:
                candidates.append(url)
        if not candidates:
            raise YoYoClawError("YOYOClaw did not return the selected model format.", code="invalid_provider_result", category="validation")
        options = {"progress": progress} if progress is not None else {}
        return self.download(candidates[0], output_path, max_bytes, **options)
