# Tarnwatch scale probe

The [bridge run](scale-bridges-linux.csv) and [original run](scale-linux.csv) used Linux x86-64 on an Intel Core i5-12500H under WSL2, with 16 logical processors exposed and about 7.6 GiB of guest RAM. Blood 0.0.28 used `--release` with Debian Clang 19.1.7. The rendering process used Mesa software OpenGL under Xvfb at 1080 by 680. These numbers describe a small prototype on this host.

Tarnwatch has two teams, three control points and opposing ramparts. Each actor chooses a post every 120 ticks. Support within a radius of 42 advances capture. A viewer receives only actors within 180 units. Near actors use animated legs and far actors use a single box.

In the current [terrain model](../examples/siege/terrain.blood) each team has two ranks of 16 distinct spawn points. Units leave six units of clearance from open water and bridge edges. Each rank uses a separate lane on its side of the nearest bridge. Units heading to the center post use its bridge.

The [traffic rules](../examples/siege/traffic.blood) give each actor a 12 by 12 footprint. A move requires at least 12 units of separation on the same axis and side throughout the step. Unprocessed actors reserve their starts. Earlier actors reserve the paths they accepted. Priority rotates by one actor per tick without reordering packets. Units can wait, slide on land or use a passing lane on reversal. This is a local movement rule. A fully occupied objective can still have a queue. The earlier measurements below predate unit separation.

## Reproduce

With the Linux desktop dependencies and pinned compiler installed, run

```sh
LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s '-screen 0 1280x800x24 -noreset' python3 tools/scale.py
```

The script writes `build/scale.csv`. It can launch up to 64 local client processes. Each stage discards 30 warmup samples and measures the next 300 without pacing. Percentiles use nearest ranks 150, 285 and 297. The script checks objective scores across all three workloads at each stage.

## Bridge routing at `68086cb`

The three workloads agreed on the scores shown at tick 330. Each row describes one run per workload. Route changes affect actor proximity, capture times and packet sizes, so timings from the earlier map are only a historical reference.

| Actors | Bot tick p50/p95/p99 (µs) | Server tick p50/p95/p99 (ms) | Frame p50/p95/p99 (ms) | TCP payload per second (MB/s) | Teal / Ember |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 2 | 0.036 / 0.069 / 0.123 | 0.119 / 0.166 / 0.232 | 1.396 / 1.806 / 2.071 | 0.130 | 338 / 163 |
| 8 | 0.075 / 0.163 / 0.228 | 0.308 / 0.426 / 0.715 | 1.312 / 1.534 / 1.643 | 0.571 | 202 / 193 |
| 16 | 0.145 / 0.268 / 0.396 | 0.407 / 0.563 / 0.637 | 1.436 / 1.824 / 1.952 | 1.659 | 222 / 253 |
| 32 | 0.287 / 0.502 / 0.644 | 0.595 / 0.766 / 0.828 | 1.488 / 1.902 / 2.098 | 4.384 | 199 / 262 |
| 64 | 0.550 / 0.870 / 0.986 | 0.878 / 1.116 / 1.263 | 1.862 / 2.401 / 2.613 | 11.453 | 203 / 236 |

At 64 actors, peak memory was 1,920 KiB for bots, 1,792 KiB for the server and 102,412 KiB for rendering. Client peaks summed to 117,120 KiB. Sending the measured 3,113,850 bytes over five seconds at 60 Hz would average about 623 kB/s. This projection excludes protocol overhead.

## Original map before bridge routing

| Actors | Bot tick p50/p95/p99 (µs) | Server tick p50/p95/p99 (ms) | Frame p50/p95/p99 (ms) | TCP payload per second (MB/s) |
| ---: | ---: | ---: | ---: | ---: |
| 2 | 0.034 / 0.067 / 0.085 | 0.177 / 0.274 / 0.316 | 1.323 / 2.017 / 3.544 | 0.085 |
| 8 | 0.064 / 0.126 / 0.190 | 0.320 / 0.486 / 0.768 | 1.499 / 2.229 / 3.716 | 0.563 |
| 16 | 0.108 / 0.203 / 0.275 | 0.422 / 0.558 / 0.783 | 1.417 / 1.902 / 2.126 | 1.680 |
| 32 | 0.203 / 0.343 / 0.432 | 0.623 / 0.937 / 2.231 | 1.484 / 1.803 / 2.539 | 4.088 |
| 64 | 0.400 / 0.592 / 0.688 | 0.916 / 1.369 / 3.222 | 1.755 / 2.521 / 3.610 | 11.523 |

The bot timer covers order generation and the simulation step. Sub-microsecond samples include clock overhead. The server timer covers receiving one order per actual TCP client, stepping, building filtered packets and sending replies. The frame timer covers local bot simulation, drawing, buffer swap and `glFinish`. Network clients are headless. Frame and server workloads run separately.

Throughput counts application bytes in both directions divided by measured tick time. It excludes TCP headers, startup and warmup. At 64 clients, 3,484,360 payload bytes over 300 ticks would average about 697 kB/s at a paced 60 Hz. This is a projection. The loopback run used no artificial latency.

Each process reads its own Linux `VmHWM`. At 64 actors the bot process peaked at 2,048 KiB, the server at 1,920 KiB and the renderer at 101,972 KiB. Client peaks summed to 117,632 KiB. These peaks can occur at different times and count shared pages more than once. The raw CSV includes all stages.
