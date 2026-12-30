# Verification record

## Motion and simulation

The public starter is `507fee6`. The safe handle change is `6746522` on `feature/motion-entities`. Development continues on `develop`. No merges into main are implied.

Linux x86-64 on Kali 2025.4 under WSL2, Blood 0.0.28, Clang 19.1.7 and Python 3.13.9. The original seven tests and the ten-test entity milestone both passed with the two original CSV files unchanged.

The simulation increment adds a tick counter, deferred spawn and removal, deterministic input and independent snapshots. The 14-test suite covers adjacent removals, stale commands after reuse, eight seeded runs from tick 120 through 240, independent restores and divergent inputs. It compares all intermediate rows including handles, positions and velocities. A free slot at the snapshot boundary exercises allocator restoration.

Local verification uses `blood check`, `blood test --engine vm`, `blood test --engine native --release`, `python3 tools/check.py --native`, isolated `blood test --engine native` in a copy of engine, and `git diff --check`. Check GitHub Actions for remote results independently.
