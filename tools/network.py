"""Replay a recorded duel through three loopback processes with simulated impairments."""
import asyncio
import subprocess

from check import ROOT

PROGRAM = ROOT / "build/netduel"


async def exchange(mode):
    children = []

    async def launch(*args):
        process = await asyncio.create_subprocess_exec(PROGRAM, *args, stdout=asyncio.subprocess.PIPE)
        children.append(process)
        return process

    async def output(process):
        result, _ = await process.communicate()
        if process.returncode:
            raise RuntimeError(f"{mode}: process {process.pid} exited {process.returncode}")
        return result.decode().splitlines()

    try:
        server = await launch("serve", mode)
        port = (await server.stdout.readline()).decode().strip()
        if not port.isdecimal():
            raise RuntimeError(f"{mode}: server did not announce a port")
        a = await launch("client", port)
        b = await launch("client", port)
        authority, first, second = await asyncio.gather(*(output(p) for p in (server, a, b)))
        if not authority or first[:1] != authority or second[:1] != authority:
            raise RuntimeError(f"{mode}: clients diverged: {authority}, {first}, {second}")
        if len(first) != 2 or len(second) != 2 or min(int(first[1]), int(second[1])) == 0:
            raise RuntimeError(f"{mode}: prediction corrections not exercised")
        print(f"{mode:>6}  {authority[0]}  corrections {first[1]}, {second[1]}")
        return authority[0]
    finally:
        for child in children:
            if child.returncode is None:
                child.kill()
            await child.wait()


async def main():
    states = {}
    for mode in ("0", "60", "120", "jitter", "loss"):
        states[mode] = await asyncio.wait_for(exchange(mode), timeout=20)
    if any(states[mode] != states["0"] for mode in ("60", "120", "jitter")):
        raise RuntimeError("Delay or reordering changed the recorded duel")
    if states["loss"] == states["0"]:
        raise RuntimeError("Dropping the timed parry should change the outcome")


if __name__ == "__main__":
    PROGRAM.parent.mkdir(exist_ok=True)
    subprocess.run(["blood", "build", "netduel.main", "-o", PROGRAM], cwd=ROOT, check=True)
    asyncio.run(main())
