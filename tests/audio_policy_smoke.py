#!/usr/bin/env python3
"""Render and inspect an MP4 to enforce the single-track no-music policy."""
from __future__ import annotations

import json
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]


def run(args: list[str], **kwargs) -> subprocess.CompletedProcess[str]:
    return subprocess.run(args, check=True, text=True, capture_output=True, **kwargs)


def main() -> int:
    if len(sys.argv) != 3:
        raise SystemExit("usage: audio_policy_smoke.py PATH_TO_VZ_SHORTS PATH_TO_OUTPUT_MP4")
    cli = pathlib.Path(sys.argv[1]).resolve()
    output = pathlib.Path(sys.argv[2]).resolve()
    output.parent.mkdir(parents=True, exist_ok=True)

    # Reject obsolete music/ducking knobs anywhere in executable Core contracts.
    forbidden = re.compile(r"music_preset|duck_db|sidechaincompress|renderMusic", re.IGNORECASE)
    scan_files = [ROOT / "core/schema/style-pack.schema.json", ROOT / "core/include/vz/style_pack.hpp",
                  ROOT / "core/include/vz/audio_synth.hpp", ROOT / "core/src/style_pack.cpp",
                  ROOT / "core/src/renderer.cpp"]
    for path in sorted((ROOT / "styles").glob("*.json")):
        scan_files.append(path)
    for path in scan_files:
        content = path.read_text(encoding="utf-8")
        if forbidden.search(content):
            raise AssertionError(f"obsolete music/ducking API found in {path.relative_to(ROOT)}")

    # The style data contract is exact: no extra music controls or old SFX IDs.
    for style_path in sorted((ROOT / "styles").glob("*.json")):
        style = json.loads(style_path.read_text(encoding="utf-8"))
        audio = style["audio"]
        assert set(audio) == {"mode", "sfx_pack", "gap_between_scenes_ms"}, style_path
        assert audio["mode"] in {"voice_only", "voice_with_sfx"}
        assert audio["sfx_pack"] in {"minimal", "subtle"}
        assert isinstance(audio["gap_between_scenes_ms"], int) and 0 <= audio["gap_between_scenes_ms"] <= 2000

    run([str(cli), "--title", "اختبار الصوت النظيف", "--desc",
         "معلومة أولى. انتقال واضح. وخاتمة قصيرة.", "--style", "neon_bento",
         "--vcodec", "libx264", "--out", str(output)], cwd=ROOT)

    probe = json.loads(run(["ffprobe", "-v", "error", "-show_streams", "-show_format", "-of", "json", str(output)]).stdout)
    video_streams = [stream for stream in probe.get("streams", []) if stream.get("codec_type") == "video"]
    assert len(video_streams) == 1, f"expected one video stream, got {len(video_streams)}"
    video = video_streams[0]
    assert video.get("codec_name") == "h264", video
    assert video.get("width") == 1080 and video.get("height") == 1920, video
    assert video.get("r_frame_rate") == "30/1", video
    duration = float(probe.get("format", {}).get("duration", 0.0))
    assert 10.0 <= duration <= 30.0, f"unexpected video duration: {duration}"

    audio_streams = [stream for stream in probe.get("streams", []) if stream.get("codec_type") == "audio"]
    assert len(audio_streams) == 1, f"expected one M0 procedural-SFX audio stream, got {len(audio_streams)}"
    audio = audio_streams[0]
    assert audio.get("codec_name") == "aac", audio
    assert audio.get("sample_rate") == "48000", audio
    assert audio.get("channels") == 2, audio
    tags = probe.get("format", {}).get("tags", {})
    assert tags.get("title") == "VZ Shorts SFX (M0)", tags
    assert tags.get("comment") == "NO_MUSIC_SFX_ONLY_M0", tags

    # Ensure the generated SFX track is not silent (the M0 renderer has no TTS yet).
    volume_log = run(["ffmpeg", "-hide_banner", "-i", str(output), "-af", "volumedetect", "-f", "null", "-"]).stderr
    match = re.search(r"max_volume:\s*(-?\d+(?:\.\d+)?) dB", volume_log)
    assert match, "FFmpeg could not measure the generated SFX track"
    assert float(match.group(1)) > -30.0, f"procedural SFX level is too low: {match.group(0)}"

    print("M1 render/audio policy verified: 1080x1920 H.264 at 30 fps, 10–30 seconds, one AAC 48kHz stereo SFX track, no music; Arabic TTS remains pending.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
