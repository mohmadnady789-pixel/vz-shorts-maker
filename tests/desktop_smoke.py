import pathlib,struct,subprocess,sys

exe=pathlib.Path(sys.argv[1]);root=pathlib.Path(sys.argv[2])
assert exe.exists(),f"missing {exe}"
pe = exe.read_bytes()
if pe[:2] == b"MZ":
    pe_offset = struct.unpack_from("<I", pe, 0x3C)[0]
    assert pe[pe_offset:pe_offset + 4] == b"PE\0\0", "invalid Windows executable signature"
    optional_header = pe_offset + 24
    subsystem = struct.unpack_from("<H", pe, optional_header + 68)[0]
    assert subsystem == 2, f"desktop executable must use WINDOWS_GUI subsystem (2), got {subsystem}"
p=subprocess.run([str(exe),"--self-test"],capture_output=True,text=True,timeout=20)
assert p.returncode==0,(p.stdout,p.stderr)
assert len(list((root/"styles").glob("*.json")))==10
desktop_cmake = (root/"desktop/CMakeLists.txt").read_text(encoding="utf-8")
assert "WIN32_EXECUTABLE ON" in desktop_cmake, "Windows desktop app must use GUI subsystem (no console window)"
desktop_sources = {x.name:x.read_text(encoding="utf-8") for x in (root/"desktop/src").glob("*") if x.is_file()}
src="\n".join(desktop_sources.values())
assert "libx264" not in src.lower()
assert "QNetworkAccessManager" not in "\n".join(value for name, value in desktop_sources.items() if name not in {"settings.cpp", "settings.hpp"}), "outbound network access is limited to the manual updater/model-download settings page"
assert "QNetworkAccessManager" in desktop_sources["settings.cpp"], "manual updater needs the Qt network manager"
assert "System.Speech" not in src, "Windows SAPI must not be the default Arabic voice"
assert 'voiceButton->setEnabled(useWav)' in desktop_sources["editor_form.cpp"], "WAV picker must only be enabled in WAV mode"
assert "Nabra-7M Distill" in desktop_sources["editor_form.cpp"] and "نموذج الصوت غير مثبت" in desktop_sources["editor_form.cpp"], "Editor must explain the local Nabra model/download requirement"
assert 'voiceMode_->addItem("الصوت العربي العصبي — فصحى (Nabra)", "nabra")' in desktop_sources["editor_form.cpp"], "Nabra must be the default Arabic voice option"
assert "model_fp16.onnx" in desktop_sources["editor_form.cpp"], "Editor must require the downloaded Nabra model"
assert "nabra_node.mjs" in desktop_sources["render_worker.cpp"], "Desktop worker must invoke the local Nabra runtime"
assert "CREATE_NO_WINDOW" in desktop_sources["render_worker.cpp"], "Nabra process must not open a console window"
assert "downloadNabraModel" in desktop_sources["settings.cpp"], "Settings must expose an on-demand Nabra model manager"
assert "QCryptographicHash::Sha256" in desktop_sources["settings.cpp"], "Nabra downloads must use SHA256 verification"
assert "6e3e5475e92ca98371b7d7f4ef977811ed5a82bd" in desktop_sources["settings.cpp"], "Nabra model must use a pinned immutable revision"
settings_source = desktop_sources["settings.cpp"]
assert "releases/latest" in settings_source, "manual updater must use the latest stable GitHub release"
assert "QCryptographicHash::Sha256" in settings_source, "update archive must be SHA256-verified before install"
assert "VZ-Shorts-Maker-Update.zip" in settings_source, "updater must require the dedicated small patch asset"
assert "QProcess::startDetached" in settings_source, "updater must apply files after the app exits"
tts_script = root / "tools/tts/nabra_node.mjs"
assert tts_script.is_file(), "local Nabra Node adapter is missing"
tts_source = tts_script.read_text(encoding="utf-8")
assert "device: 'wasm'" in tts_source and "worker: false" in tts_source, "Nabra must use local CPU/WASM inference"
assert "Network access is disabled during local Nabra synthesis" in tts_source, "Nabra inference must block remote network requests"
assert "MODEL_SHA256" in tts_source and "VOICE_SHA256" in tts_source, "Nabra assets must be integrity-checked"
assert "pathToFileURL" in tts_source and "await import(nabraEntry)" in tts_source, "Nabra must load its ESM entry because the upstream CJS build uses import.meta"
assert "const wasmPaths = {" in tts_source, "Nabra must configure explicit local ONNX WASM file paths"
assert "mjs: pathToFileURL(join(wasmDir, 'ort-wasm-simd-threaded.mjs')).href" in tts_source, "ONNX ESM module must use a local file URL"
assert "wasm: join(wasmDir, 'ort-wasm-simd-threaded.wasm')" in tts_source, "ONNX WASM binary must use a native local filesystem path"
assert "wasmPaths: localBase" not in tts_source and "localBase + '/wasm/'" not in tts_source, "Node ESM loader must not receive HTTP WASM URLs"
assert "packageRequire('nabra-tts')" not in tts_source, "Nabra CommonJS loading regresses the import.meta failure"
assert "Nabra offline Arabic TTS: PASS" in tts_source, "Nabra adapter must validate real WAV output"
core = (root/"core/src/renderer.cpp").read_text(encoding="utf-8")
assert "cancel_requested" in core, "renderer must support worker cancellation"
print("Desktop smoke: PASS")
