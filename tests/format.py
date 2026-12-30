"""Exercise both launcher formats and fail closed on invalid PE imports."""

import hashlib
from pathlib import Path
import runpy
import struct
import sys
import subprocess as sp
import tempfile

api = runpy.run_path("html2native")
with tempfile.TemporaryDirectory(dir="build") as d:
    folder = Path(d)
    for target, template in [
        ("linux-x86_64", "build/native/runtime"),
        ("windows-x86-legacy", "build/legacy/win/runtime.exe"),
        ("windows-x86_64", "build/win/runtime.exe"),
    ]:
        if not Path(template).exists():
            continue
        output = folder / target
        sp.run(
            [
                sys.executable,
                "html2native",
                "build",
                "examples/hello.html",
                "--target",
                target,
                "-o",
                str(output),
            ],
            check=True,
        )
        data = output.read_bytes()
        assert api["inspect"](data)["target"] == target

        def rejects(b):
            try:
                api["inspect"](b)
            except (ValueError, struct.error):
                return
            raise AssertionError("invalid input accepted")

        rejects(data[:-1])
        rejects(data[:-1] + bytes([data[-1] ^ 1]))
        if target.startswith("windows"):
            pe = data[:-32]
            nt = struct.unpack_from("<I", pe, 60)[0]
            table = nt + 24 + struct.unpack_from("<H", pe, nt + 20)[0]
            legacy = target == "windows-x86-legacy"
            if legacy:
                old, new = b"GetTickCount", b"MissingXPApi"
                pos = pe.rindex(old + b"\0")
                broken = pe[:pos] + new + pe[pos + len(old) :]
                rejects(broken + hashlib.sha256(broken).digest())
                for off in (40, 48):
                    broken = pe[: nt + 24 + off] + b"\x06" + pe[nt + 25 + off :]
                    rejects(broken + hashlib.sha256(broken).digest())
            for offset, replace in [
                (nt + 4, b"\x64\x86" if legacy else b"\x4c\x01"),
                (table + 20, b"\xff" * 4),
                (nt + 24 + (104 if legacy else 120), b"\xff" * 4),
            ]:
                broken = pe[:offset] + replace + pe[offset + len(replace) :]
                rejects(broken + hashlib.sha256(broken).digest())
            name = pe.lower().rindex(b"kernel32.dll")
            broken = pe[:name] + b"external.dll" + pe[name + 12 :]
            rejects(broken + hashlib.sha256(broken).digest())
