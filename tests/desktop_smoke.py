import pathlib,subprocess,sys

exe=pathlib.Path(sys.argv[1]);root=pathlib.Path(sys.argv[2])
assert exe.exists(),f"missing {exe}"
p=subprocess.run([str(exe),"--self-test"],capture_output=True,text=True,timeout=20)
assert p.returncode==0,(p.stdout,p.stderr)
assert len(list((root/"styles").glob("*.json")))==10
desktop_sources = {x.name:x.read_text(encoding="utf-8") for x in (root/"desktop/src").glob("*") if x.is_file()}
src="\n".join(desktop_sources.values())
assert "libx264" not in src.lower()
assert "QNetworkAccessManager" not in src
assert "System.Speech" in src
assert 'voiceButton->setEnabled(useWav)' in desktop_sources["editor_form.cpp"], "WAV picker must only be enabled in WAV mode"
assert "ملف WAV غير مستخدم في هذا الوضع" in desktop_sources["editor_form.cpp"], "SAPI mode must explain that the selected WAV is ignored"
assert "VZ_NO_ARABIC_VOICE" in desktop_sources["render_worker.cpp"], "Windows Arabic voice absence must have a dedicated diagnostic"
assert "Text-to-speech" in desktop_sources["render_worker.cpp"], "Arabic Windows speech installation guidance is missing"
core = (root/"core/src/renderer.cpp").read_text(encoding="utf-8")
assert "cancel_requested" in core, "renderer must support worker cancellation"
print("Desktop smoke: PASS")
