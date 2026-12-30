"""Bundle only the public Windows launcher, tests and redistributable notices."""

from pathlib import Path
import argparse
import hashlib
import zipfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--legacy", action="store_true")
legacy = parser.parse_args().legacy
target = "windows-x86-legacy" if legacy else "windows-x86_64"
out = Path("build/legacy" if legacy else "build")
archive = out / f"html2native-{target}.zip"
members = [
    Path(p)
    for p in (
        "html2native",
        "LICENSE",
        "NOTICE",
        "README.md",
        "TILEFINCH-LICENSE",
        "xp-imports.txt",
    )
]
members += [
    p
    for d in ("tests", "examples", "icons")
    for p in sorted(Path(d).iterdir())
    if p.is_file()
]
with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for source in members:
        z.write(source)
    z.write(out / "win/runtime.exe", "runtime-x86.exe" if legacy else "runtime.exe")
    z.write(out / "win/NOTICES.txt", "NOTICES.txt")
    z.write("src/viewport.h")
    z.write(out / "desktop.exe", "tests/desktop.exe")
    if not legacy:
        z.write(out / "resolution.exe", "tests/resolution.exe")
Path(str(archive) + ".sha256").write_text(
    hashlib.sha256(archive.read_bytes()).hexdigest() + "  " + archive.name + "\n",
    encoding="ascii",
)
