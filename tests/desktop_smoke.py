import pathlib,subprocess,sys
exe=pathlib.Path(sys.argv[1]);root=pathlib.Path(sys.argv[2])
assert exe.exists(),f"missing {exe}"
p=subprocess.run([str(exe),"--self-test"],capture_output=True,text=True,timeout=20)
assert p.returncode==0,(p.stdout,p.stderr)
assert len(list((root/"styles").glob("*.json")))==10
src="\n".join(x.read_text(encoding="utf-8") for x in (root/"desktop/src").glob("*") if x.is_file())
assert "libx264" not in src.lower()
assert "QNetworkAccessManager" not in src
assert "System.Speech" in src
core = (root/"core/src/renderer.cpp").read_text(encoding="utf-8")
assert "cancel_requested" in core, "renderer must support worker cancellation"
print("Desktop smoke: PASS")
