"""Check portable scene/OBJ bundles and scene traces with the compiled tools."""
import json
from pathlib import Path
import shutil
import subprocess
import tempfile

from check import ROOT, executable


def main():
    with tempfile.TemporaryDirectory() as work:
        folder = Path(work)
        obj = folder / "beacon.obj"
        shutil.copyfile(ROOT / "geometry/beacon.obj", obj)
        (folder / "invalid.obj").write_text("f 1 1 1\n", encoding="ascii")
        bad_names = ["../beacon.obj", "missing.obj", "invalid.obj", str(obj)]
        try:
            (folder / "link.obj").symlink_to(obj)
            bad_names.append("link.obj")
        except OSError as error:
            if getattr(error, "winerror", None) != 1314:
                raise
            print("Symlink rejection skipped because the Windows account cannot create links")

        def cli(*args, reject=False):
            run = subprocess.run([executable("scenecli"), *args], cwd=work,
                                 capture_output=True, timeout=10)
            if reject:
                if run.returncode <= 0 or run.stdout:
                    raise RuntimeError(f"Expected clean rejection of {args}: {run}")
            else:
                run.check_returncode()
            return run.stdout

        for game, start in (("arena/hall", "-71"), ("checkpoints/river", "-319")):
            path = folder / "input.scene"
            shutil.copyfile(ROOT / f"examples/{game}.scene", path)
            original = cli(path)
            output = folder / "saved.scene"
            subprocess.run([executable("studio"), path, "--asset", obj.name, "--smoke", output],
                           cwd=ROOT, timeout=30, check=True)
            linked = cli("input.scene", "mesh", "0", obj.name, "undo", "redo", "pose", "0", "110", "345", "set", "1",
                         start, "0", "0", "step", "parent", "1", "-1")
            if not linked.startswith(b"alderstep 3 1\n") or linked != output.read_bytes():
                raise RuntimeError("The inspector and CLI saved different bindings")
            if cli(output) != linked or cli(path) != original:
                raise RuntimeError("Round trip or source preservation failed")
            pair = cli(path, "mesh", "0", obj.name, "mesh", "1", obj.name)
            output.write_bytes(pair)
            if not pair.startswith(b"alderstep 2 0\n") or pair.count(b" beacon.obj\n") != 2:
                raise RuntimeError("Default mesh pose changed the version 2 format")
            if cli(output, "mesh", "1", "-", "mesh", "0", "-") != original:
                raise RuntimeError("Shared reference or version 1 restoration failed")
            cli(output, "pose", "1", "-1", "55", reject=True)
            pair = cli(output, "pose", "1", "125", "45")
            output.write_bytes(pair)
            if game == "checkpoints/river":
                pair = cli(output, "mesh", "2", obj.name)
                output.write_bytes(pair)
            subprocess.run([executable("workshop"), output, "--smoke"], check=True, timeout=30)
            if output.read_bytes() != pair:
                raise RuntimeError("Preview changed the scene on disk")

        for bad in bad_names:
            cli(path, "step", "mesh", "1", bad, reject=True)
        bundle = folder / "moved"
        bundle.mkdir()
        relocated = bundle / "saved.scene"
        shutil.copyfile(output, relocated)
        cli(relocated, reject=True)
        shutil.copyfile(obj, bundle / obj.name)
        if cli(relocated) != pair:
            raise RuntimeError("Relocating the scene with its asset changed its contents")
        print("Both game scenes passed binding, undo, reload, relocation and rejection checks")

        name = 'A\\B"C'
        edits = ["add", "0", name, "set", "6", "-120", "8", "3", "undo", "redo"]
        first = cli("--json", relocated, *edits)
        if first != cli("--trace", relocated, "0", *edits):
            raise RuntimeError("Zero-step trace did not match the edited snapshot")
        trace = cli("--trace", relocated, "240", *edits)
        frames = [json.loads(row) for row in trace.splitlines()]
        if len(frames) != 241 or not trace.startswith(first):
            raise RuntimeError("Missing trace endpoints")
        for tick, frame in enumerate(frames):
            actor, extra = frame["nodes"][1], frame["nodes"][6]
            if frame["schema"] != 1 or frame["tick"] != tick or extra["name"] != name:
                raise RuntimeError("Invalid trace header or string escaping")
            if extra["x"] != min(350, -120 + 3 * tick) or extra["z"] != 8:
                raise RuntimeError(f"Incorrect preview motion at {tick}")
            if (actor["mesh"], actor["percent"], actor["yaw"]) != ("beacon.obj", 125, 45):
                raise RuntimeError("Lost mesh parameters during trace")
        cli("--json", relocated, "step", "delete", "0", reject=True)
        cli("--trace", relocated, "241", reject=True)
        cli("--trace", relocated, "-1", reject=True)
        end = folder / "end.scene"
        end.write_text(f"alderstep 1 {2**64 - 2}\nRoot -1 0 0 0\n", encoding="ascii")
        cli("--trace", end, "1", reject=True)
        if relocated.read_bytes() != pair:
            raise RuntimeError("Headless export modified its input")
        print("Validated 241 JSON frames, escaped names, tick bounds and atomic rejection")


if __name__ == "__main__":
    main()
