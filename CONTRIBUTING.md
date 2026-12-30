# Contributing to Alderstep

A useful first contribution is a small, repeatable example of something that fails. For an incorrect trace, include the first differing tick, input, expected row, actual row, Blood version and operating system. For design work, start with the use case.

## Where a change belongs

A simulation tick, a dense data column and a point-crossing test are useful in many games. Keep them in the core. An invulnerability window, a checkpoint score or a camera shake belongs to the game that uses it. Add a separate package when a feature introduces an optional dependency, host capability or platform constraint.

Keep the core buildable without a window, network, GPU, private assets or AI credentials. Check the [project prompt](Alderstep-Prompt.md) for milestones and acceptance criteria.

## Before opening a pull request

1. Make one focused change. Include a small regression test when fixing a defect.
2. Run `python3 tools/check.py --native` from the repository root. See the [README](README.md) for setup. Include the commands and actual results in your pull request. Spell out any skipped checks.
3. If behavior changes intentionally, explain the first changed tick. Review any affected CSV, viewer reference data, tests and documentation together. A failing executable alone is insufficient reason to regenerate a fixture.
4. Check `git diff --check` and inspect the staged files. Leave out build output, credentials and private content.
5. Contribute only material you can share under the [project license](LICENSE). For third-party work, identify the source, version, license and required notices before adding it. Keep non-redistributable game assets outside this repository.

AI-assisted changes receive the same review as all other contributions. Explain the behavior and verify generated code against the pinned compiler.
