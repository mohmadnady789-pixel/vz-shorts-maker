from __future__ import annotations
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
STYLE_IDS = [
    "neon_bento", "bold_quote", "real_estate_fast", "explainer_doc", "dark_ui_infographic",
    "islamic_reminder", "news_alert", "tech_breakdown", "finance_pulse", "learn_steps",
]

def main() -> int:
    if len(sys.argv) != 2 or sys.argv[1] not in STYLE_IDS:
        raise SystemExit("usage: render_repeat.py STYLE_ID")
    style = sys.argv[1]
    sys.path.insert(0, str(ROOT / "tests"))
    from styles_acceptance import plan_for
    cli = ROOT / "build-styles" / ("vz-shorts.exe" if os.name == "nt" else "vz-shorts")
    output = ROOT / "acceptance_artifacts" / "repeats" / f"{style}.mp4"
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="vz-style-repeat-") as temp:
        plan_path = Path(temp) / f"{style}.json"
        plan_path.write_text(json.dumps(plan_for(style), ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        command = [str(cli), "--cli", "--style", style, "--styles", str(ROOT / "styles"),
                   "--plan-json", str(plan_path), "--sfx-preview", "--vcodec", "libopenh264", "--out", str(output)]
        result = subprocess.run(command, cwd=ROOT, text=True, capture_output=True)
        if result.returncode:
            raise RuntimeError(f"repeat render failed for {style}:\n{result.stdout}\n{result.stderr}")
    print(f"repeat render PASS: {style} -> {output.name}")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
