"""Linux-only stress test for a local host sharing one busy logical CPU."""
from contextlib import ExitStack
import multiprocessing
import os
import signal
import socket
import subprocess
import time

from live import BUILD, announced_port, closing_receipt
from check import ROOT


def load_cpu(cpu, ready, stop):
    """Keep the contender on one CPU and bound its lifetime independently."""
    os.sched_setaffinity(0, {cpu})
    end = time.monotonic() + 25
    ready.set()
    while time.monotonic() < end and not stop.is_set():
        sum(range(20000))


def finish(process):
    if process.poll() is None:
        process.kill()
    process.wait()
    process.stdout.close()


class ActivePeer:
    """Keep the left seat active while the rendered right seat is interrupted."""

    def __init__(self, sock, port):
        self.sock = sock
        self.address = ("127.0.0.1", int(port))
        sock.settimeout(3)
        sock.sendto(bytes([65]), self.address)
        self.tick = -1
        self.health = 100

    def receive(self):
        data, source = self.sock.recvfrom(64)
        if source != self.address:
            raise RuntimeError("Unexpected peer")
        ack = closing_receipt(data)
        if ack:
            if int.from_bytes(data[:8], "big") != self.tick or data[8] != 0:
                raise RuntimeError("Unexpected closing state")
            self.sock.sendto(ack, self.address)
            return False
        if len(data) != 25 or data[8] != 0:
            raise RuntimeError("Lost left seat or malformed snapshot")
        tick = int.from_bytes(data[:8], "big")
        if tick <= self.tick:
            raise RuntimeError("Authoritative clock regressed")
        self.tick = tick
        self.health = data[11]
        self.sock.sendto((tick + 1).to_bytes(8, "big") + bytes([0]), self.address)
        return True

    def advance(self, ticks):
        target = self.tick + ticks
        end = time.monotonic() + ticks / 30 + 1
        while self.tick < target:
            if not self.receive() or time.monotonic() >= end:
                raise RuntimeError(f"Host stalled or disconnected at tick {self.tick}")


def exercise(cpu):
    with ExitStack() as stack:
        def launch(binary, *args):
            process = subprocess.Popen([BUILD / binary, *args], stdout=subprocess.PIPE, text=True)
            stack.callback(finish, process)
            return process

        host = launch("host")
        os.sched_setaffinity(host.pid, {cpu})
        port = announced_port(host)
        sock = stack.enter_context(socket.socket(socket.AF_INET, socket.SOCK_DGRAM))
        active = ActivePeer(sock, port)
        player = launch("player", port, "--smoke")
        local = announced_port(player)
        active.advance(86)
        if active.health != 75:
            raise RuntimeError("First rendered player failed to land a hit")
        for mode, ticks in [("--resume-smoke", 60), ("--live", 35)]:
            # Only interrupt the child window created by this test.
            if player.poll() is not None:
                raise RuntimeError("Player exited before simulated process loss")
            player.kill()
            player.wait()
            previous = player.stdout.read().strip()
            if not previous.startswith("joined 1 "):
                raise RuntimeError(f"Unexpected seat before restart: {previous}")
            active.advance(4)
            player = launch("player", port, mode, local)
            if announced_port(player) != local:
                raise RuntimeError("Source port changed")
            active.advance(ticks)
            if active.health != 50:
                raise RuntimeError("Restart lost the match state or failed to deliver the next hit")
            print(f"Restored right seat, tick {active.tick}, left health {active.health}", flush=True)

        # A pause beyond the rollback window must recover without a new match.
        player.send_signal(signal.SIGSTOP)
        active.advance(60)
        player.send_signal(signal.SIGCONT)
        active.advance(310)
        if player.poll() is not None or active.health != 50:
            raise RuntimeError("Short stall failed to recover")
        print(f"Resumed after a 60-tick stall, still active at tick {active.tick}", flush=True)

        # A longer pause must expire the seat and notify the remaining peer.
        player.send_signal(signal.SIGSTOP)
        start = time.monotonic()
        start_tick = active.tick
        while active.receive():
            if time.monotonic() - start > 8:
                raise RuntimeError("Stalled seat never expired")
        delay = time.monotonic() - start
        if delay < 4.5 or active.tick - start_tick < 150 or host.wait(timeout=3):
            raise RuntimeError("Early timeout, stalled simulation or failed host")
        result = host.stdout.read().strip()
        if result != f"{active.tick} 50 100":
            raise RuntimeError(f"Unexpected host result: {result}")
        print(f"Host notified survivor after {delay:.2f}s at tick {active.tick} on shared CPU {cpu}")


def main():
    BUILD.mkdir(exist_ok=True)
    for entry, name in (("netduel.live.main", "host"), ("play.online.main", "player")):
        subprocess.run(["blood", "build", entry, "-o", BUILD / name], cwd=ROOT, check=True)
    cpu = min(os.sched_getaffinity(0))
    ready = multiprocessing.Event()
    stop = multiprocessing.Event()
    worker = multiprocessing.Process(target=load_cpu, args=(cpu, ready, stop))
    worker.start()
    try:
        if not ready.wait(3):
            raise RuntimeError("CPU contention worker failed to start")
        exercise(cpu)
        if not worker.is_alive():
            raise RuntimeError("Contention ended before the test completed")
    finally:
        stop.set()
        worker.join(timeout=2)
        if worker.is_alive():
            worker.kill()
            worker.join()


if __name__ == "__main__":
    main()
