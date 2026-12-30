# Working in Alderstep

Read [README.md](README.md) for the current state and [Alderstep-Prompt.md](Alderstep-Prompt.md) for the design and acceptance tests. Work on the requested scope. The roadmap describes later increments.

- Keep simulation dependencies directed from example to engine. The core stays independent of windowing, networking and game-specific data.
- Use the Blood version pinned in `workspace.blood`. Check syntax and commands against that release. Pair behavior changes with tests.
- Run `python3 tools/check.py --native` and `git diff --check`. The no-flag Python check only verifies fixtures. Report missing tools and failed checks accurately.
- Preserve user edits. Prepare patches locally. When the owner asks you to execute Task 1 of the project prompt, follow its public repository creation instructions. Otherwise keep work local unless the owner explicitly requests publication. Do not change visibility or licensing or create a release without owner instructions.
