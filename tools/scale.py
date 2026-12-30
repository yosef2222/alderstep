"""Linux scale probe. Run under xvfb-run for reproducible software-rendered frames."""
import csv
import select
import subprocess

from check import ROOT

BUILD = ROOT / "build"


def collect(process):
    output, _ = process.communicate(timeout=60)
    if process.returncode:
        raise subprocess.CalledProcessError(process.returncode, process.args)
    return output.strip()


def measure(mode, count):
    args = [BUILD / "field", str(count), "--bench"] if mode == "frame" else [
        BUILD / "scale", mode, str(count)]
    server = subprocess.Popen(args, stdout=subprocess.PIPE, text=True)
    clients = []
    try:
        if mode == "serve":
            if not select.select([server.stdout], [], [], 10)[0]:
                raise TimeoutError("No loopback listener")
            port = server.stdout.readline().strip()
            if not port.isdecimal():
                raise RuntimeError("Server returned no port")
            for _ in range(count):
                clients.append(subprocess.Popen([BUILD / "scale", "client", port],
                                                stdout=subprocess.PIPE, text=True))
        values = list(map(int, collect(server).split(",")))
        peaks = [int(collect(p)) for p in clients]
        p50, p95, p99, rss, payload, elapsed, blue, red = values
        if min([rss, *peaks]) <= 0 or elapsed <= 0:
            raise RuntimeError("Missing Linux peak RSS or elapsed time")
        if not (0 < p50 <= p95 <= p99) or (payload > 0) != bool(clients):
            raise RuntimeError(f"Invalid measurements {values}")
        return [mode, count, p50, p95, p99, rss, sum(peaks), payload, elapsed,
                round(payload * 1_000_000_000 / elapsed), blue, red]
    finally:
        for p in [server, *clients]:
            if p.returncode is None:
                p.kill()
                p.wait()
        server.stdout.close()


def main():
    BUILD.mkdir(exist_ok=True)
    for package in ("scale", "field"):
        subprocess.run(["blood", "build", package + ".main", "--release", "-o", BUILD / package],
                       cwd=ROOT, check=True)
    rows = []
    for n in (2, 8, 16, 32, 64):
        scores = set()
        for mode in ("bots", "serve", "frame"):
            result = measure(mode, n)
            scores.add(tuple(result[-2:]))
            rows.append(result)
            print(*result, flush=True)
        if len(scores) != 1:
            raise RuntimeError(f"{n} actors: final objective scores differ by mode")
    with (BUILD / "scale.csv").open("w", newline="", encoding="utf-8") as file:
        out = csv.writer(file, lineterminator="\n")
        out.writerow(["mode", "actors", "p50_ns", "p95_ns", "p99_ns", "process_peak_kib",
                      "sum_client_peaks_kib", "payload_bytes_300_ticks", "elapsed_ns",
                      "payload_bytes_per_second", "blue", "red"])
        out.writerows(rows)


if __name__ == "__main__":
    main()
