"""Repeat the whole catalog in one view to catch WASM lifetime regressions."""

from pathlib import Path
import subprocess as sp
import tempfile

html = Path("build/app.html").read_text()
js = Path("tests/exercise.js").read_text()
js = js.replace(
    "phase = 'choose';", "live = [...live, ...live, ...live]; phase = 'choose';", 1
)
with tempfile.TemporaryDirectory(dir="build") as d:
    page = Path(d) / "repeat.html"
    app = Path(d) / "repeat"
    page.write_text(html.replace("</script>", js + "</script>"))
    sp.run(["./html2native", "build", str(page), "-o", str(app)], check=True)
    result = sp.run(
        [str(app), "--headless"], stderr=sp.PIPE, text=True, timeout=140, check=True
    )
    print(result.stderr)
    assert "done 48" in result.stderr
    assert result.stderr.count("Matched native C") >= 48
    assert result.stderr.count("Native recording verified") >= 9
