#!/usr/bin/env python3
"""Create a strict, small Windows update ZIP from an installed app staging folder.

Qt deployment plugins may coexist in deploy/styles (for example
qwindowsvistastyle.dll). They belong in the full Setup/Portable distribution,
not in the incremental application update. Only the ten StylePack JSON files
are copied into the update archive.
"""
from __future__ import annotations

import argparse
import os
from pathlib import Path
import tempfile
import zipfile

EXPECTED_STYLEPACKS = {
    "bold_quote.json",
    "dark_ui_infographic.json",
    "explainer_doc.json",
    "finance_pulse.json",
    "islamic_reminder.json",
    "learn_steps.json",
    "neon_bento.json",
    "news_alert.json",
    "real_estate_fast.json",
    "tech_breakdown.json",
}


def _add_file(archive: zipfile.ZipFile, source: Path, archive_name: str) -> None:
    if source.is_symlink() or not source.is_file():
        raise ValueError(f"update source must be a regular file: {source}")
    archive.write(source, archive_name.replace("\\", "/"))


def _add_flat_directory(
    archive: zipfile.ZipFile,
    source_dir: Path,
    archive_root: str,
    *,
    require_files: bool = True,
) -> int:
    if not source_dir.is_dir():
        raise ValueError(f"required update folder is missing: {source_dir}")
    count = 0
    for item in sorted(source_dir.iterdir(), key=lambda p: p.name.casefold()):
        if item.is_dir():
            raise ValueError(f"nested update folder is not allowed: {item}")
        if item.is_symlink() or not item.is_file():
            raise ValueError(f"update source must be a regular file: {item}")
        _add_file(archive, item, f"{archive_root}/{item.name}")
        count += 1
    if require_files and count == 0:
        raise ValueError(f"update folder is empty: {source_dir}")
    return count


def build_update_package(deploy_dir: Path, output_zip: Path) -> int:
    deploy_dir = deploy_dir.resolve(strict=True)
    if not deploy_dir.is_dir():
        raise ValueError(f"deploy path is not a directory: {deploy_dir}")

    executable = deploy_dir / "vz-shorts.exe"
    license_file = deploy_dir / "LICENSE"
    styles_dir = deploy_dir / "styles"
    resources_dir = deploy_dir / "resources"
    licenses_dir = deploy_dir / "licenses"

    style_files = {
        path.name: path
        for path in styles_dir.iterdir()
        if path.is_file() and path.suffix.lower() == ".json"
    } if styles_dir.is_dir() else {}
    missing_styles = EXPECTED_STYLEPACKS.difference(style_files)
    unexpected_styles = set(style_files).difference(EXPECTED_STYLEPACKS)
    if missing_styles or unexpected_styles:
        raise ValueError(
            "StylePack set mismatch; "
            f"missing={sorted(missing_styles)}, unexpected={sorted(unexpected_styles)}"
        )

    output_zip.parent.mkdir(parents=True, exist_ok=True)
    fd, temp_name = tempfile.mkstemp(
        prefix=output_zip.stem + ".",
        suffix=".tmp",
        dir=output_zip.parent,
    )
    os.close(fd)
    temp_path = Path(temp_name)
    try:
        with zipfile.ZipFile(
            temp_path,
            mode="w",
            compression=zipfile.ZIP_DEFLATED,
            compresslevel=9,
        ) as archive:
            _add_file(archive, executable, "vz-shorts.exe")
            _add_file(archive, license_file, "LICENSE")
            for name in sorted(EXPECTED_STYLEPACKS):
                _add_file(archive, style_files[name], f"styles/{name}")

            _add_flat_directory(archive, resources_dir, "resources")
            _add_flat_directory(archive, licenses_dir, "licenses")

        # Verify the written archive before replacing the destination.
        with zipfile.ZipFile(temp_path, "r") as archive:
            names = [entry.filename for entry in archive.infolist() if not entry.is_dir()]
            if len(names) != len(set(names)):
                raise ValueError("duplicate paths were generated in the update archive")
            if sum(name.startswith("styles/") for name in names) != len(EXPECTED_STYLEPACKS):
                raise ValueError("the update archive does not contain exactly ten StylePacks")
            forbidden = [
                name for name in names
                if name.lower().endswith((".dll", ".pyd", ".node"))
                or name.lower().startswith("ffmpeg/")
            ]
            if forbidden:
                raise ValueError(f"runtime binaries must not be in incremental updates: {forbidden[:5]}")

        temp_path.replace(output_zip)
    finally:
        if temp_path.exists():
            temp_path.unlink()

    with zipfile.ZipFile(output_zip, "r") as archive:
        count = len([entry for entry in archive.infolist() if not entry.is_dir()])
    print(f"Incremental update ZIP: PASS ({count} allowlisted files)")
    return count


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("deploy_dir", type=Path)
    parser.add_argument("output_zip", type=Path)
    args = parser.parse_args()
    build_update_package(args.deploy_dir, args.output_zip)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
