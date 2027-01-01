from __future__ import annotations

import argparse
import json
import subprocess
import sys
from pathlib import Path

STYLE_IDS = [
    "neon_bento", "bold_quote", "real_estate_fast", "explainer_doc", "dark_ui_infographic",
    "islamic_reminder", "news_alert", "tech_breakdown", "finance_pulse", "learn_steps",
]


def main() -> int:
    parser = argparse.ArgumentParser(description="Validate all ten StylePacks against the compiled Core validator.")
    parser.add_argument("project_root", type=Path)
    parser.add_argument("--build-dir", type=Path, default=Path("build"))
    args = parser.parse_args()
    root = args.project_root.resolve()
    build_dir = args.build_dir if args.build_dir.is_absolute() else root / args.build_dir
    styles = root / "styles"
    style_files = sorted(styles.glob("*.json"))
    ids = {json.loads(p.read_text(encoding="utf-8"))["id"] for p in style_files}
    assert len(style_files) == 10 and ids == set(STYLE_IDS), (len(style_files), ids)
    cli = build_dir / ("vz-shorts.exe" if sys.platform == "win32" else "vz-shorts")
    for style_id in STYLE_IDS:
        data = json.loads((styles / f"{style_id}.json").read_text(encoding="utf-8"))
        assert data["layout"]["caption_box"]["enabled"] is True
        assert data["audio"]["mode"] == "voice_with_sfx"
        assert data["audio"]["sfx_allowed"] == ["whoosh", "click"]
        assert data["audio"]["sfx_tonal"] is False
        assert data["audio"]["tts_engine"] == "silma"
        assert data["audio"]["tts_voice"] == "ar_msa_default"
        assert data["audio"]["loudness"] == {"target_lufs": -14, "true_peak_db": -1}
        policy = data["assets_policy"]
        assert policy["allow_procedural_only"] is True
        assert policy["allow_still_images"] is False and policy["allow_broll"] is False
        assert policy["allow_external_assets"] is False and policy["allow_music"] is False
        assert policy["allow_characters_with_features"] is False
        result = subprocess.run(
            [str(cli), "--dry-run", "--title", "اختبار النمط", "--desc", "معلومة أولى. معلومة ثانية.",
             "--style", style_id, "--styles", str(styles)],
            cwd=root, text=True, encoding="utf-8", capture_output=True,
        )
        if result.returncode != 0:
            raise AssertionError(f"{style_id} rejected by Core StylePack validator:\n{result.stderr}")
        parsed = json.loads(result.stdout)
        assert parsed["schema_version"] == "3.1" and parsed["style_id"] == style_id
    news = json.loads((styles / "news_alert.json").read_text(encoding="utf-8"))
    assert news["layout"]["top_bar"]["text"] == "خبر عاجل"
    learn = json.loads((styles / "learn_steps.json").read_text(encoding="utf-8"))
    assert learn["theme"]["bg"] == "#FFFFFF" and learn["theme"]["text"] == "#0F172A"
    print("10 StylePacks v3.1 validated by Core: caption, audio and procedural asset policies PASS.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
