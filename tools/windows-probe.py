"""Compile real headless engine translation units with the MinGW-w64 POSIX compiler."""

import json
import shlex
import subprocess
from pathlib import Path

commands = json.loads(Path("build/native/compile_commands.json").read_text())
for source in [
    "embed/view.c",
    "src/budget.c",
    "src/host_storage.c",
    "src/js_wasm_bridge.c",
    "src/browser_engine.c",
]:
    unit = next(
        u
        for u in commands
        if u["file"].endswith("/" + source) and "tilefinch_embed.dir" in u["command"]
    )
    flags = [
        a
        for a in shlex.split(unit["command"].replace("-isystem ", "-I"))
        if a.startswith(("-I", "-D")) and "/build/sys" not in a
    ]
    subprocess.run(
        [
            "x86_64-w64-mingw32-gcc-posix",
            *flags,
            "-fmax-errors=2",
            "-c",
            unit["file"],
            "-o",
            str(Path("build") / (Path(source).stem + ".obj")),
        ],
        check=False,
    )
