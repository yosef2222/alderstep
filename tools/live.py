"""Launch one loopback server and two graphical players. Use --check under Xvfb."""
import argparse
import select
import subprocess

from check import ROOT

BUILD = ROOT / "build"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    BUILD.mkdir(exist_ok=True)
    for entry, name in (("netduel.live.main", "host"), ("play.online.main", "player")):
        subprocess.run(["blood", "build", entry, "-o", BUILD / name], cwd=ROOT, check=True)
    flags = ["--smoke"] if args.check else []
    host = subprocess.Popen([BUILD / "host", *flags], stdout=subprocess.PIPE, text=True)
    processes = [host]
    try:
        if not select.select([host.stdout], [], [], 10)[0]:
            raise RuntimeError("No server port")
        port = host.stdout.readline().strip()
        if not port.isdecimal():
            raise RuntimeError("Server failed to start")
        for _ in range(2):
            processes.append(subprocess.Popen([BUILD / "player", port, *flags],
                                              stdout=subprocess.PIPE, text=True))
        for process in processes:
            output, _ = process.communicate(timeout=20 if args.check else None)
            if process.returncode:
                raise RuntimeError(f"{process.args}: exit {process.returncode}")
            print(process.args[0].name, output.strip())
            if args.check and output.strip() != "145 75 75":
                raise RuntimeError("Live participants failed to converge on two hits")
    finally:
        for process in processes:
            if process.poll() is None:
                process.kill()
                process.wait()


if __name__ == "__main__":
    main()
