"""Bundle only the public Windows launcher, tests and redistributable notices."""

from pathlib import Path
import hashlib
import zipfile

archive = Path("build/html2native-windows-x86_64.zip")
members = [
    Path(p)
    for p in (
        "html2native",
        "LICENSE",
        "NOTICE",
        "README.md",
        "TILEFINCH-LICENSE",
        "build/win/runtime.exe",
        "build/win/NOTICES.txt",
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
        z.write(source, source.name if source.parent == Path("build/win") else source)
    z.write("build/desktop.exe", "tests/desktop.exe")
Path(str(archive) + ".sha256").write_text(
    hashlib.sha256(archive.read_bytes()).hexdigest() + "  " + archive.name + "\n",
    encoding="ascii",
)
