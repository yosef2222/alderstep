# Alderstep

**A general-purpose game engine experiment in [Blood](https://github.com/anomalyco/blood).** This development branch includes a headless simulation, two portable trace programs, desktop games, a scene editor and local network demonstrations.

[Design and milestones](Alderstep-Prompt.md) · [Contributing](CONTRIBUTING.md) · [MIT license](LICENSE)

## What happens on tick 4?

Both examples move from 36 to 48 in a single simulation tick. The engine tells each game which points it crossed.

| Example | What the game decides | Expected result |
| --- | --- | --- |
| [Duel](examples/duel/main.blood) | Is the blade in its release phase, and is the target at 44 unguarded? | One hit |
| [Checkpoints](examples/checkpoints/main.blood) | Which forward gates lie in the swept interval? | Two gates, at 39 and 44 |

Open [the trace viewer](docs/trace-viewer.html) in a browser after downloading the project. It starts with the expected values. You can load the CSV output of either native example to see its first divergence. All processing stays in the browser.

## Status

The [motion table](engine/motion.blood) supports creation, removal and safe slot reuse. The headless examples share motion and point-crossing queries. Their scoring rules live in the games.

The development workspace passes 54 tests in VM, native and optimized native modes on Linux x86-64 under WSL2. Both native examples and both browser modules match the original eight-tick traces. Linux uses GLX. The experimental Windows bridge uses WGL. Its standalone probe passed on Intel Iris Xe, but the [hosted Windows desktop job](https://github.com/yosef2222/alderstep/actions/runs/52968940339) failed at `68086cb`.

See [progress](PROGRESS.md) and [the roadmap](ROADMAP.md) for verified features and remaining work. The larger original medieval game is a separate project. These examples require no game assets or AI service.

## Entity lifetime

`Motion.add(position, velocity)` returns an `Entity` scoped to that table. Keep the handle with its original table. Separate tables can issue identical handles. Use `position(entity)?`, `set_velocity(entity, velocity)?` and `remove(entity)?` on the table. All three fail with `std.NotFound` after removal, even when a new entity has reused the slot.

The position column uses Blood's [SlotMap](https://github.com/anomalyco/blood/blob/v0.0.28/std/slot_map.blood). Each key combines a 32-bit slot index with a 32-bit generation. Removing an entity moves the last position and velocity into the gap and updates the moved entity's slot. Row order can change. If the generation wraps to zero, the slot is permanently retired.

## Simulation ticks

1. Apply input to live entities. `input_word(seed, motion.tick())` yields repeatable input for a given tick.
2. Read rows with `motion.visit` and enqueue structural changes on a separate `Commands` for that table.
3. Call `motion.advance(mut commands)`. Every current row moves once. The queue drains in submission order, reporting created handles, removals and stale requests. New rows start moving next tick. Use `step()` alone when there are no edits.
4. Take a `motion.snapshot()` at the boundary. Call `snapshot.restore()` to create an independent table with the same clock, live handles, free slots and generations. Keep game state and the input seed alongside the snapshot. Discard handles issued in an abandoned future.

The [replay test](engine/snapshot_tests.blood) compares canonical integer rows sorted by entity key after every replayed tick. Snapshots are in-memory copies. They do not define a file format.

## Inspect without Blood

With Python 3.9 or later, from the project root, run

```sh
python3 tools/check.py
```

This checks the two CSV files against an independent description of the eight ticks. It does not execute Blood.

## Build and test

Start with Linux x86-64, Clang 16 or newer, Python 3.9+ and [Blood 0.0.28](https://github.com/anomalyco/blood/releases/tag/v0.0.28). The workspace pins this version. Use the upstream setup instructions or extract the matching release archive and put the directory containing the executable on your PATH. Keep its bundled standard library beside it. Check the release's published SHA-256 before using a downloaded archive.

The full workspace links the desktop bridge for scene and workshop tests. Install `libx11-dev libgl-dev libglx-dev` on Debian or Ubuntu before running the native command. The isolated engine check below has no graphics dependencies.

```sh
python3 tools/check.py --native
```

For just the engine and two portable executables, use `python3 tools/check.py --headless-native`. This still typechecks the workspace. It selects the core and both examples for native testing and compares their output to the same fixtures. On Windows x86-64 use `python tools/check.py --headless-native` from an x64 Visual Studio developer shell with LLVM Clang and the Windows SDK on the build path. Use `blood test --engine vm` for the whole workspace without compiling the Linux window bridge.

Both native commands run `blood check` and `blood test`, build both programs, execute each in a temporary directory, and compare their output to the checked-in traces. CI also compiles and tests the library outside the workspace. To reproduce the isolated check with Blood 0.0.28 on your PATH, run

```sh
core="$(mktemp -d)"
cp -R engine "$core/"
(cd "$core/engine" && blood check && blood test --engine native)
```

To inspect each trace directly, run

```sh
blood run duel.main > duel.csv
blood run checkpoints.main > checkpoints.csv
```

In the viewer, choose one of those files. For the expected results, see [duel](examples/duel/expected.csv) and [checkpoints](examples/checkpoints/expected.csv). Tick 1 starts at zero. Each row covers the distance after its starting point through its endpoint. This convention counts a gate on a shared boundary exactly once.

For the full local integration suite run `bash tools/verify.sh` after installing the Linux desktop and browser dependencies below. It runs software rendering on virtual displays and leaves the larger scale probe separate.

## Play on the desktop

On Windows x86-64, use an x64 Visual Studio developer shell with LLVM Clang, the Windows SDK, Python 3.9+ and Blood 0.0.28. Run these commands in PowerShell. The desktop checks open short-lived windows and write temporary copies of the edited scenes.

```powershell
python tools/check.py --native
python tools/desktop.py
.\build\alderstep.exe
.\build\studio.exe geometry\outpost.scene
```

On Linux, the optional [desktop package](desktop/) uses X11, GLX and compatibility OpenGL. Install the X11 and GL development headers, Xvfb, xauth, fixed X fonts and Mesa software rendering support. On Debian these are `libx11-dev libgl-dev libglx-dev xvfb xauth xfonts-base libgl1-mesa-dri`. Run the following from the root with a working X display for the interactive client.

```sh
bash tools/desktop.sh
./build/alderstep
```

In Ash Hall use A/D to move, Space to thrust and Shift to guard. Raise guard within four ticks of impact to parry. Q/E rotate the camera and T toggles the sweep trace. Press Tab for River Gates. Steer with WASD through each highlighted gate from left to right. R resets the scene, P pauses, period steps once and Escape closes the window.

The Blood client owns input mapping, scenes, camera and the fixed clock. The [Linux](desktop/glx.c) and [Windows](desktop/wgl.c) bridges share [drawing code](desktop/drawing.h). Each owns one window, context and font on the calling thread. Closing releases these and any preview buffers. GLX composites the inspector with a framebuffer texture. WGL uses a pixel copy so the system OpenGL 1.1 driver can draw the inspector. Both use system libraries. The headless core uses none of them.

## Run the browser comparison

On Linux with Blood 0.0.28, LLVM's `wasm-ld` and Chromium on PATH, run `python3 tools/browser.py --check`. Set `BLOOD_WASM_LD` or `CHROMIUM` to an absolute executable path when using a versioned binary. Open `build/web/index.html` offline to repeat the two WebAssembly runs and expand their CSV output. The diagrams still show the independent reference data.

Under **Scene comparison**, select **Try Outpost**. The first six frames match. At tick 6, Scout's velocity changes from 2 to 4. Move the slider to tick 7 to see how this affects position. **First difference** returns to the original change. The build generates both traces from the native scene CLI.

You can also compare your own files in either the built page or [the standalone viewer](docs/trace-viewer.html). Choose two `scenecli --trace` outputs or two `--json` snapshots. The viewer compares frames in order and nodes by index, lists every changed field and reports missing frames. Each file may contain up to 241 consecutive frames and 20 MiB. Browsers without support for the JSON reviver's source text reject ticks above the safe integer range to avoid rounding.

## Run a live local duel

On Linux with the desktop dependencies and an X display, run `python3 tools/live.py`. The launcher starts a dedicated host and two windows. The focused window receives A/D, Space and Shift. Switch focus to control the other player. After a knockout, press R in both windows to request a rematch. Escape leaves the match. The host listens only on IPv4 loopback, pairs the first two participants by source address and sends snapshots at a target of 60 Hz. The lobby expires after 30 seconds. Once play starts the host ends the match when a player stops sending input for five seconds.

If a player process crashes, the launcher tries one restart on the same local UDP port. The host keeps simulating while the seat is vacant. Recovery depends on that port remaining available and the client returning within five seconds. Escape exits normally. The demo has no authentication or internet matchmaking.

On shutdown the host freezes simulation and sends each seat a final snapshot with an end marker. Each client replaces its predicted state and acknowledges that tick and seat. The host retries unacknowledged results up to 12 times in total at 25 ms intervals. A client that misses every result still times out.

Run `LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s '-screen 0 1280x800x24 -noreset' python3 tools/live.py --check` to compare both clients with the host. A second run exits one player after the first two hits, restores that seat and verifies an additional hit by the replacement. A third run repeats recovery on the other client while delaying and dropping datagrams in both directions. The final run checks timeout behavior with a missing peer.

For an optional Linux contention test, run

```sh
LIBGL_ALWAYS_SOFTWARE=1 xvfb-run -a -s '-screen 0 1280x800x24 -noreset' python3 tools/live_stress.py
```

The test pins the host and a bounded CPU worker to one logical CPU for up to 25 seconds. It starts a rendered opponent twice more on the same seat, pauses it for 60 ticks, then suspends it until the host times out. Only test child processes are interrupted. The normal launcher still makes one automatic restart attempt per player.

## Replay a network duel

`python3 tools/network.py` starts a headless Blood server and two client processes on localhost for each of five recorded exchanges. The server assigns roles by connection, accepts input rather than damage, holds 16 ticks of history and replays both players together when late input arrives. Clients predict their own commands, reconcile snapshots and compute an interpolated remote position. The harness compares final fighter state.

The TCP exchange uses a deterministic simulation clock. The 0, 60 and 120 ms round-trip settings, jitter and lost messages are modeled at 60 Hz. This tests rollback and convergence. It does not measure internet latency or provide an authenticated multiplayer service.

## Edit a scene

Run `bash tools/editor.sh` with the Linux desktop dependencies. It builds the inspector and command-line tool and compares their edits on temporary files. Try an edit on a copy.

```sh
cp examples/arena/hall.scene build/trial.scene
./build/studio build/trial.scene
./build/scenecli build/trial.scene
./build/scenecli examples/arena/hall.scene set 1 -71 0 0 undo redo step > build/edited.scene
./build/alderstep build/edited.scene
```

Click a hierarchy row or use Up/Down to select a node. Use Tab to select X, Z, velocity X, parent, mesh, scale or yaw and Left/Right to adjust. Add child creates a node at the origin with an unused name. Delete removes a leaf. Undo and redo cover hierarchy changes, transforms and mesh bindings together. The toolbar controls play, step, undo, redo and save. Their shortcuts are P, period, Z, Y and F2. Saving atomically replaces the open file. Escape exits without saving pending changes. Try [River Gates](examples/checkpoints/river.scene) with the same tools.

Transform scenes start with `alderstep 1 TICK`. Each scene has 1–256 rows of `NAME PARENT X Z VX` with unique names, zero-based indices, parents before children and -1 for roots. Coordinates are absolute. Reparenting preserves transforms. `scenecli FILE` prints canonical state. Append commands in sequence. Invalid edits exit nonzero without writing partial output. Never redirect into the input file.

| Command | Effect |
| --- | --- |
| `add PARENT NAME` | Append a node at the origin. Use 1–32 printable ASCII characters without spaces. |
| `parent INDEX PARENT` | Attach to an earlier node or detach with -1. |
| `delete INDEX` | Remove a leaf and renumber subsequent indices and links. |
| `set INDEX X Z VX` | Change a transform. |
| `mesh INDEX NAME.obj` | Bind an OBJ next to the scene. Use `mesh INDEX -` to clear it. |
| `pose INDEX PERCENT YAW` | Set a bound mesh's scale (10–400 percent) and rotation (0–359 degrees). |
| `step`, `undo`, `redo` | Advance one tick or navigate the last 64 edits. |

The game reads initial fighter X positions from Hall or racer and gate X/Z positions from River. The preview clock and velocities are editor-only. A game can reject valid generic data, such as a course with unordered gates.

### Inspect or replay a scene from a script

Build the command-line tool with `blood build scenecli.main -o build/scenecli` after creating the build directory. No display or AI service is needed. Either output mode accepts the edit commands above.

```sh
./build/scenecli --json geometry/outpost.scene pose 0 125 45
./build/scenecli --trace geometry/outpost.scene 240 > build/outpost.jsonl
```

`--json FILE` emits one object after all edits. `--trace FILE STEPS` writes that same object and one more per transform step, each on its own line. The limit is 240 steps, so the example includes 241 states. Each object has `schema` (currently 1), `tick` and an ordered `nodes` array. Every node has `index`, `name`, `parent`, `x`, `z`, `vx`, `mesh`, `percent` and `yaw`. The output describes the editor simulation. It omits combat and scoring. Invalid edits and tick overflow are rejected before output. Neither mode saves the document.

### Try unsaved edits

After `bash tools/editor.sh`, run `./build/workshop build/trial.scene` on a copy of Hall or River. Select the second row, move it with Left/Right and click **Try scene** or press F5. The game starts at the edited spawn. Use P and period to pause and step. F5 returns to the paused inspector, where Z still undoes the original edit. Each preview starts a fresh game. Gameplay leaves the document and its saved file untouched.

The [workshop example](examples/workshop/) connects the reusable [inspector](inspector/) to the [game scenes](examples/scenes/). The standalone studio remains independent of both games. A scene that fails the game's import checks stays open for editing.

### Inspect an OBJ mesh

The [geometry package](geometry/) loads a limited, position-only subset of OBJ. Use the same binaries built by `bash tools/editor.sh` to export or inspect the original [beacon sample](geometry/beacon.obj).

```sh
./build/scenecli --mesh geometry/beacon.obj > build/beacon.json
./build/studio --mesh geometry/beacon.obj
```

In the viewer use Q/E to orbit, W/S to tilt and R to reset. It fits the model to the window during drawing. JSON keeps the source coordinates in `vertices` and uses zero-based position indices in `triangles`. The loader accepts comments, `v X Y Z` and `f A B C` using positive indices into preceding vertices. It rejects unsupported directives, nonfinite coordinates and degenerate faces. It reads no external materials.

The limits are 256 KiB per file, 1,024 bytes per line, 4,096 positions, 8,192 triangles and ±10,000 units per coordinate.

### Bind geometry to a scene

Open `./build/studio geometry/outpost.scene` to see three nodes sharing the beacon. Select Scout and click **Cycle mesh** to attach it. To try the workflow on a copy, run

```sh
cp geometry/beacon.obj examples/arena/hall.scene build/
./build/scenecli build/hall.scene mesh 1 beacon.obj pose 1 125 45 undo redo > build/linked.scene
./build/studio build/hall.scene --asset beacon.obj
./build/workshop build/linked.scene
```

Repeat `--asset NAME.obj` to add choices. The inspector cycles through loaded meshes and an empty slot. At 100% scale the inspector fits the longest dimension to 76 world units. The document caches up to 16 distinct OBJ files, shared across nodes and undo history.

Version 2 scenes use `alderstep 2 TICK` with a sixth column on every row, either a sibling OBJ filename or `-`. Filenames use lowercase ASCII letters, digits, hyphens and underscores before `.obj`, with a 64-byte total limit. Keep the scene and its referenced files in the same folder when moving them. Missing, malformed and symlinked assets fail to load. Clearing the last binding restores the version 1 format.

Version 3 adds `PERCENT YAW` to each row. Left/Right changes scale by 10 percentage points or yaw by 15 degrees. Only bound meshes accept these edits. An unbound node uses `100 0`. Saving uses the earliest format that represents all edits, so a scene with only default mesh poses still saves as version 2.

Both studio and workshop accept `--asset`. Press F5 in workshop or pass a linked scene to `./build/alderstep`. Hall displays fighter meshes as team-colored markers above the health bars. River mounts them on the racer and gate posts. Root meshes stay at the edited coordinates. Bindings affect drawing only and disappear when you switch to the other game.

## Watch and measure Tarnwatch

Run `blood run field.main -- 32` on Linux with an X display to watch two teams contest three posts. The units form queues before entering one of three bridges. Opposing columns use separate lanes. A reversing leader can pass its own queue in the adjacent lane. Escape quits. The [scale probe](docs/scale.md) compares 2, 8, 16, 32 and 64 actors across separate headless bot, loopback and rendered workloads.

## Extend the project

- **Engine developers** can start with [the library tests](engine/motion_tests.blood). The core has no platform capabilities or game dependencies.
- **Game developers** can follow either example. Add another workspace member that depends on `alderstep`. Own your rules, data and presentation there.
- **Coding agents** can follow the [implementation prompt](Alderstep-Prompt.md). Start with the existing tests, then extend the core in a small, reviewable change.

## License

The included source and documentation use the [MIT license](LICENSE). Alderstep is an independent project. The Blood toolchain is distributed separately by its maintainers.
