"""Conservative post-link screen for instructions beyond Pentium III."""

from pathlib import Path
import subprocess as sp
import sys
import re

# GCC emits rep bsf (decoded as tzcnt) for nonzero bit scans. On PIII it runs as bsf.
# Review any newly introduced vector instruction, including the static CRT.
allowed = {
    "movss",
    "xorps",
    "cvttss2si",
    "movlps",
    "movups",
    "movaps",
    "addss",
    "mulss",
    "divss",
    "subss",
    "cvtsi2ss",
    "ucomiss",
    "comiss",
    "shufps",
}
for path in sys.argv[1:] or ["build/legacy/win/runtime.exe"]:
    report = sp.check_output(["objdump", "-d", "--no-show-raw-insn", path], text=True)
    if "file format pei-i386" not in report:
        sys.exit("expected 32-bit PE")
    for line in report.splitlines():
        m = re.match(r"\s*[0-9a-f]+:\s+(\S+)", line)
        if not m:
            continue
        op = m[1]
        if (re.search(r"%[xyz]mm", line) and op not in allowed) or op.startswith(
            (
                "v",
                "fisttp",
                "popcnt",
                "lzcnt",
                "crc32",
                "movnti",
                "clflush",
                "lfence",
                "mfence",
                "rdrand",
                "rdseed",
                "movbe",
                "pdep",
                "pext",
                "bextr",
                "andn",
                "pshufb",
            )
        ):
            sys.exit(f"Review instruction in {path}: {line}")
    print(f"{Path(path).name} passed Pentium III instruction screen")
