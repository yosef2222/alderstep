"""Build an offline viewer. With --check, test WebAssembly and scene comparison in Chromium."""
import argparse
import base64
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

from check import APPS, ROOT, check_reference


def build(app, folder):
    expected = check_reference(app).encode()
    native = folder / app
    wasm = folder / (app + ".wasm")
    command = ["blood", "build", app + ".main"]
    subprocess.run([*command, "-o", native], cwd=ROOT, check=True)
    actual = subprocess.check_output([native], timeout=15)
    if actual != expected:
        raise ValueError(f"{app} native output differs from fixture")
    subprocess.run([*command, "--target", "wasm32-wasip1", "--release", "-o", wasm],
                   cwd=ROOT, check=True)
    print(f"{app}: {wasm.stat().st_size} bytes")
    return dict(name=app, native=actual.decode(), wasm=base64.b64encode(wasm.read_bytes()).decode())


def outpost(folder):
    cli = folder / "scenecli"
    scene = ROOT / "geometry/outpost.scene"
    subprocess.run(["blood", "build", "scenecli.main", "-o", cli], cwd=ROOT, check=True)

    def trace(steps, *edits):
        return subprocess.check_output([cli, "--trace", scene, str(steps), *edits],
                                       text=True, timeout=15)

    baseline = trace(12)
    # Keep the first six states. Change only Scout's velocity at tick six.
    prefix = "".join(baseline.splitlines(keepends=True)[:6])
    changed = trace(6, *(["step"] * 6), "set", "3", "-108", "90", "4")
    return [baseline, prefix + changed]


def verify(html, demo, folder):
    chrome = os.environ.get("CHROMIUM") or shutil.which("chromium") or shutil.which("google-chrome")
    if not chrome:
        raise SystemExit("Set CHROMIUM to a Chromium executable.")
    checks = (ROOT / "tools/scene-viewer-test.js").read_text(encoding="utf-8")
    page = folder / "test.html"
    page.write_text(html.replace("</html>", f"<script>\n{checks}\nverifyScenes(...{demo});\n</script></html>"),
                    encoding="utf-8")
    run = subprocess.run([chrome, "--headless", "--disable-gpu", "--disable-background-networking",
                          f"--user-data-dir={folder / 'profile'}", "--virtual-time-budget=5000",
                          "--dump-dom", page.as_uri()],
                         capture_output=True, timeout=45, encoding="utf-8")
    if run.returncode or any(f'data-match="{app}"' not in run.stdout for app in APPS):
        raise SystemExit(run.stderr[-1500:] + run.stdout.partition('id="wasm"')[2][:1000])
    print("Chromium: both WebAssembly traces match native and both fixtures")
    if 'data-scene-check="pass"' not in run.stdout:
        raise SystemExit("Scene check failed: " + run.stdout.partition('id="verdict"')[2][:1000])
    print("Chromium: scene comparison, file import, navigation, validation and reset passed")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        programs = [build(app, Path(tmp)) for app in APPS]
        html = (ROOT / "docs/trace-viewer.html").read_text(encoding="utf-8")
        host = (ROOT / "docs/wasi.js").read_text(encoding="utf-8")
        payload = json.dumps(programs).replace("<", "\\u003c")
        demo = json.dumps(outpost(Path(tmp))).replace("<", "\\u003c")
        html = html.replace("<!-- browser-results -->",
                            '<article id="wasm"><h2>WebAssembly runs</h2></article>')
        html = html.replace("<!-- browser-host -->",
                            f"<script>\n{host}\ncomparePrograms({payload});\nsceneViewer.sample(...{demo});\n</script>")
        page = ROOT / "build/web/index.html"
        page.parent.mkdir(parents=True, exist_ok=True)
        page.write_text(html, encoding="utf-8")
        print(page)
        if args.check:
            verify(html, demo, Path(tmp))


if __name__ == "__main__":
    main()
