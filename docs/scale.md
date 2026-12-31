# Tarnwatch scale probe

The [raw results](scale-linux.csv) come from one Linux x86-64 run on an Intel Core i5-12500H under WSL2, with 16 logical processors exposed and about 7.6 GiB of guest RAM. Blood 0.0.28 used `--release` with Debian Clang 19.1.7. The rendering process used Mesa software OpenGL under Xvfb at 1080 by 680. These numbers describe a small prototype on this host.

Tarnwatch has two teams, three control points and opposing ramparts. Each actor chooses a post every 120 ticks. Support within a radius of 42 advances capture. A viewer receives only actors within 180 units. Near actors use animated legs and far actors use a single box.

The measurements below predate bridge routing. In the current [terrain model](../examples/siege/terrain.blood) each team has two ranks of 16 distinct spawn points. Units leave six units of clearance from open water and bridge edges. They approach a bridge along their own bank, cross within its deck and leave at the far bank. Changing destination mid-crossing can reverse direction. Units can overlap each other. The benchmark excludes character collision resolution and mesh skinning.

## Reproduce

With the Linux desktop dependencies and pinned compiler installed, run

```sh
LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s '-screen 0 1280x800x24 -noreset' python3 tools/scale.py
```

The script writes `build/scale.csv`. It can launch up to 64 local client processes. Each stage discards 30 warmup samples and measures the next 300 without pacing. Percentiles use nearest ranks 150, 285 and 297. The script checks objective scores across all three workloads at each stage.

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
