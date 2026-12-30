# Alderstep

**A general-purpose game engine experiment in [Blood](https://github.com/anomalyco/blood).** One small motion library, two independent sets of game rules, and a way to check both without opening a window.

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

On Linux x86-64 (Kali 2025.4 under WSL2), `python3 tools/check.py --native` passed seven tests on the starter and ten after the entity changes. Both compiled programs matched their eight-tick CSV traces on both runs. These checks used Blood 0.0.28, Clang 19.1.7 and Python 3.13.9.

The next step is to defer structural edits during simulation ticks. A complete ECS, graphics, editor, WebAssembly builds and network play are future work. The larger original medieval game is a separate project. These examples require no game assets or AI service.

## Entity lifetime

`Motion.add(position, velocity)` returns an `Entity` scoped to that table. Keep the handle with its original table. Separate tables can issue identical handles. Use `position(entity)?`, `set_velocity(entity, velocity)?` and `remove(entity)?` on the table. All three fail with `std.NotFound` after removal, even when a new entity has reused the slot.

The position column uses Blood's [SlotMap](https://github.com/anomalyco/blood/blob/v0.0.28/std/slot_map.blood). Each key combines a 32-bit slot index with a 32-bit generation. Removing an entity moves the last position and velocity into the gap and updates the moved entity's slot. Row order can change. If the generation wraps to zero, the slot is permanently retired.

## Inspect without Blood

With Python 3.9 or later, from the project root, run

```sh
python3 tools/check.py
```

This checks the two CSV files against an independent description of the eight ticks. It does not execute Blood.

## Build and test

Start with Linux x86-64, Clang 16 or newer, Python 3.9+ and [Blood 0.0.28](https://github.com/anomalyco/blood/releases/tag/v0.0.28). The workspace pins this version. Use the upstream setup instructions or extract the matching release archive and put the directory containing the executable on your PATH. Keep its bundled standard library beside it. Check the release's published SHA-256 before using a downloaded archive.

```sh
python3 tools/check.py --native
```

That runs `blood check` and `blood test`, builds both programs, executes each in a temporary directory, and compares their output to the checked-in traces. CI also compiles and tests the library outside the workspace. To reproduce the isolated check with Blood 0.0.28 on your PATH, run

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

## Extend the project

- **Engine developers** can start with [the library tests](engine/motion_tests.blood). The core has no platform capabilities or game dependencies.
- **Game developers** can follow either example. Add another workspace member that depends on `alderstep`. Own your rules, data and presentation there.
- **Coding agents** can follow the [implementation prompt](Alderstep-Prompt.md). Start with the existing tests, then extend the core in a small, reviewable change.

## License

The included source and documentation use the [MIT license](LICENSE). Alderstep is an independent project. The Blood toolchain is distributed separately by its maintainers.
