# Resuming Alderstep

Read [AGENTS.md](AGENTS.md), [the design](Alderstep-Prompt.md), [progress](PROGRESS.md) and [open tasks](TASKS.md). Inspect `git status -sb`, `git branch -vv` and `gh run list`. Work on the latest verified development branch. Preserve any local changes.

Use the Linux x86-64 release pinned in `workspace.blood`, with its adjacent std-store. Run `blood --version` and `python3 tools/check.py --native` first. Temporary SDK paths may disappear across sessions. The workflow pins the archive digest and shows installation steps.

The simulation queue is table-local. Snapshots capture motion at tick boundaries. Games must retain their own inputs, scoring and state for rollback. Keep the two original CSV fixtures independent.
