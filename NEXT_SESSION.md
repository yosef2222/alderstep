# Resuming Alderstep

Read [AGENTS.md](AGENTS.md), [the design](Alderstep-Prompt.md), [progress](PROGRESS.md) and [open tasks](TASKS.md). Inspect `git status -sb`, `git branch -vv`, `git log -8 --oneline` and `gh run list`. Work continues on `develop`. Preserve any local changes. The starter on `main` and historical `feature/motion-entities` branch have deliberately stayed separate.

Use Linux x86-64 Blood 0.0.28 with the adjacent std-store. In the original WSL checkout, `source build/activate.sh` selects the local compiler and linker while the temporary SDK exists. This file is ignored. For a fresh checkout use the release digest and installation steps in [CI](.github/workflows/ci.yml). Point `BLOOD_WASM_LD` at a versioned linker such as `wasm-ld-19` if needed.

Run `blood --version`, `python3 tools/check.py --native` and `git diff --check`. The combined Linux check is `bash tools/verify.sh` with the [desktop and browser dependencies](README.md) installed. It exercises both network paths and the graphical checks under Xvfb. Keep the X server alive across window recreation with `-noreset`. Run the [15-stage scale probe](docs/scale.md) separately. Review measurements before updating the recorded CSV.

## Code map

- [Simulation](engine/) owns stable handles, dense motion, tick boundaries, deferred edits and snapshots. The original CLI clients still produce the same two traces.
- [Arena](examples/arena/) owns combat. [Relay](examples/relay/) shares history and prediction between the recorded TCP exchange and live UDP duel. [Netduel](examples/netduel/) has both hosts. [Play](examples/play/) has local scenes and the live graphical client.
- [Desktop](desktop/) owns X11, GLX and basic controls. [Studio](studio/) and [scenecli](tools/scene/) use the same [document](editor/document.blood). The game validates spawn data separately.
- [Siege](examples/siege/) defines Tarnwatch. [Field](examples/field/) renders it and [scale](examples/scale/) runs the network and bot benchmarks.

The simulation queue is table-local. Snapshots capture motion at tick boundaries. Games must retain their own inputs, scoring and state for rollback. Keep the two original CSV fixtures independent.

## Next checks

The latest verified state includes 31 tests and rematch voting on top of the original live match commit `7e386ac`. Native Windows compilation needs the development tools listed in [progress](PROGRESS.md). Recheck GitHub Actions before claiming a remote result. Earlier runs were queued without a runner at inspection.

The dropout test deliberately loses one peer. The remaining client receives a leave message after five seconds. Round reset waits until the knockout leaves the 16-tick history and retains the global sequence. Preserve those invariants when adding reconnect support. The next editor increment is content import and hierarchy editing. Keep the benchmark workloads and editor independent of private game assets.
