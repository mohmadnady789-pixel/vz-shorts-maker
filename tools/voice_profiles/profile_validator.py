"""Strict metadata validation for the optional local My Voice feature.

This module validates metadata only. It does not create profiles, encrypt files,
record audio, or synthesize speech.
"""
from __future__ import annotations
import re
from pathlib import Path
from typing import Any

_PROFILE_ID = re.compile(r"^[a-f0-9]{32}$")
_ALLOWED_ENGINES = {"silma", "cosyvoice", "openvoice"}
_REQUIRED = {"id", "label", "created_at", "engine", "engine_version", "consent"}

class ProfileValidationError(ValueError):
    pass

def validate_profile_metadata(profile_root: Path, profile_id: str, metadata: dict[str, Any]) -> Path:
    if not isinstance(profile_id, str) or not _PROFILE_ID.fullmatch(profile_id):
        raise ProfileValidationError("profile id must be 32 lowercase hexadecimal characters")
    if not isinstance(metadata, dict):
        raise ProfileValidationError("meta.json must contain an object")
    missing = _REQUIRED - metadata.keys()
    if missing:
        raise ProfileValidationError("missing metadata fields: " + ", ".join(sorted(missing)))
    if metadata.get("consent") is not True:
        raise ProfileValidationError("explicit consent=true is required")
    if metadata.get("id") != profile_id:
        raise ProfileValidationError("metadata id does not match directory id")
    if metadata.get("engine") not in _ALLOWED_ENGINES:
        raise ProfileValidationError("engine is not on the permitted candidate allowlist")
    for field in ("label", "created_at", "engine_version"):
        if not isinstance(metadata.get(field), str) or not metadata[field].strip():
            raise ProfileValidationError(f"{field} must be a non-empty string")
    root = profile_root.resolve()
    candidate = (root / profile_id).resolve()
    if candidate.parent != root:
        raise ProfileValidationError("profile path escapes the voice_profiles root")
    return candidate
