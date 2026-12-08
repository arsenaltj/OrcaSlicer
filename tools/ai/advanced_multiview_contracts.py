"""Advanced-only, transport-neutral multiview identities and input contracts."""
from __future__ import annotations

import hashlib
import json
import uuid
from typing import Any, Mapping

from model_contracts import MAX_PROMPT_BYTES, RequestError
from model_request import _normalize_custom_style, _normalize_style

VIEWS = ("front", "left", "back", "right")
LEGACY_VIEW_CONTRACT_SCHEMA = "advanced-relative-camera-v2"
SIDE_VIEW_CONTRACT_SCHEMA = "advanced-relative-camera-v3"
VIEW_CONTRACT_SCHEMA = "advanced-relative-camera-v4"
GROUP_SCHEMA = "advanced-multiview-group-v1"
OPERATION_SCHEMA = "advanced-multiview-operation-v1"
VERSION_SCHEMA = "advanced-multiview-design-v1"
PLAN_SCHEMA = "advanced-multiview-plan-v1"
CREATION_KIND = "advanced_multiview_v1"
MAX_GROUP_BYTES = 256 * 1024
MAX_RECORD_BYTES = 256 * 1024
ACTIVE_ATTEMPTS = frozenset({"planned", "blocked", "queued", "submitting", "running"})
MAX_DISPLAY_NAME_BYTES = 240

LEGACY_VIEW_CAMERA_CONTRACTS = {
    "front": {
        "signed_yaw_degrees": 0,
        "top_view_orbit": "none",
        "camera_result": "Use the exact main-reference camera as the zero-degree view.",
        "conditional_screen_result": "Preserve the main reference's existing semantic orientation exactly.",
    },
    "left": {
        "signed_yaw_degrees": 90,
        "top_view_orbit": "clockwise",
        "camera_result": "Move the camera to the relative-left side of the frozen subject.",
        "conditional_screen_result": (
            "If the subject's semantic front approximately faces the zero-degree camera, show its physical left side; "
            "a human or animal nose points toward image-right and the left ear/left-side features are the near side."
        ),
    },
    "back": {
        "signed_yaw_degrees": 180,
        "top_view_orbit": "half-turn",
        "camera_result": "Move the camera to the side opposite the zero-degree main-reference camera.",
        "conditional_screen_result": (
            "If the subject's semantic front approximately faces the zero-degree camera, show the physical rear; "
            "front-only facial or facade details must not remain visible."
        ),
    },
    "right": {
        "signed_yaw_degrees": -90,
        "top_view_orbit": "counterclockwise",
        "camera_result": "Move the camera to the relative-right side of the frozen subject.",
        "conditional_screen_result": (
            "If the subject's semantic front approximately faces the zero-degree camera, show its physical right side; "
            "a human or animal nose points toward image-left and the right ear/right-side features are the near side."
        ),
    },
}


VIEW_CAMERA_CONTRACTS = {
    **LEGACY_VIEW_CAMERA_CONTRACTS,
    "left": {
        "signed_yaw_degrees": -90,
        "top_view_orbit": "counterclockwise",
        "camera_result": "Move only the camera to the subject's own left side.",
    },
    "right": {
        "signed_yaw_degrees": 90,
        "top_view_orbit": "clockwise",
        "camera_result": "Move only the camera to the subject's own right side.",
    },
}


def view_contract_snapshot(*, legacy: bool = False) -> dict[str, Any]:
    """Freeze the current camera contract or reconstruct the default for old records."""
    contracts = LEGACY_VIEW_CAMERA_CONTRACTS if legacy else VIEW_CAMERA_CONTRACTS
    return {
        "schema": LEGACY_VIEW_CONTRACT_SCHEMA if legacy else VIEW_CONTRACT_SCHEMA,
        "views": {view: dict(contracts[view]) for view in VIEWS},
    }


def identity(value: Any, name: str = "id") -> str:
    if not isinstance(value, str):
        raise RequestError("invalid_request", f"{name} must be a canonical UUID.", 400)
    try:
        normalized = str(uuid.UUID(value))
    except ValueError:
        raise RequestError("invalid_request", f"{name} must be a canonical UUID.", 400) from None
    if value != normalized:
        raise RequestError("invalid_request", f"{name} must be a canonical UUID.", 400)
    return normalized


def new_id() -> str:
    return str(uuid.uuid4())


def fingerprint(value: Any) -> str:
    return hashlib.sha256(json.dumps(value, ensure_ascii=False, sort_keys=True,
                                     separators=(",", ":"), allow_nan=False).encode("utf-8")).hexdigest()


def text(value: Any, name: str, maximum: int, *, required: bool = False) -> str:
    if not isinstance(value, str) or len(value.strip().encode("utf-8")) > maximum:
        raise RequestError("invalid_request", f"{name} must be text within its byte limit.", 400)
    value = value.strip()
    if required and not value:
        raise RequestError("invalid_request", f"{name} is required.", 400)
    return value


def display_name(value: Any) -> str:
    value = text(value, "display_name", MAX_DISPLAY_NAME_BYTES)
    if any(ord(character) < 32 for character in value):
        raise RequestError("invalid_request", "display_name must be a single line.", 400)
    return value


def draft_fields(value: Mapping[str, Any]) -> dict[str, Any]:
    """Reuse existing style semantics, without mutating the legacy defaults."""
    if not isinstance(value, Mapping):
        raise RequestError("invalid_request", "A draft object is required.", 400)
    style = _normalize_style(value.get("style"))
    provider = value.get("design_provider", "gpt")
    if not isinstance(provider, str) or provider not in {"gpt", "yoyoclaw"}:
        raise RequestError("invalid_request", "Unsupported design provider.", 400)
    return {
        "prompt": text(value.get("prompt", ""), "prompt", MAX_PROMPT_BYTES),
        "style": style,
        "custom_style": _normalize_custom_style(value.get("custom_style", ""), style),
        "design_provider": provider,
        "design_model": text(value.get("design_model", ""), "design_model", 256),
    }


def targets(value: Any, *, default_all: bool = True) -> tuple[str, ...]:
    if value is None:
        value = []
    if not isinstance(value, (list, tuple)) or any(not isinstance(v, str) or v not in VIEWS for v in value):
        raise RequestError("invalid_request", "Named front, left, back and right views are required.", 400)
    if len(value) != len(set(value)):
        raise RequestError("invalid_request", "Duplicate view names are not allowed.", 400)
    if not value and default_all:
        return VIEWS
    return tuple(view for view in VIEWS if view in value)


def design_request_fields(value: Any) -> dict[str, Any]:
    """Explicit advanced intent; absence is handled only by legacy callers."""
    if (not isinstance(value, Mapping) or type(value.get("version")) is not int
            or not isinstance(value.get("scope"), str)
            or value["version"] != 1 or value.get("scope") not in {"all_inputs", "single_view"}):
        raise RequestError("invalid_request", "A supported advanced design scope is required.", 400)
    if value["scope"] == "all_inputs":
        if set(value) - {"version", "scope", "input_mode"}:
            raise RequestError("invalid_request", "A full-input request cannot contain a local edit.", 400)
        intent = {"version": 1, "scope": "all_inputs"}
        if "input_mode" in value:
            mode = value["input_mode"]
            if mode not in ("image", "text", "image_text"):
                raise RequestError("invalid_request", "A supported advanced input mode is required.", 400)
            intent["input_mode"] = mode
        return intent
    if (set(value) != {"version", "scope", "target_view", "local_prompt"}
            or value["target_view"] not in VIEWS):
        raise RequestError("invalid_request", "A single named design direction is required.", 400)
    local_prompt = value["local_prompt"]
    if not isinstance(local_prompt, str) or len(local_prompt.encode("utf-8")) > MAX_PROMPT_BYTES:
        raise RequestError("invalid_request", "local_prompt must be text within its byte limit.", 400)
    return {"version": 1, "scope": "single_view", "target_view": value["target_view"],
            "local_prompt": local_prompt}


def design_targets(group: Mapping[str, Any]) -> tuple[str, ...]:
    """The direction domain is fixed; a user's image operation need not use all of it."""
    if group.get("source") == "image":
        return tuple(view for view in VIEWS if group.get("uploads", {}).get(view))
    return VIEWS if group.get("saved_draft", {}).get("prompt", "").strip() else ()


def revision(value: Any) -> int:
    if isinstance(value, bool) or not isinstance(value, int) or value < 0:
        raise RequestError("invalid_request", "expected_group_revision must be a nonnegative integer.", 400)
    return value


def check_revision(group: Mapping[str, Any], expected: Any) -> None:
    if group["revision"] != revision(expected):
        raise RequestError("revision_conflict", "The group changed; refresh before submitting.", 409)
