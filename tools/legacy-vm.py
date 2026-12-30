"""Offline Pentium III smoke test. Never writes to an existing base image."""

import argparse
from pathlib import Path
import shutil
import subprocess as sp
import tempfile
import time
import json

cli = argparse.ArgumentParser(description=__doc__)
media = cli.add_mutually_exclusive_group(required=True)
media.add_argument("--live", type=Path, help="ReactOS 0.4.16 live ISO")
media.add_argument("--install", type=Path, help="licensed XP SP3 x86 setup ISO")
media.add_argument("--disk", type=Path, help="existing XP guest disk")
cli.add_argument("--new-disk", type=Path, help="new qcow2 for installation")
cli.add_argument("--app", type=Path)
cli.add_argument("--deck", type=Path)
cli.add_argument("--desktop", type=Path, default=Path("build/legacy/desktop.exe"))
cli.add_argument("--headless", action="store_true")
cli.add_argument("--seconds", type=int, default=600)
cli.add_argument("--boot-delay", type=int, default=65)
cli.add_argument("--drive", choices=list("defgh"), default="d")
args = cli.parse_args()
if args.install:
    if not args.new_disk or args.new_disk.exists() or args.headless:
        cli.error("setup needs a fresh --new-disk and interactive display")
elif not args.app or not args.deck:
    cli.error("supply --app and --deck")
Path("build").mkdir(exist_ok=True)
run = Path(tempfile.mkdtemp(prefix="vm-", dir="build")).resolve()
print(run, flush=True)
cmd = [
    "qemu-system-i386",
    "-machine",
    "pc",
    "-accel",
    "tcg",
    "-cpu",
    "pentium3",
    "-m",
    "512",
    "-vga",
    "std",
    "-nic",
    "none",
    "-monitor",
    "stdio",
    "-serial",
    "file:result.log",
]
if args.headless:
    cmd += ["-display", "none"]


def attach(path, kind, fmt, index):
    name = str(path.resolve(strict=True)).replace(",", ",,")
    cmd.extend(
        ["-drive", f"file={name},format={fmt},media={kind},if=ide,index={index}"]
    )


if args.install:
    attach(args.install, "cdrom", "raw", 2)
    disk = args.new_disk.absolute()
    disk.touch(exist_ok=False)
    sp.run(["qemu-img", "create", "-f", "qcow2", disk, "6G"], check=True)
    attach(disk, "disk", "qcow2", 0)
    cmd += ["-boot", "once=d"]
else:
    if args.disk:
        base = args.disk.resolve(strict=True)
        fmt = json.loads(sp.check_output(["qemu-img", "info", "--output=json", base]))[
            "format"
        ]
        overlay = run / "guest.qcow2"
        sp.run(
            ["qemu-img", "create", "-f", "qcow2", "-F", fmt, "-b", base, overlay],
            check=True,
        )
        attach(overlay, "disk", "qcow2", 0)
    else:
        attach(args.live, "cdrom", "raw", 2)
        cmd += ["-boot", "d"]
    cd = run / "cd"
    cd.mkdir()
    for path, name in [
        (args.app, "ural.exe"),
        (args.deck, "roundtrip.upt"),
        (args.desktop, "desktop.exe"),
    ]:
        shutil.copyfile(path, cd / name)
    # Stream checks back over the guest serial port without shared folders.
    (cd / "test.cmd").write_bytes(
        b"""@echo off
cd /d %TEMP%
set work=h2n-%RANDOM%
mkdir %work% || exit /b 1
cd %work%
mkdir build
copy "%~dp0ural.exe" build\\ural.exe
copy "%~dp0roundtrip.upt" build\\roundtrip.upt
"%~dp0desktop.exe" > COM1 2>&1
if errorlevel 1 (echo FAIL > COM1) else (echo PASS > COM1)
""".replace(b"\n", b"\r\n")
    )
    sp.run(["genisoimage", "-quiet", "-J", "-o", run / "tests.iso", cd], check=True)
    attach(run / "tests.iso", "cdrom", "raw", 3 if args.live else 2)


def monitor(line):
    vm.stdin.write((line + "\n").encode())
    vm.stdin.flush()


def keys(seq):
    for k in seq.split():
        monitor("sendkey " + k)
        time.sleep(0.25)


with sp.Popen(cmd, cwd=run, stdin=sp.PIPE, stdout=sp.DEVNULL) as vm:
    try:
        start = time.monotonic()
        clicked = False
        if args.headless:
            time.sleep(args.boot_delay)
            if args.live:
                keys("ret")
                time.sleep(4)
                keys("ret")
                time.sleep(20)
            keys("meta_l-r")
            time.sleep(1)
            keys(
                args.drive
                + " shift-semicolon backslash "
                + ("u r a l dot e x e" if args.live else "t e s t dot c m d")
                + " ret"
            )
        while vm.poll() is None:
            elapsed = int(time.monotonic() - start)
            monitor(f"screendump frame-{elapsed:05}.ppm")
            if args.headless and args.live and elapsed >= args.boot_delay + 55 and not clicked:
                # ReactOS 0.4.16 LiveCD, default 800x600, centered PS/2 cursor.
                monitor("mouse_move -330 -31")
                time.sleep(1)
                monitor("mouse_button 1")
                time.sleep(1)
                monitor("mouse_button 0")
                clicked = True
            if args.headless:
                result = (run / "result.log").read_bytes()
                if not args.live and b"PASS" in result:
                    break
                if b"FAIL" in result or elapsed >= args.seconds:
                    raise SystemExit(
                        "Check screenshots and serial log. No automated pass."
                    )
            time.sleep(15)
        else:
            if args.headless:
                raise SystemExit("Guest exited without a test result")
            if vm.returncode:
                raise SystemExit(vm.returncode)
    finally:
        if vm.poll() is None:
            monitor("quit")
            vm.wait(timeout=15)
