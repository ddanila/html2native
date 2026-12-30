"""Use the same static engine and frame pump with UI automation appended to a copy."""

import re
import subprocess as sp
from pathlib import Path

html = Path("build/app.html").read_text()
assert html.count("</script>") == 1
binary = Path("build/ural").read_bytes()
assert html.encode() in binary
for option, tag in [("-l", "INTERP"), ("-d", "NEEDED")]:
    assert tag not in sp.check_output(["readelf", option, "build/ural"], text=True)
for test in ["exercise", "controls"]:
    copy = Path("build", test + ".html")
    copy.write_text(
        html.replace("</script>", Path("tests", test + ".js").read_text() + "</script>")
    )
    exe = copy.with_suffix(".bin")
    exe.unlink(missing_ok=True)
    sp.run(["./html2native", "build", str(copy), "-o", str(exe)], check=True)
    with open("build/" + test + ".log", "w") as log:
        sp.run(
            [str(exe), "--headless"],
            stdout=sp.DEVNULL,
            stderr=log,
            check=True,
            timeout=140,
        )
    result = Path("build/" + test + ".log").read_text()
    print(result, flush=True)
    if test == "exercise":
        assert "division 320000000000 Halt" in result and "1400 tacts" in result
        assert "done 16" in result and "catalog 16" in result
        assert (
            len(
                set(
                    re.findall(
                        r"ms: (\S+) (?:Native recording verified · )?Matched native C",
                        result,
                    )
                )
            )
            == 16
        )
        assert result.count("Native recording verified") == 3
    else:
        assert (
            "1957 heater=false" in result
            and "book heater=false" in result
            and "1959 heater=true" in result
        )
        assert "tape " in result and "unsaved" in result and "done controls" in result
