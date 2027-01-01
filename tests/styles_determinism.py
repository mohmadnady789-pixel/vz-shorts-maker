from __future__ import annotations
import json
import os
import sys
import tempfile
import time
from pathlib import Path
from styles_acceptance import ROOT, STYLE_IDS, plan_for, frame_hashes, run, run_render


def main() -> int:
    if len(sys.argv) < 2:
        raise SystemExit("usage: styles_determinism.py STYLE_ID [RESULTS_JSON]")
    style_id = sys.argv[1]
    if style_id not in STYLE_IDS:
        raise SystemExit(f"unknown style: {style_id}")
    output = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else ROOT / "acceptance_artifacts" / "styles-acceptance-results.json"
    output.parent.mkdir(parents=True, exist_ok=True)
    cli = ROOT / "build-styles" / ("vz-shorts.exe" if os.name == "nt" else "vz-shorts")
    with tempfile.TemporaryDirectory(prefix=f"vz-determinism-{style_id}-") as td:
        temp = Path(td)
        plan_path = temp / f"{style_id}.json"
        plan_path.write_text(json.dumps(plan_for(style_id), ensure_ascii=False, indent=2), encoding="utf-8")
        hashes = []
        durations = []
        for pass_no in (1, 2):
            start = time.monotonic()
            rendered = temp / f"{style_id}-{pass_no}.mp4"
            run_render([str(cli), "--cli", "--style", style_id, "--styles", str(ROOT / "styles"),
                        "--plan-json", str(plan_path), "--sfx-preview", "--vcodec", "libopenh264", "--out", str(rendered)],
                       temp / f"render-{pass_no}.log")
            durations.append(round(time.monotonic() - start, 2))
            hashes.append(frame_hashes(rendered))
            print(f"{style_id} deterministic pass {pass_no}: {durations[-1]}s, frame stream SHA256={hashes[-1]}", flush=True)
        if hashes[0] != hashes[1]:
            raise AssertionError(f"frame stream differs for {style_id}: {hashes[0]} != {hashes[1]}")
    entries = json.loads(output.read_text(encoding="utf-8")) if output.exists() else []
    by_style = {entry["style"]: entry for entry in entries}
    entry = by_style.setdefault(style_id, {"style": style_id})
    entry["frame_sha256"] = hashes[0]
    entry["determinism"] = "PASS: identical decoded frame stream across two independent renders"
    entry["repeat_render_seconds"] = durations
    merged = [by_style[s] for s in STYLE_IDS if s in by_style]
    output.write_text(json.dumps(merged, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"[PASS] {style_id}: deterministic frame hash confirmed.", flush=True)
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
