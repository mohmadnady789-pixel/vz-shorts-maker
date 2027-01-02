#!/usr/bin/env python3
"""Regression test: Qt style plugins must not leak into incremental updates."""
from __future__ import annotations

from pathlib import Path
import sys
import tempfile
import zipfile

# Running this file directly sets sys.path[0] to tests/, so add the repository root.
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from tools.release.create_update_package import (
    EXPECTED_STYLEPACKS,
    build_update_package,
)

with tempfile.TemporaryDirectory(prefix="vz-update-builder-test-") as temp:
    root = Path(temp)
    deploy = root / "deploy"
    (deploy / "styles").mkdir(parents=True)
    (deploy / "resources").mkdir()
    (deploy / "licenses").mkdir()

    (deploy / "vz-shorts.exe").write_bytes(b"MZ" + b"\0" * 150_000)
    (deploy / "LICENSE").write_text("VZ test license\n", encoding="utf-8")

    for name in EXPECTED_STYLEPACKS:
        (deploy / "styles" / name).write_text('{"audio":{"tts_engine":"nabra"}}\n', encoding="utf-8")

    # windeployqt creates this Qt plugin in the same folder name as StylePacks.
    (deploy / "styles" / "qwindowsvistastyle.dll").write_bytes(b"Qt style plugin")
    (deploy / "styles" / "nested-plugin-dir").mkdir()
    (deploy / "styles" / "nested-plugin-dir" / "unrelated.dll").write_bytes(b"nested Qt plugin")

    (deploy / "resources" / "nabra_node.mjs").write_text("// local adapter\n", encoding="utf-8")
    (deploy / "resources" / "dark.qss").write_text("QWidget {}\n", encoding="utf-8")
    (deploy / "licenses" / "THIRD_PARTY_NOTICES.txt").write_text("Third-party notices\n", encoding="utf-8")

    output = root / "VZ-Shorts-Maker-Update.zip"
    build_update_package(deploy, output)

    with zipfile.ZipFile(output) as archive:
        names = set(archive.namelist())
    assert len([name for name in names if name.startswith("styles/") and name.endswith(".json")]) == 10
    assert "styles/qwindowsvistastyle.dll" not in names
    assert not any(name.lower().endswith(".dll") for name in names)
    assert "resources/nabra_node.mjs" in names
    assert "licenses/THIRD_PARTY_NOTICES.txt" in names

print("Update package builder regression: PASS")
