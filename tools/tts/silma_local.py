#!/usr/bin/env python3
"""Offline-only adapter for SILMA TTS v1.

No reference WAV is bundled. The caller must supply a local speaker recording
with explicit consent and a documented right to use it. Model weights must
already be installed/cached locally; offline flags prevent downloading them.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import sys
import tempfile
import socket
from pathlib import Path

# Force offline model loading before importing SILMA, Transformers or HF Hub.
for _key in ("HF_HUB_OFFLINE", "TRANSFORMERS_OFFLINE", "HF_DATASETS_OFFLINE"):
    os.environ[_key] = "1"
os.environ.setdefault("TOKENIZERS_PARALLELISM", "false")


def _deny_network(*_args, **_kwargs):
    raise RuntimeError("network access is disabled in VZ Shorts Maker local TTS")


# Make the no-network property explicit even if a model loader ignores HF flags.
socket.socket.connect = _deny_network
socket.socket.connect_ex = _deny_network
socket.create_connection = _deny_network


def _resample(samples, source_rate: int, target_rate: int = 48000):
    import numpy as np

    if hasattr(samples, "detach"):
        samples = samples.detach().cpu().numpy()
    data = np.asarray(samples, dtype=np.float32)
    if data.ndim == 2:
        data = data.mean(axis=1)
    if data.ndim != 1 or data.size == 0:
        raise ValueError("SILMA returned an empty or unsupported audio waveform")
    if source_rate <= 0:
        raise ValueError("SILMA returned an invalid sample rate")
    if source_rate == target_rate:
        return data
    output_length = max(1, int(round(data.size * target_rate / source_rate)))
    old_x = np.arange(data.size, dtype=np.float64)
    new_x = np.linspace(0.0, max(0, data.size - 1), output_length, dtype=np.float64)
    return np.interp(new_x, old_x, data).astype(np.float32)



def align_scene_audio(scene_audio, duration_seconds: float, gap_ms: int, sample_rate: int = 48000):
    """Place each scene's speech in its own fixed video segment.

    The resulting WAV has exactly duration_seconds of samples. Speech that
    cannot fit in its own segment is rejected instead of being allowed to drift
    over the following scene captions.
    """
    import numpy as np

    if not scene_audio:
        raise ValueError("no scene audio was supplied")
    if duration_seconds <= 0 or sample_rate <= 0:
        raise ValueError("duration and sample rate must be positive")
    if gap_ms < 0:
        raise ValueError("gap must not be negative")
    total_samples = int(round(duration_seconds * sample_rate))
    if total_samples < len(scene_audio):
        raise ValueError("video duration is too short for the number of scenes")
    base = total_samples // len(scene_audio)
    remainder = total_samples % len(scene_audio)
    gap_samples = int(round(gap_ms * sample_rate / 1000.0))
    aligned = []
    for index, speech in enumerate(scene_audio):
        target = base + (1 if index < remainder else 0)
        available = target - gap_samples
        samples = np.asarray(speech, dtype=np.float32).reshape(-1)
        if available < 0:
            raise ValueError("configured scene gap is longer than the scene duration")
        if samples.size > available:
            raise ValueError(
                f"scene {index + 1} speech is too long for its {target / sample_rate:.2f}s segment "
                f"({samples.size / sample_rate:.2f}s speech, {gap_ms}ms required gap); shorten the scene text"
            )
        segment = np.zeros(target, dtype=np.float32)
        if samples.size:
            segment[:samples.size] = samples
        aligned.append(segment)
    output = np.concatenate(aligned)
    if output.size != total_samples:
        raise AssertionError("aligned TTS waveform does not match the target video duration")
    return output

def synthesize(args: argparse.Namespace) -> None:
    import numpy as np
    import soundfile as sf

    plan_path = Path(args.scene_plan).expanduser().resolve(strict=True)
    reference = Path(args.reference_audio).expanduser().resolve(strict=True)
    output = Path(args.output).expanduser().resolve()
    if not reference.is_file():
        raise ValueError("reference audio must be a local file")
    if reference.suffix.lower() not in {".wav", ".flac", ".ogg"}:
        raise ValueError("reference audio must be WAV, FLAC or OGG")
    if not args.reference_text.strip():
        raise ValueError("reference transcription is required")
    if args.speed < 0.7 or args.speed > 1.3:
        raise ValueError("speed must be between 0.7 and 1.3")
    if args.gap_ms < 0 or args.gap_ms > 2500:
        raise ValueError("gap-ms must be between 0 and 2500")
    if args.duration_seconds < 1 or args.duration_seconds > 90:
        raise ValueError("duration-seconds must be between 1 and 90")

    plan = json.loads(plan_path.read_text(encoding="utf-8"))
    if plan.get("schema_version") != "3.1" or not isinstance(plan.get("scenes"), list):
        raise ValueError("input must be a valid ScenePlan schema v3.1")
    scenes = plan["scenes"]
    if not scenes:
        raise ValueError("ScenePlan has no scenes")

    try:
        from silma_tts.api import SilmaTTS
    except ImportError as exc:
        raise RuntimeError(
            "silma-tts is not installed in this Python environment. Install SILMA TTS v1 "
            "and its model weights locally before using --voice-reference."
        ) from exc

    # All model assets must be cached locally. Never call an online TTS service.
    engine = SilmaTTS()
    scene_audio = []
    with tempfile.TemporaryDirectory(prefix="vz-silma-scenes-") as temp_dir:
        temp = Path(temp_dir)
        for index, scene in enumerate(scenes):
            text = str(scene.get("text", "")).strip()
            if not text:
                scene_audio.append(np.zeros(0, dtype=np.float32))
                continue
            digest = hashlib.sha256((str(index) + "\0" + text).encode("utf-8")).digest()
            seed = int.from_bytes(digest[:4], "big")
            path = temp / f"scene-{index:03d}.wav"
            wav, sample_rate, _spec = engine.infer(
                ref_file=str(reference),
                ref_text=args.reference_text,
                gen_text=text,
                file_wave=str(path),
                seed=seed,
                speed=args.speed,
            )
            samples = _resample(wav, int(sample_rate))
            scene_audio.append(samples)
    if not any(samples.size for samples in scene_audio):
        raise RuntimeError("SILMA produced no speech audio for the selected ScenePlan")
    combined = align_scene_audio(scene_audio, args.duration_seconds, args.gap_ms, 48000).astype(np.float32, copy=False)
    peak = float(np.max(np.abs(combined)))
    if peak > 0.999:
        combined = combined * (0.999 / peak)
    output.parent.mkdir(parents=True, exist_ok=True)
    sf.write(str(output), combined, 48000, subtype="PCM_16", format="WAV")
    check, sr = sf.read(str(output), dtype="float32")
    if sr != 48000 or check.size == 0:
        raise RuntimeError("written SILMA WAV did not pass sample-rate/non-empty validation")
    print(f"SILMA offline TTS: {len(scenes)} scenes, {check.size / sr:.2f}s, 48000Hz WAV")


def main() -> int:
    parser = argparse.ArgumentParser(description="Offline SILMA TTS voice adapter")
    parser.add_argument("--scene-plan", required=True)
    parser.add_argument("--reference-audio", required=True)
    parser.add_argument("--reference-text", required=True)
    parser.add_argument("--output", required=True)
    parser.add_argument("--speed", type=float, default=1.0)
    parser.add_argument("--gap-ms", type=int, default=300)
    parser.add_argument("--duration-seconds", type=float, required=True, help="exact target MP4 duration; speech is aligned to equal scene segments")
    args = parser.parse_args()
    try:
        synthesize(args)
    except Exception as exc:
        print(f"SILMA adapter error: {exc}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
