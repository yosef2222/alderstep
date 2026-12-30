"""Launch one loopback server and two graphical players. Use --check under Xvfb."""
import argparse
import select
import socket
import subprocess
import time

from check import ROOT

BUILD = ROOT / "build"


def announced_port(host):
    if not select.select([host.stdout], [], [], 10)[0]:
        raise RuntimeError("No server port")
    port = host.stdout.readline().strip()
    if not port.isdecimal():
        raise RuntimeError("Server failed to start")
    return port


def check_disconnect():
    """Drop a loopback peer without a leave message. Keep the survivor active."""
    host = subprocess.Popen([BUILD / "host"], stdout=subprocess.PIPE, text=True)
    try:
        address = ("127.0.0.1", int(announced_port(host)))
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as survivor:
            survivor.settimeout(2)
            survivor.connect(address)
            survivor.send(bytes([65]))
            with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as lost:
                lost.settimeout(2)
                lost.connect(address)
                lost.send(bytes([65]))
                if len(lost.recv(64)) != 25:
                    raise RuntimeError("Expected initial snapshot")
            start = time.monotonic()
            last_tick = 0
            while time.monotonic() - start < 10:
                data = survivor.recv(64)
                if data == bytes([66]):
                    break
                if len(data) != 25:
                    raise RuntimeError("Malformed snapshot")
                last_tick = int.from_bytes(data[:8], "big")
                survivor.send((last_tick + 1).to_bytes(8, "big") + bytes([0]))
            else:
                raise RuntimeError("Missing server timeout")
            if time.monotonic() - start < 4.5 or last_tick < 100:
                raise RuntimeError("Premature disconnect or stalled simulation")
        if host.wait(timeout=2):
            raise RuntimeError("Host failed on disconnect")
        print(f"Disconnected idle peer and notified active peer at tick {last_tick}")
    finally:
        if host.poll() is None:
            host.kill()
            host.wait()
        host.stdout.close()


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
        port = announced_port(host)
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
    if args.check:
        check_disconnect()


if __name__ == "__main__":
    main()
