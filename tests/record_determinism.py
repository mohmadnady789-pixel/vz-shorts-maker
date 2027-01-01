from __future__ import annotations
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
STYLE_IDS = [
    "neon_bento", "bold_quote", "real_estate_fast", "explainer_doc", "dark_ui_infographic",
    "islamic_reminder", "news_alert", "tech_breakdown", "finance_pulse", "learn_steps",
]

def stream_hash(path: Path, selector: str) -> str:
    result = subprocess.run(
        ["ffmpeg", "-hide_banner", "-v", "error", "-threads", "2", "-i", str(path),
         "-map", selector, "-f", "hash", "-hash", "sha256", "-"],
        cwd=ROOT, text=True, capture_output=True, check=True,
    )
    match = re.search(r"SHA256=([0-9a-f]{64})", result.stdout.strip())
    if not match:
        raise RuntimeError(f"No {selector} stream hash for {path}: {result.stdout!r}")
    return match.group(1)


def main() -> int:
    if len(sys.argv) != 3:
        raise SystemExit("usage: record_determinism.py STYLE_ID REPEAT_MP4")
    style_id = sys.argv[1]
    if style_id not in STYLE_IDS:
        raise SystemExit(f"unknown style: {style_id}")
    base = ROOT / "acceptance_artifacts" / f"{style_id}.mp4"
    repeat = Path(sys.argv[2]).resolve()
    h1, h2 = stream_hash(base, "0:v:0"), stream_hash(repeat, "0:v:0")
    a1, a2 = stream_hash(base, "0:a:0"), stream_hash(repeat, "0:a:0")
    if h1 != h2:
        raise AssertionError(f"frame sequence mismatch for {style_id}: {h1} != {h2}")
    if a1 != a2:
        raise AssertionError(f"decoded audio mismatch for {style_id}: {a1} != {a2}")
    report = ROOT / "acceptance_artifacts" / "styles-acceptance-results.json"
    entries = json.loads(report.read_text(encoding="utf-8")) if report.exists() else []
    by_style = {entry["style"]: entry for entry in entries}
    entry = by_style.setdefault(style_id, {"style": style_id})
    entry["frame_sha256"] = h1
    entry["audio_sha256"] = a1
    entry["determinism"] = "PASS: identical decoded video frames and audio samples across two independent renders"
    merged = [by_style[s] for s in STYLE_IDS if s in by_style]
    report.write_text(json.dumps(merged, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"[PASS] {style_id}: identical frame SHA-256 {h1}; audio SHA-256 {a1}")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
