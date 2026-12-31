"""Check the two reference traces. Add --native to run the Blood toolchain."""
import argparse
import csv
import difflib
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
APPS = ("duel", "checkpoints")


def executable(name):
    return ROOT / "build" / (name + (".exe" if sys.platform == "win32" else ""))


def expected_rows(app):
    """Independent specification based on absolute tick numbers."""
    total = 0
    for tick in range(1, 9):
        left, right = 12 * (tick - 1), 12 * tick
        if app == "duel":
            phase = ("windup", "release", "recovery")[(tick >= 3) + (tick >= 6)]
            events = int(phase == "release" and left < 44 <= right)
        else:
            phase = "racing"
            events = sum(left < marker <= right for marker in (12, 39, 44, 77))
        total += events
        yield [str(x) for x in (tick, left, right, phase, events, total)]


def check_reference(app):
    folder = ROOT / "examples" / app
    text = (folder / "expected.csv").read_text(encoding="utf-8")
    rows = list(csv.reader(text.splitlines()))
    header = ["tick", "start", "finish", "phase", "events", "total"]
    if rows != [header, *expected_rows(app)]:
        raise ValueError(f"{app} fixture disagrees with the eight-tick specification")
    print(f"{app}: reference trace verified", flush=True)
    return text


def run_native(fixtures, headless=False):
    if not shutil.which("blood"):
        raise ValueError("Blood is missing from PATH. See the toolchain instructions in README.md.")
    subprocess.run(["blood", "check"], check=True, cwd=ROOT)
    targets = ["engine", "examples/duel", "examples/checkpoints"] if headless else []
    subprocess.run(["blood", "test", *targets, "--engine", "native"], check=True, cwd=ROOT)
    with tempfile.TemporaryDirectory() as tmp:
        for app, expected in fixtures.items():
            name = app + (".exe" if sys.platform == "win32" else "")
            path = Path(tmp) / name
            subprocess.run(["blood", "build", f"{app}.main", "-o", str(path)],
                           check=True, cwd=ROOT)
            actual = subprocess.run([str(path)], check=True, stdout=subprocess.PIPE,
                                    encoding="utf-8", cwd=tmp, timeout=15).stdout
            if expected != actual:
                diff = difflib.unified_diff(expected.splitlines(True), actual.splitlines(True),
                                            fromfile=f"{app}/expected.csv", tofile=f"{app}/native.csv")
                raise ValueError("".join(diff))
            print(f"{app}: native output matches the reference", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    group = parser.add_mutually_exclusive_group()
    group.add_argument("--native", action="store_true", help="compile and test the workspace and compare live output")
    group.add_argument("--headless-native", action="store_true",
                       help="native tests and executable comparisons for the core and two portable examples")
    args = parser.parse_args()
    fixtures = {app: check_reference(app) for app in APPS}
    if args.native or args.headless_native:
        run_native(fixtures, headless=args.headless_native)
    else:
        print("Reference data only. No Blood code executed. Use --native for a full check.")


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, subprocess.SubprocessError) as error:
        sys.exit(str(error))
