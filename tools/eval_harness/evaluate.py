#!/usr/bin/env python3
"""Deterministic, offline StylePack/ScenePlan smoke harness for all shipped styles."""
from __future__ import annotations
import json, subprocess, sys
from pathlib import Path

STYLE_IDS = ["neon_bento", "bold_quote", "real_estate_fast", "explainer_doc", "dark_ui_infographic", "islamic_reminder", "news_alert", "tech_breakdown", "finance_pulse", "learn_steps"]

def main() -> int:
    if len(sys.argv) != 3:
        raise SystemExit("usage: evaluate.py PROJECT_ROOT VZ_SHORTS_EXECUTABLE")
    root, cli = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
    cases = [json.loads(line) for line in (root / "tools/eval_harness/cases.jsonl").read_text(encoding="utf-8").splitlines() if line.strip()]
    assert len(cases) >= 10
    assert {case["style_id"] for case in cases} == set(STYLE_IDS)
    for case in cases:
        result = subprocess.run([str(cli), "--dry-run", "--title", case["title"], "--desc", case["description"], "--style", case["style_id"], "--styles", str(root / "styles")], cwd=root, capture_output=True, text=True, encoding="utf-8")
        if result.returncode:
            raise SystemExit(f"case {case['case_id']} failed: {result.stderr}")
        plan = json.loads(result.stdout)
        assert plan["schema_version"] == "3.1" and plan["style_id"] == case["style_id"]
        types = [scene["type"] for scene in plan["scenes"]]
        assert types[0] == "hook" and types[-1] == "cta", (case["case_id"], types)
    print(f"Eval harness PASS: {len(cases)} cases across 10 styles; no model/network calls.")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
