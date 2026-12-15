"""Build the Nexus archive from the public source tree and a local native build."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

root = Path(__file__).resolve().parent
archive = root / "build/HighFPSFix-2.0-beta.1.zip"
files = {
    "HighFPSFix/enabled.txt": root / "HighFPSFix/enabled.txt",
    "HighFPSFix/Scripts/main.lua": root / "HighFPSFix/Scripts/main.lua",
    "EnemyTiming/enabled.txt": root / "EnemyTiming/enabled.txt",
    "EnemyTiming/Scripts/main.lua": root / "EnemyTiming/Scripts/main.lua",
    "DecisionReader/enabled.txt": root / "DecisionReader/enabled.txt",
    "DecisionReader/dlls/main.dll": root / "build/DecisionReader/dlls/main.dll",
    "HighFPSFix/INSTALL.md": root / "INSTALL.md",
    "HighFPSFix/CHANGELOG.md": root / "CHANGELOG.md",
}
for path in files.values():
    if not path.is_file():
        raise FileNotFoundError(path)
with ZipFile(archive, "w", ZIP_DEFLATED) as out:
    for name, path in files.items():
        out.write(path, name)
with ZipFile(archive) as check:
    assert check.testzip() is None and set(check.namelist()) == set(files)
    for name, path in files.items():
        assert check.read(name) == path.read_bytes()
print(archive)
