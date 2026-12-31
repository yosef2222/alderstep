# Resuming Alderstep

Read [AGENTS.md](AGENTS.md), [the design](Alderstep-Prompt.md), [progress](PROGRESS.md) and [open tasks](TASKS.md). Inspect `git status -sb`, `git branch -vv`, `git log -8 --oneline` and `gh run list`. Work continues on `develop`. Preserve any local changes. The starter on `main` and historical `feature/motion-entities` branch have deliberately stayed separate.

The owner's current priority is WSL. Use a fresh Linux clone and keep Windows debugging deferred. At `68086cb` all 54 tests passed in three Linux modes. The [hosted run](https://github.com/yosef2222/alderstep/actions/runs/52968940339) passed Linux and failed the Windows native desktop step. Preserve that distinction.

Use Linux x86-64 Blood 0.0.28 with the adjacent std-store. In the original WSL checkout, `source build/activate.sh` selects the local compiler and linker while the temporary SDK exists. This file is ignored. For a fresh checkout use the release digest and installation steps in [CI](.github/workflows/ci.yml). Point `BLOOD_WASM_LD` at a versioned linker such as `wasm-ld-19` if needed.

Run `blood --version`, `python3 tools/check.py --native` and `git diff --check`. The combined Linux check is `bash tools/verify.sh` with the [desktop and browser dependencies](README.md) installed. It exercises both network paths and the graphical checks under Xvfb. Keep the X server alive across window recreation with `-noreset`. Run the [15-stage scale probe](docs/scale.md) separately. Review measurements before updating the recorded CSV.

## Code map

- [Simulation](engine/) owns stable handles, dense motion, tick boundaries, deferred edits and snapshots. The original CLI clients still produce the same two traces.
- [Arena](examples/arena/) owns combat. [Relay](examples/relay/) shares history and prediction between the recorded TCP exchange and live UDP duel. [Netduel](examples/netduel/) has both hosts. [Play](examples/play/) provides the desktop clients.
- [Desktop](desktop/) owns X11, GLX and basic controls. [Studio](studio/) and [scenecli](tools/scene/) use the same [document](editor/document.blood). [Workshop](examples/workshop/) combines the [inspector](inspector/) with [game scenes](examples/scenes/) for F5 previews. Keep game imports out of the editor and inspector.
- [Geometry](geometry/) validates a limited OBJ subset. [Meshview](meshview/) draws fitted geometry. Both studio and scenecli take `--mesh FILE.obj`. The JSON export uses source units. The [Outpost scene](geometry/outpost.scene) demonstrates shared sibling assets.
- [Siege](examples/siege/) defines Tarnwatch. [Field](examples/field/) renders it and [scale](examples/scale/) runs the network and bot benchmarks.

The simulation queue is table-local. Snapshots capture motion at tick boundaries. Games must retain their own inputs, scoring and state for rollback. Keep the two original CSV fixtures independent.

## Next checks

The desktop revision at `18e9f00` includes local peer recovery, undoable mesh bindings, per-node scale and yaw, F5 previews and JSON scene traces. The local Windows machine lacks the Visual C++ workload for a full native Blood link. Check the latest GitHub run separately.

Tarnwatch's [routing](examples/siege/terrain.blood) and renderer share river and bridge dimensions. The [bridge run](docs/scale-bridges-linux.csv) scored 203/236 with 64 actors. Preserve both CSVs as historical baselines. Re-run all 15 stages after a traversal change and compare scores within each actor count across bots, TCP and rendering. The next Linux task is deterministic unit separation at bridge entrances. Test opposite orders, stationary queues and a reversal without stepping into open water.

Run `./build/scenecli --trace geometry/outpost.scene 240` for the initial snapshot and 240 preview steps. [The schema](tools/scene/export.blood) is independent of the scene storage version. Compare two JSONL traces in the [offline viewer](docs/trace-viewer.html). Build the page with `python3 tools/browser.py --check` to include the WebAssembly runs and the **Try Outpost** sample. Keep the two original CSV fixtures independent.

The Windows port uses `desktop/wgl.c` with `desktop/drawing.h` shared by GLX. Build the standalone probe in WSL using `x86_64-w64-mingw32-gcc -std=c11 -O2 -Wall -Wextra -Werror tools/wgl-smoke.c -o build/wgl-smoke.exe -lopengl32 -lgdi32 -luser32` and run the executable from Windows. It creates hidden windows. The hosted developer shell runs `python tools/check.py --native` and `python tools/desktop.py`. Check the latest CI result.

The live launcher restarts a failed client once on its original loopback port. Its checks exercise direct and delayed recovery and loss during shutdown. A missing player still times out after five seconds. Round reset waits until the knockout leaves the 16-tick history and retains the global sequence. The optional [CPU contention test](tools/live_stress.py) runs separately from the combined suite. Keep the benchmark workloads and editor independent of private game assets.
