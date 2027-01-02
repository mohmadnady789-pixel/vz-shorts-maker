#!/usr/bin/env python3
"""Validate the small, allowlisted Windows application update archive."""
from __future__ import annotations

import pathlib
import sys
import zipfile

archive = pathlib.Path(sys.argv[1])
if not archive.is_file():
    raise SystemExit(f"missing update archive: {archive}")

with zipfile.ZipFile(archive) as package:
    names = [name.replace("\\", "/") for name in package.namelist() if not name.endswith("/")]
    if len(names) < 14:
        raise SystemExit(f"update archive is unexpectedly small: {len(names)} files")

    required = {"vz-shorts.exe", "LICENSE"}
    missing = required.difference(names)
    if missing:
        raise SystemExit(f"update archive is missing required files: {sorted(missing)}")

    for folder in ("styles/", "resources/", "licenses/"):
        if not any(name.startswith(folder) for name in names):
            raise SystemExit(f"update archive is missing {folder}")

    if sum(name.startswith("styles/") and name.lower().endswith(".json") for name in names) != 10:
        raise SystemExit("update archive must contain all ten StylePacks")

    allowed_roots = {"vz-shorts.exe", "LICENSE", "styles", "resources", "licenses"}
    for name in names:
        path = pathlib.PurePosixPath(name)
        if path.is_absolute() or ".." in path.parts:
            raise SystemExit(f"unsafe update archive path: {name}")
        if path.parts[0] not in allowed_roots:
            raise SystemExit(f"unexpected top-level item in update archive: {name}")
        if path.parts[0] == "styles" and (len(path.parts) != 2 or path.suffix.lower() != ".json"):
            raise SystemExit(f"unexpected StylePack path: {name}")
        if path.parts[0] in {"resources", "licenses"} and len(path.parts) != 2:
            raise SystemExit(f"unexpected nested update path: {name}")

    forbidden = [name for name in names if name.lower().endswith(".dll") or name.lower().startswith("ffmpeg/")]
    if forbidden:
        raise SystemExit(f"heavy runtime files must not be in incremental updates: {forbidden[:5]}")

print(f"Incremental update ZIP: PASS ({len(names)} files)")
