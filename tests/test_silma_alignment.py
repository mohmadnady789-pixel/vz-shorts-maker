from __future__ import annotations
import importlib.util
from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("vz_silma_local", ROOT / "tools" / "tts" / "silma_local.py")
assert spec and spec.loader
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)


def main() -> int:
    align = module.align_scene_audio
    output = align([np.ones(24000), np.ones(12000) * 0.5], duration_seconds=4.0, gap_ms=500)
    assert output.size == 4 * 48000
    assert np.all(output[:24000] == 1.0)
    assert np.all(output[24000:96000] == 0.0)
    assert np.all(output[96000:108000] == 0.5)
    assert np.all(output[108000:] == 0.0)
    try:
        align([np.ones(90000)], duration_seconds=2.0, gap_ms=300)
    except ValueError as exc:
        assert "too long" in str(exc)
    else:
        raise AssertionError("overlong scene speech must be rejected")
    try:
        align([np.ones(1), np.ones(1), np.ones(1)], duration_seconds=2.0, gap_ms=700)
    except ValueError as exc:
        assert "gap is longer" in str(exc) or "too long" in str(exc)
    else:
        raise AssertionError("impossible gap budget must be rejected")
    print("SILMA alignment: exact video duration, scene-boundary silence and overrun rejection PASS")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
