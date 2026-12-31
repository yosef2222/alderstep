"""Build and smoke-test the Blood games and editor on a Windows or Linux display."""
import argparse
import json
from pathlib import Path
import subprocess
import tempfile

import bindings
from check import ROOT, executable


def build(entry, name):
    subprocess.run(["blood", "build", entry, "-o", executable(name)], cwd=ROOT, check=True)


def run(name, *args, reject=False):
    result = subprocess.run([executable(name), *args], cwd=ROOT, timeout=30, stdout=subprocess.PIPE)
    if reject:
        if result.returncode != 3 or result.stdout:
            raise RuntimeError(f"Expected clean edit rejection: {result}")
    else:
        result.check_returncode()
    return result.stdout


def check_editor():
    for app in ("scenecli", "studio", "workshop"):
        build(app + ".main", app)
    source = "geometry/beacon.obj"
    data = json.loads(run("scenecli", "--mesh", source))
    v, t = data["vertices"], data["triangles"]
    if (len(v) != 22 or len(t) != 36 or v[4] != [-0.65, 2, -0.65] or v[-1] != [0, 4.65, 0]
            or t[0] != [0, 1, 2] or t[-1] != [20, 21, 17]
            or not all(len(face) == 3 and all(0 <= i < len(v) for i in face) for face in t)):
        raise RuntimeError("Unexpected beacon geometry")
    run("studio", "--mesh", source, "--smoke")
    print("Beacon OBJ exported and rendered at two angles")
    bindings.main()
    scenes = [
        ("examples/arena/hall.scene", "-71", "0", "0"),
        ("examples/checkpoints/river.scene", "-319", "0", "0"),
        ("editor/preview.scene", "-114", "34", "2"),
    ]
    with tempfile.TemporaryDirectory() as tmp:
        for scene, x, z, vx in scenes:
            saved = Path(tmp) / Path(scene).name
            run("studio", scene, "--smoke", saved)
            count = len((ROOT / scene).read_bytes().splitlines()) - 1
            expected = run("scenecli", scene, "set", "1", x, z, vx, "undo", "redo", "step",
                           "parent", "1", "-1", "add", "1", "Node1", "delete", str(count))
            if saved.read_bytes() != expected or run("scenecli", saved) != expected:
                raise RuntimeError(f"Inspector, batch or round trip differs for {scene}")
            if scene.startswith("examples/"):
                run("desktop-smoke", saved)
                run("workshop", saved, "--smoke")
                if saved.read_bytes() != expected:
                    raise RuntimeError(f"Preview changed {scene}")
                print(f"{scene}: previewed unsaved edits and restored editor history")
            for edits in ("set 1 500 0 0", "step add 0 Test delete 0", "parent 1 1"):
                run("scenecli", scene, *edits.split(), reject=True)
            print(f"{scene}: matching inspector and headless edits and reload")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--only", choices=["play", "editor"])
    args = parser.parse_args()
    (ROOT / "build").mkdir(exist_ok=True)
    build("play.smoke.main", "desktop-smoke")
    if args.only != "editor":
        build("play.main", "alderstep")
        run("desktop-smoke")
        print("Desktop passed depth, resize, both scenes, close and reopen")
    if args.only != "play":
        check_editor()


if __name__ == "__main__":
    main()
