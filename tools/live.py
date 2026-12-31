"""Launch one loopback server and two graphical players. Use --check under Xvfb."""
import argparse
import select
import socket
import subprocess
import time

from check import ROOT
from delay import DelayedLink

BUILD = ROOT / "build"


def closing_receipt(data):
    """Return a receipt for a terminal snapshot, preserving tick and seat."""
    if len(data) == 26 and data[25] == 67 and data[8] in (0, 1):
        return data[:9] + bytes([68])
    return None


def announced_port(process):
    if not select.select([process.stdout], [], [], 10)[0]:
        raise RuntimeError(f"No port from {process.args}")
    port = process.stdout.readline().strip()
    if not port.isdecimal() or not 1 <= int(port) <= 65535:
        raise RuntimeError(f"Failed to bind {process.args}")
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
                first = lost.recv(64)
                if len(first) != 25 or first[8] not in (0, 1):
                    raise RuntimeError("Expected initial snapshot")
                survivor_role = 1 - first[8]
            start = time.monotonic()
            last_tick = 0
            last_state = None
            while time.monotonic() - start < 10:
                data = survivor.recv(64)
                ack = closing_receipt(data)
                if ack:
                    if data[:25] != last_state:
                        raise RuntimeError(f"Closing state {data[:25]!r} differs from {last_state!r}")
                    survivor.send(ack)
                    break
                if len(data) != 25 or data[8] != survivor_role:
                    raise RuntimeError("Malformed snapshot")
                last_state = data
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


def run_match(check, interrupt=False, delayed=False):
    """Rebind the crashed player's existing endpoint once during the grace period."""
    flags = ["--smoke"] if check else []
    host = subprocess.Popen([BUILD / "host", *flags], stdout=subprocess.PIPE, text=True)
    processes = [host]
    link = None

    def launch(index, mode, local="0"):
        destination = str(endpoints[index].getsockname()[1]) if link else port
        player = subprocess.Popen([BUILD / "player", destination, mode, local],
                                  stdout=subprocess.PIPE, text=True)
        processes.append(player)
        bound = announced_port(player)
        if local != "0" and bound != local:
            raise RuntimeError("Reconnected to the wrong endpoint")
        if link:
            link.players[endpoints[index]] = ("127.0.0.1", int(bound))
        return player, bound

    try:
        port = announced_port(host)
        if delayed:
            link = DelayedLink(port)
            endpoints = [link.add_seat(), link.add_seat()]
        mode = "--smoke" if check else "--live"
        drop = 1 if delayed else 0
        seats = [launch(i, "--drop" if interrupt and i == drop else mode) for i in range(2)]
        restarted = {}
        deadline = time.monotonic() + 20
        while host.poll() is None:
            if check and time.monotonic() >= deadline:
                raise RuntimeError("Timed out waiting for the host")
            for index, (player, local) in enumerate(seats):
                if player.poll() in (None, 0):
                    continue
                expected_drop = interrupt and index == drop and player.returncode == 5
                if index in restarted or (check and not expected_drop):
                    raise RuntimeError(f"{player.args}: exit {player.returncode}")
                restarted[index] = player.stdout.read().strip()
                seats[index] = launch(index, "--resume-smoke" if check else mode, local)
                print(f"Restarted player {index + 1} on the original loopback port")
            if link:
                link.pump(0.02)
            else:
                time.sleep(0.02)
        if host.returncode:
            raise RuntimeError(f"Host exited with {host.returncode}")
        if link:
            link.finish()
        result = host.stdout.read().strip()
        print("host", result)
        if check:
            if bool(restarted) != interrupt:
                raise RuntimeError("Unexpected restart count")
            expected = "145 75 75"
            if interrupt:
                expected = "145 75 50" if restarted[drop].startswith("joined 0 ") else "145 50 75"
            if result != expected:
                raise RuntimeError(f"Expected {expected}, received {result}")
        roles = set()
        for index, (player, _) in enumerate(seats):
            if player.wait(timeout=7):
                raise RuntimeError(f"{player.args}: exit {player.returncode}")
            output = player.stdout.read().splitlines()
            print("player", *output)
            if check:
                if len(output) != 2 or output[1] != result:
                    raise RuntimeError("Live client diverged from the host")
                tag, role, tick = output[0].split()
                if tag != "joined" or role not in {"0", "1"} or role in roles:
                    raise RuntimeError("Invalid live player role")
                roles.add(role)
                if index in restarted:
                    old = restarted[index].split()
                    if old[:2] != [tag, role] or not int(old[2]) < 85 <= int(tick) < 145:
                        raise RuntimeError("Restart lost the original seat or match clock")
    finally:
        if link:
            link.close()
        for process in processes:
            if process.poll() is None:
                process.kill()
                process.wait()
            process.stdout.close()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    BUILD.mkdir(exist_ok=True)
    for entry, name in (("netduel.live.main", "host"), ("play.online.main", "player")):
        subprocess.run(["blood", "build", entry, "-o", BUILD / name], cwd=ROOT, check=True)
    run_match(args.check)
    if args.check:
        run_match(True, interrupt=True)
        run_match(True, interrupt=True, delayed=True)
        check_disconnect()


if __name__ == "__main__":
    main()
