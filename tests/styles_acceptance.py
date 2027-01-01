from __future__ import annotations

import hashlib
import json
import os
import re
import subprocess
import sys
import tempfile
import time
import numpy as np
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
STYLE_IDS = [
    "neon_bento", "bold_quote", "real_estate_fast", "explainer_doc", "dark_ui_infographic",
    "islamic_reminder", "news_alert", "tech_breakdown", "finance_pulse", "learn_steps",
]
ILLUSTRATIONS = {
    "neon_bento": ["question_mark", "chart_bar_delta", "status_check_ring", "bookmark_badge"],
    "bold_quote": ["open_book_icon", "question_mark", "spark", "bookmark_badge"],
    "real_estate_fast": ["window_frame_mock", "chart_bar_delta", "location_pin", "bookmark_badge"],
    "explainer_doc": ["open_book_icon", "flow_connector_arrow", "chart_bar_delta", "bookmark_badge"],
    "dark_ui_infographic": ["avatar_silhouette_node", "rule_card_stack", "window_frame_mock", "status_check_ring"],
    "islamic_reminder": ["mosque_silhouette", "crescent_moon", "prayer_beads", "open_book_icon"],
    "news_alert": ["breaking_bar", "location_pin", "clock_icon", "broadcast_antenna"],
    "tech_breakdown": ["chip_cpu", "battery_meter", "spec_table_visual", "cable_connector"],
    "finance_pulse": ["currency_coin", "chart_candlestick", "up_arrow_trend", "wallet_icon"],
    "learn_steps": ["step_badge", "checklist_tick", "lightbulb_icon", "target_goal"],
}


def run(args: list[str], *, check: bool = True) -> subprocess.CompletedProcess[str]:
    result = subprocess.run(args, cwd=ROOT, text=True, capture_output=True)
    if check and result.returncode != 0:
        raise AssertionError(f"command failed: {' '.join(args)}\nstdout={result.stdout}\nstderr={result.stderr}")
    return result



def run_render(args: list[str], log_path: Path) -> None:
    with log_path.open("wb") as log:
        process = subprocess.Popen(args, cwd=ROOT, stdout=log, stderr=subprocess.STDOUT)
        try:
            code = process.wait(timeout=180)
        except subprocess.TimeoutExpired:
            process.kill()
            process.wait()
            raise AssertionError(f"render exceeded 180 seconds: {' '.join(args)}; log: {log_path}")
    if code != 0:
        tail = log_path.read_text(encoding="utf-8", errors="replace")[-2500:]
        raise AssertionError(f"render failed with exit {code}: {' '.join(args)}\n{tail}")


def plan_for(style_id: str) -> dict:
    icons = ILLUSTRATIONS[style_id]
    texts = ["سؤال يوضح الفكرة", "الخطوة الأولى ببساطة", "النتيجة بالأرقام", "احفظ هذا الملخص"]
    return {
        "schema_version": "3.1",
        "style_id": style_id,
        "scenes": [
            {"type": "hook", "text": texts[0], "emphasis": [], "anim": "pop", "caption": "عنوان واضح للمشهد الأول", "illustration_id": icons[0]},
            {"type": "card", "text": texts[1], "emphasis": ["الأولى"], "anim": "slideUp", "caption": "شرح مختصر يظهر أسفل الشاشة", "illustration_id": icons[1], "callout": "معلومة مساندة", "stat": {"value": "01", "label": "خطوة"}},
            {"type": "highlight", "text": texts[2], "emphasis": ["الأرقام"], "anim": "scalePulse", "caption": "خلاصة المعلومة", "illustration_id": icons[2], "stat": {"value": 92.5, "label": "بالمئة"}},
            {"type": "cta", "text": texts[3], "emphasis": [], "anim": "pulse", "caption": "احفظ الفيديو وشاركه", "illustration_id": icons[3]},
        ],
    }


def probe(path: Path) -> dict:
    result = run(["ffprobe", "-v", "error", "-show_streams", "-show_format", "-of", "json", str(path)])
    return json.loads(result.stdout)


def frame_hashes(path: Path) -> str:
    # Hash the entire decoded raw-video frame stream. This is equivalent to
    # comparing every decoded frame in sequence but avoids piping 600 text rows.
    result = run(["ffmpeg", "-hide_banner", "-v", "error", "-i", str(path), "-map", "0:v:0", "-f", "hash", "-hash", "sha256", "-"])
    match = re.search(r"SHA256=([0-9a-f]{64})", result.stdout.strip())
    if not match:
        raise AssertionError(f"FFmpeg did not produce a decoded-frame SHA-256 for {path.name}: {result.stdout!r}")
    return match.group(1)


def crop_pixels(path: Path, timestamp: float, crop: str) -> np.ndarray:
    command = ["ffmpeg", "-hide_banner", "-v", "error", "-ss", f"{timestamp:.4f}", "-i", str(path),
               "-vf", crop, "-frames:v", "1", "-f", "rawvideo", "-pix_fmt", "rgb24", "-"]
    result = subprocess.run(command, cwd=ROOT, capture_output=True, check=True)
    pixels = np.frombuffer(result.stdout, dtype=np.uint8)
    assert pixels.size > 0 and pixels.size % 3 == 0
    return pixels.reshape((-1, 3))


def check_caption_pixels(path: Path, duration: float, scene_count: int, style_id: str) -> list[int]:
    """Sample the actual caption glyph band and its dark caption panel in every scene."""
    style = json.loads((ROOT / "styles" / f"{style_id}.json").read_text(encoding="utf-8"))
    layout = style["layout"]
    box = layout["caption_box"]
    box_height = max(140, box["font_size_px"] * 4 + box["padding_px"] * 2)
    box_y = 1920 - box_height - layout["safe_margin_px"] // 2
    glyph_y = box_y + box["padding_px"] + 20
    frame_numbers = [int(round(duration * (index + 0.5) / scene_count * 30)) for index in range(scene_count)]
    select_expr = "+".join(f"eq(n,{frame})" for frame in frame_numbers)
    command = ["ffmpeg", "-hide_banner", "-v", "error", "-i", str(path), "-vf",
               f"select='{select_expr}',crop=iw:90:0:{glyph_y}", "-vsync", "0", "-f", "rawvideo", "-pix_fmt", "rgb24", "-"]
    result = subprocess.run(command, cwd=ROOT, capture_output=True, check=True)
    frame_bytes = 1080 * 90 * 3
    assert len(result.stdout) == frame_bytes * scene_count, (len(result.stdout), frame_bytes, scene_count)
    frames = np.frombuffer(result.stdout, dtype=np.uint8).reshape((scene_count, 90 * 1080, 3))
    counts: list[int] = []
    for index, rgb in enumerate(frames):
        bright = int(np.count_nonzero(np.all(rgb > 200, axis=1)))
        dark = int(np.count_nonzero(np.all(rgb < 110, axis=1)))
        assert bright > 30, f"caption glyphs not visibly detected in scene {index} ({bright} near-white pixels)"
        assert dark > 10000, f"caption panel is not visible in scene {index} ({dark} dark pixels)"
        counts.append(bright)
    return counts


def check_style_specific_visuals(path: Path, style_id: str) -> None:
    if style_id == "news_alert":
        rgb = crop_pixels(path, 2.5, "crop=iw:100:0:0")
        red = int(np.count_nonzero((rgb[:, 0] > 150) & (rgb[:, 1] < 100) & (rgb[:, 2] < 100)))
        assert red > 2000, f"news_alert top_bar red panel is missing ({red} red pixels)"
    if style_id == "learn_steps":
        rgb = crop_pixels(path, 2.5, "crop=100:100:0:0")
        assert float(rgb.mean()) > 220.0, f"learn_steps background is not light ({rgb.mean():.1f})"


def check_loudness(path: Path) -> tuple[float, float]:
    # Measure the decoded AAC stream directly; do not mistake loudnorm's input
    # analysis or a proposed normalization target for the encoded output level.
    result = run(["ffmpeg", "-hide_banner", "-i", str(path), "-filter_complex", "ebur128=peak=true", "-f", "null", "-"], check=False)
    integrated = re.search(r"Integrated loudness:\s+I:\s*([-+0-9.]+)\s*LUFS", result.stderr, re.S)
    true_peak = re.search(r"True peak:\s+Peak:\s*([-+0-9.]+)\s*dBFS", result.stderr, re.S)
    if not integrated or not true_peak:
        raise AssertionError(f"ebur128 did not return measurements for {path.name}:\n{result.stderr[-2500:]}")
    return float(integrated.group(1)), float(true_peak.group(1))


def main() -> int:
    cli = ROOT / "build-styles" / ("vz-shorts.exe" if os.name == "nt" else "vz-shorts")
    validator = ROOT / "build-styles" / ("vz-scene-validate.exe" if os.name == "nt" else "vz-scene-validate")
    output_dir = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else ROOT / "build-styles" / "style-artifacts"
    output_dir.mkdir(parents=True, exist_ok=True)
    style_filter = os.environ.get("VZ_STYLE_FILTER", "").strip()
    selected_styles = STYLE_IDS if not style_filter else [item.strip() for item in style_filter.split(",") if item.strip()]
    if not selected_styles or any(item not in STYLE_IDS for item in selected_styles):
        raise SystemExit(f"invalid VZ_STYLE_FILTER: {style_filter}")
    existing_report = output_dir / "styles-acceptance-results.json"
    summary_by_style = {}
    if existing_report.exists():
        summary_by_style = {entry["style"]: entry for entry in json.loads(existing_report.read_text(encoding="utf-8"))}
    summary = []
    with tempfile.TemporaryDirectory(prefix="vz-style-acceptance-") as td:
        temp = Path(td)
        for style_id in selected_styles:
            plan = plan_for(style_id)
            plan_path = temp / f"{style_id}.json"
            plan_path.write_text(json.dumps(plan, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
            run([str(validator), str(plan_path)])
            first = output_dir / f"{style_id}.mp4"
            phase = time.monotonic()
            run_render([str(cli), "--cli", "--style", style_id, "--styles", str(ROOT / "styles"),
                 "--plan-json", str(plan_path), "--sfx-preview", "--vcodec", "libopenh264", "--out", str(first)], temp / f"{style_id}-first-render.log")
            render_one_seconds = time.monotonic() - phase
            print(f"[INFO] {style_id}: first render {render_one_seconds:.1f}s", flush=True)
            phase = time.monotonic()
            data = probe(first)
            video = [s for s in data["streams"] if s["codec_type"] == "video"]
            audio = [s for s in data["streams"] if s["codec_type"] == "audio"]
            assert len(video) == 1 and len(audio) == 1, (style_id, len(video), len(audio))
            v = video[0]
            assert v["codec_name"] == "h264" and (v["width"], v["height"]) == (1080, 1920), (style_id, v)
            assert v["r_frame_rate"] == "30/1", (style_id, v)
            assert audio[0]["codec_name"] == "aac" and audio[0]["sample_rate"] == "48000" and audio[0]["channels"] == 2
            duration = float(data["format"]["duration"])
            assert 15 <= duration <= 25, (style_id, duration)
            comment = data.get("format", {}).get("tags", {}).get("comment", "")
            assert comment == "NO_MUSIC_SFX_PREVIEW", (style_id, comment)
            assert all(scene.get("caption") and len(scene["caption"]) <= 120 for scene in plan["scenes"])
            loud_i, true_peak = check_loudness(first)
            assert abs(loud_i + 14.0) <= 1.0, (style_id, loud_i)
            assert true_peak <= -1.0, (style_id, true_peak)
            caption_pixels = check_caption_pixels(first, duration, len(plan["scenes"]), style_id)
            check_style_specific_visuals(first, style_id)
            probe_seconds = time.monotonic() - phase
            print(f"[INFO] {style_id}: probe/loudness/caption {probe_seconds:.1f}s", flush=True)

            verify_seconds = time.monotonic() - phase
            summary_by_style[style_id] = {"style": style_id, "duration": duration, "lufs": loud_i, "true_peak_db": true_peak, "caption_bright_pixel_counts": caption_pixels, "frame_sha256": None, "audio_sha256": None, "determinism": "pending standalone repeat-render test", "artifact": first.name, "audio_mode": "SFX-only preview; TTS pending licensed local reference"}
            print(f"[PASS] {style_id}: render={render_one_seconds:.1f}s verify={probe_seconds:.1f}s; 1080x1920/30 H.264 + AAC, {duration:.2f}s, {loud_i:.1f} LUFS, {true_peak:.1f} dBTP, caption-visible. Determinism is checked in a separate run.", flush=True)
    complete_summary = [summary_by_style[key] for key in STYLE_IDS if key in summary_by_style]
    (output_dir / "styles-acceptance-results.json").write_text(json.dumps(complete_summary, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"{len(selected_styles)} style MP4 artifacts checked; {len(complete_summary)}/10 completed. Acceptance report: {output_dir}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
