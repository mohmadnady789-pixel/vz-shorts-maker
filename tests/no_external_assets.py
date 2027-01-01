from __future__ import annotations
import importlib.util, json, re, socket
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
FORBIDDEN={".png",".jpg",".jpeg",".webp",".gif",".bmp",".wav",".mp3",".ogg",".flac",".m4a",".aac"}

def main() -> int:
    offenders=[]
    excluded_dirs = {".git", "build", "build-styles", "build-qt-styles", "acceptance_artifacts", "__pycache__"}
    for p in ROOT.rglob("*"):
        if not p.is_file() or any(part in excluded_dirs for part in p.relative_to(ROOT).parts):
            continue
        if p.suffix.lower() in FORBIDDEN or (p.suffix.lower() == ".pyc"):
            offenders.append(str(p.relative_to(ROOT)))
    assert not offenders, f"external image/audio assets found: {offenders}"
    style_files=sorted((ROOT/"styles").glob("*.json"))
    assert len(style_files)==10
    for p in style_files:
        data=json.loads(p.read_text(encoding="utf-8"))
        policy=data["assets_policy"]
        assert policy["allow_external_assets"] is False and policy["allow_procedural_only"] is True
        assert policy["allow_still_images"] is False and policy["allow_broll"] is False
        assert policy["allow_characters_with_features"] is False and policy["allow_music"] is False
    # Rendering code can only use local files and child-process FFmpeg; TTS is explicitly offline.
    renderer=(ROOT/"core/src/renderer.cpp").read_text(encoding="utf-8").lower()
    tts=(ROOT/"tools/tts/silma_local.py").read_text(encoding="utf-8").lower()
    assert not re.search(r"https?://|requests\.|urllib\.request|curl\\b|qnetworkaccessmanager",renderer)
    assert "hf_hub_offline" in tts and "transFORMERS_OFFLINE".lower() in tts
    assert "socket.socket.connect = _deny_network" in tts
    spec=importlib.util.spec_from_file_location("vz_silma_local",ROOT/"tools/tts/silma_local.py")
    assert spec and spec.loader
    module=importlib.util.module_from_spec(spec); spec.loader.exec_module(module)
    assert __import__("os").environ["HF_HUB_OFFLINE"]=="1"
    try:
        socket.socket().connect(("127.0.0.1",9))
    except RuntimeError as exc:
        assert "network access is disabled" in str(exc)
    else:
        raise AssertionError("TTS adapter did not block network connection attempts")
    print("Asset/network policy PASS: no bundled image/audio files; all 10 styles procedural; TTS network calls blocked.")
    return 0
if __name__=="__main__":
    raise SystemExit(main())
