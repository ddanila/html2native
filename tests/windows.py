"""Exercise the same self-contained PE on a native runner or through Wine."""

import os
from pathlib import Path
import subprocess as sp
import sys
import re
import tempfile

root = Path("build")
runner = [os.environ["WINE"]] if os.getenv("WINE") else []
cli = [sys.executable, "html2native"]
target = ["--target", os.getenv("H2N_TARGET", "windows-x86_64")]


def package(source, exe, *args):
    sp.run([*cli, "build", str(source), *target, "-o", str(exe), *args], check=True)
    sp.run([*cli, "verify", str(exe), "--html", str(source)], check=True)


def run(exe, *args, timeout=260):
    result = sp.run([*runner, str(exe), *args], capture_output=True, timeout=timeout)
    print(result.stderr.decode("utf8", "replace"), flush=True)
    result.check_returncode()
    return result


html = root / "app.html"
app = root / "ural.exe"
if not app.exists():
    package(html, app, "--title", "Ural-1", "--icon", "ural-1")
sp.run([*cli, "verify", str(app), "--html", str(html)], check=True)
assert "Tilefinch Community License" in run(app, "--licenses").stdout.decode(
    "utf8", "replace"
)
with tempfile.TemporaryDirectory(dir=root) as folder:
    tmp = Path(folder)
    counter = tmp / "counter.exe"
    package("examples/hello.html", counter)
    assert b"done counter" in run(counter, "--headless", timeout=30).stderr
    with counter.open("ab") as out:
        out.write(b"X")
    assert sp.run([*cli, "verify", str(counter)]).returncode
    source = html.read_bytes()
    assert source.count(b"</script>") == 1
    for test in ["exercise", "controls"]:
        script = Path("tests", test + ".js").read_bytes()
        if test == "exercise":
            script = script.replace(
                b"phase = 'choose';",
                b"live=[...live,...live,...live];phase='choose';",
                1,
            )
        page = tmp / (test + ".html")
        page.write_bytes(source.replace(b"</script>", script + b"</script>"))
        exe = page.with_suffix(".exe")
        package(page, exe)
        log = run(exe, "--headless").stderr.decode("utf8", "replace")
        if test == "exercise":
            assert "division 320000000000 Halt" in log and "1400 tacts" in log
            assert "done 48" in log and "catalog 16" in log
            matched = re.findall(
                r"ms: (\S+) (?:Native recording verified · )?Matched native C", log
            )
            assert len(set(matched)) == 16 and all(
                matched.count(job) == 3 for job in set(matched)
            )
            assert log.count("Native recording verified") == 9
        else:
            assert all(
                t in log
                for t in [
                    "1957 heater=false",
                    "book heater=false",
                    "1959 heater=true",
                    "unsaved",
                    "done controls",
                ]
            )
tape = root / "тест.umt"
if tape.exists():
    raise RuntimeError(f"Test output exists: {tape}")
desktop = root / "desktop.exe"
gui = run(desktop, timeout=160)
if target[-1] == "windows-x86_64":
    steps = [int(x) for x in re.findall(rb"Step tact visible in (\d+) ms", gui.stderr)]
    assert len(steps) == 5 and sorted(steps)[2] < 500, steps
assert gui.stderr.count(b"transfer complete") == 3
assert tape.read_bytes() == b"zone 0011\n133000000000\n160000000000\n"

package("tests/file.html", root / "limit.exe", "--title", "Limit")
large = root / "large.txt"
with large.open("xb") as f:
    f.write(b"x" * 4000001)
try:
    run(desktop, "cancel")
    run(desktop, "reject")
    with large.open("r+b") as f:
        f.truncate(4000000)
    assert b"read 4000000 4000000" in run(desktop, "accept").stderr
finally:
    large.unlink()
