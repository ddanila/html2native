"""Measure a pair of Windows launchers on the same desktop. See tests/resolution.c."""

from pathlib import Path
import os
import re
import statistics
import subprocess
import sys

root = Path("build/compare")
runner = [os.environ["WINE"]] if os.getenv("WINE") else []
probe = Path("build/resolution.exe").resolve()
widths = (960, 1280, 1366, 1600, 1920, 2560)


def measure(width):
    height = 768 if width == 1366 else width * 9 // 16
    for i in range(1, 4):
        for variant in ("base", "native"):
            folder = root / f"{variant}-{width}-{i}"
            folder.mkdir(parents=True, exist_ok=True)
            result = subprocess.run(
                [*runner, str(probe), str((root / (variant + ".exe")).resolve()),
                 str(width), str(height), "30"],
                cwd=folder, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=100
            )
            (folder / "log").write_bytes(result.stdout)
            print(folder, result.stdout.decode(errors="replace"), flush=True)
            result.check_returncode()


def summary(width, variant):
    logs = [(root / f"{variant}-{width}-{i}/log").read_text(errors="replace")
            for i in range(1, 4)]

    def samples(pattern):
        return [float(v) for log in logs for v in re.findall(pattern, log)]

    steps = samples(r"step [1-9]\d* ([\d.]+)")
    assert len(steps) == 90
    assert all("frames=" in log and "failed " not in log for log in logs)
    if variant == "native":
        expected = min(width, 1920)
        height = 768 if width == 1366 else expected * 9 // 16
        assert all(f"framebuffer {expected}x{height}" in log for log in logs)
    # The host and the probe buffer stderr independently on Windows.
    # Only associate the host's framebuffer and resize messages. Exclude
    # startup, which has no preceding change of framebuffer dimensions.
    resizes = []
    if variant == "native":
        for log in logs:
            recorded = re.findall(r"framebuffer \d+x\d+\s+resize (\d+) ms", log)
            assert len(recorded) >= 7, recorded
            resizes.extend(map(int, recorded[-7:]))
    median = statistics.median
    return [
        variant, width, median(steps), sorted(steps)[85], max(samples(r"step 0 ([\d.]+)")),
        max(samples(r"first frame (\d+)")), median(samples(r"idle ([\d.]+)")),
        median(samples(r"active ([\d.]+)")), median(samples(r"updates ([\d.]+)")),
        max(samples(r"peak (\d+)")) / 1024,
        median(resizes) if resizes else "-",
    ]


if __name__ == "__main__":
    selected = [int(arg) for arg in sys.argv[1:]]
    for width in selected:
        assert width in widths
        measure(width)
    print("build width median p95 cold_max startup_max idle active updates/s peak_MiB resize")
    for width in selected or widths:
        for variant in ("base", "native"):
            print(*[round(v, 2) if isinstance(v, float) else v for v in summary(width, variant)])
