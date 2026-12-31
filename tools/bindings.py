"""Check portable scene/OBJ bundles with the compiled Linux tools under Xvfb."""
from pathlib import Path
import shutil
import subprocess
import tempfile

from check import ROOT


def main():
    with tempfile.TemporaryDirectory() as work:
        folder = Path(work)
        obj = folder / "beacon.obj"
        shutil.copyfile(ROOT / "geometry/beacon.obj", obj)
        (folder / "invalid.obj").write_text("f 1 1 1\n", encoding="ascii")
        (folder / "link.obj").symlink_to(obj)

        def cli(*args, reject=False):
            run = subprocess.run([ROOT / "build/scenecli", *args], cwd=work,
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
            subprocess.run([ROOT / "build/studio", path, "--asset", obj.name, "--smoke", output],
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
            subprocess.run([ROOT / "build/workshop", output, "--smoke"], check=True, timeout=30)
            if output.read_bytes() != pair:
                raise RuntimeError("Preview changed the scene on disk")

        for bad in ("link.obj", "../beacon.obj", "missing.obj", "invalid.obj", str(obj)):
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


if __name__ == "__main__":
    main()
