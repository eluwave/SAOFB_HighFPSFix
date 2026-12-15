"""Create the local Nexus archive from a native build."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

root = Path(__file__).resolve().parent
archive = root / "build/HighFPSFix-2.0-beta.6.zip"
path = root / "build/HighFPSFix/dlls/main.dll"
dll = path.read_bytes()
if any(source.stat().st_mtime_ns > path.stat().st_mtime_ns for source in (root / "native").glob("*") if source.is_file()):
    raise ValueError("Rebuild main.dll after changing the native sources")
for symbol in (b"?RegisterEngineTickPreCallback@", b"?RegisterStaticConstructObjectPostCallback@"):
    if symbol not in dll:
        raise ValueError("Missing native UE4SS callback")
if any(name in dll for name in (b"?execute_string@Lua@", b"?register_function@Lua@", b"LoopInGameThreadAfterFrames")):
    raise ValueError("Unexpected Lua dependency")

files = {"HighFPSFix/enabled.txt": b"", "HighFPSFix/dlls/main.dll": dll}
with ZipFile(archive, "w", ZIP_DEFLATED) as out:
    for name, data in files.items():
        out.writestr(name, data)
with ZipFile(archive) as check:
    assert check.testzip() is None and check.namelist() == list(files)
    for name, data in files.items():
        assert check.read(name) == data
print(archive)
