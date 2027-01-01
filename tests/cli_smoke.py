from __future__ import annotations

import json
import subprocess
import sys
import tempfile
from pathlib import Path


def run(args: list[str]) -> subprocess.CompletedProcess[str]:
    return subprocess.run(args, check=True, text=True, encoding="utf-8", capture_output=True)


def main() -> int:
    if len(sys.argv) != 3:
        raise SystemExit("usage: cli_smoke.py PATH_TO_VZ_SHORTS PATH_TO_STYLES")
    cli = str(Path(sys.argv[1]).resolve())
    styles = str(Path(sys.argv[2]).resolve())

    version = run([cli, "--version"]).stdout.strip()
    assert version.startswith("VZ Shorts Maker "), version
    run([cli, "--help"])

    no_voice = subprocess.run([cli, "--cli", "--title", "عنوان", "--desc", "وصف", "--style", "neon_bento", "--out", "must-not-render.mp4"], text=True, capture_output=True)
    assert no_voice.returncode == 2 and "Arabic TTS is required" in no_voice.stderr, no_voice.stderr

    common = [
        "--cli", "--title", "اختبار الأوامر", "--desc",
        "جملة أولى. جملة ثانية. وخاتمة قصيرة.",
        "--style", "neon_bento", "--styles", styles,
    ]
    dry_run = run([cli, *common, "--dry-run"])
    dry_plan = json.loads(dry_run.stdout)
    assert dry_plan["style_id"] == "neon_bento", dry_plan
    assert dry_plan["scenes"][0]["type"] == "hook", dry_plan
    assert dry_plan["scenes"][-1]["type"] == "cta", dry_plan

    with tempfile.TemporaryDirectory(prefix="vz-cli-smoke-") as temp:
        plan_path = Path(temp) / "nested" / "plan.json"
        saved = run([cli, *common, "--plan-only", "--out", str(plan_path)])
        assert "Validated plan saved:" in saved.stdout, saved.stdout
        parsed = json.loads(plan_path.read_text(encoding="utf-8"))
        assert parsed == dry_plan, (parsed, dry_plan)

    print("CLI smoke tests passed: version, help, dry-run JSON, and --plan-only file output.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
