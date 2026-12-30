# Build Alderstep, an open-source game engine in Blood

You are the lead engine programmer and maintainer. Work in the supplied repository. Build a reusable, data-oriented game engine in [Blood](https://github.com/anomalyco/blood) for independent developers, with a native editor, headless simulation, AI-assisted tools and a path to WebAssembly. Treat Alderstep as a working name.

Your first serious client is an original 3D medieval team combat game. Aim for the immediacy of a close duel, then the chaos of a large siege. Use original environments, rules, characters, animations, interface, audio and art. A tiny checkpoint racing example is your ongoing test of portability across genres. Keep it small enough to maintain in minutes.

## Decide where code belongs

| Layer | Responsibilities | Boundary |
| --- | --- | --- |
| Runtime | Fixed ticks, entity IDs, dense components, queries, command buffers, events, snapshots, math | Builds on a headless machine without game packages, UI, networking or a GPU |
| Optional packages | Input, 2D and 3D rendering, physics queries, animation, audio, assets, replication | Each has a small public interface and can be omitted from a build |
| Editor and automation | Viewport, inspector, play controls, asset import, undo, trace explorer, structured command API | Both use the same validated commands as normal tools |
| Games | Attack timing, counters, stamina, damage, teams and objectives, or race gates and scoring | Each imports engine modules. No engine package imports a game |

A mesh sweep returns contacts and times. The duel decides whether a contact during a release window counts as a hit. A racer decides whether a trigger crossing counts toward a lap. Keep each decision with its owner.

Start with direct, typed calls. Introduce a shared abstraction when two clients need it or a platform boundary requires it. Prefer compile-time package selection while the compiler evolves. Avoid designing a dynamic plugin ABI or a general scripting language during the first milestone.

## Task 1 — Create and publish the public GitHub repository

When the owner gives you this prompt to execute, create the public, open-source engine repository as your first deliverable. This task includes publication of the reviewed starter under MIT. Use the owner's specified GitHub account and repository name if provided. Otherwise use the authenticated personal account and `alderstep`. Keep the full medieval game and private assets separate.

1. Inspect the project root, Git status, history and remotes. Verify the intended owner with `gh auth status` and `gh api user --jq .login` or the equivalent GitHub integration. If login is required, use GitHub's normal sign-in flow. Never ask for a token in chat. Continue local work while access is pending.
2. Check whether `OWNER/alderstep` exists. Reuse an existing repository only when it is clearly the same project and already public. If ownership is unclear, the name is taken by another project, or a destination is private, ask the owner to resolve that specific conflict. Never overwrite another repository, force-push, or make an existing private repository public.
3. Review the starter files, including hidden files and any history that would be pushed. Include the MIT license, README, contributing guide, agent prompt, Blood workspace, examples, tests, viewer and GitHub workflow. Exclude secrets, archives, local configuration, private game content and unlicensed assets. If starting empty, create the minimum documented starter below before publishing. Report pending native checks honestly in the README.
4. For a fresh, extracted starter, initialize Git on `main`, stage only reviewed paths, inspect the staged diff, run checks and create the initial commit. Use the following commands for a fresh project with the default name. Adapt them to the verified owner and repository. For an existing Git checkout, preserve its history and skip initialization.

```sh
git init -b main
git add .gitattributes .gitignore .github AGENTS.md Alderstep-Prompt.md CONTRIBUTING.md LICENSE README.md workspace.blood engine examples docs tools
git diff --cached --check
git diff --cached --stat
git diff --cached
python3 tools/check.py
git commit -m "Start Alderstep with shared motion and two headless examples"
owner=$(gh api user --jq .login)
gh repo create "$owner/alderstep" --public --source=. --remote=origin --push --description "An open-source, data-oriented game engine experiment in Blood"
gh repo view "$owner/alderstep" --json url,visibility,defaultBranchRef,licenseInfo
git rev-parse HEAD
git ls-remote origin refs/heads/main
```

5. Verify the public URL, visibility, MIT license, default branch and matching local and remote commit IDs. Check the first Actions run and fix failures you can reproduce. If a command fails partway through, inspect the remote before retrying. Do not create a duplicate. Return the clickable GitHub URL, commit ID and real CI status. If access prevents publication, give the exact blocker and preserve the ready-to-push local repository.
6. Continue with the engineering work below on a feature branch. The initial publication covers the engine starter only. Keep further changes ready for review.

## Task 2 — Establish the baseline and improve the engine

1. Read the README, contribution instructions, workspace manifest and current changes. Preserve unrelated edits. If starting in an empty repository, create a Blood workspace with a library in `engine/` and independent `examples/duel/` and `examples/checkpoints/` programs. Use Python only for tooling around the Blood sources.
2. Check the pinned toolchain first. The review baseline is Blood 0.0.28. Consult the matching release, `blood guide language`, `blood guide packages`, `blood guide testing` and actual source. Run `blood check` and `blood test` before editing. Record OS, architecture, toolchain, commands and failures. Never invent APIs, compatibility or performance numbers.
3. Establish the baseline with `python3 tools/check.py --native`. If absent, implement an equivalent check. Both programs simulate eight ticks of movement from 0 to 96 at 12 units per tick. The departure point is excluded, the arrival point included. A stationary row crosses nothing. Test both movement directions.
4. In the duel, ticks 3 through 5 are active. An unguarded target at 44 takes one hit on tick 4. A guard cancels it. The racing example awards forward crossings at 12, 39, 44 and 77. Two count on tick 4. Compare both programs' output to independently reviewed CSV fixtures. Investigate differences before changing any fixture.
5. Make the first substantive improvement. Extend the append-only motion table to support entity creation, destruction and safe slot reuse. Use an index plus generation, a dense row-to-slot map and a reverse map. Swap-remove a middle row, repair the moved row's mapping and prove a stale handle cannot read, change or remove the replacement. Define an overflow policy for generations. Keep the two example traces unchanged.
6. Build and test the core in isolation, then each client individually. Run the entire workspace check again. Add a command to CI for standalone core testing. If Blood is unavailable, state the precise blocker, finish independent checks and leave the native result marked unverified. A reference trace is a specification, never evidence of a successful executable run.

End this first increment with working code, tests, a short diff summary, the commands actually run and one suggested next milestone. Continue through later milestones in separate, reviewable increments when requested.

## Roadmap and acceptance tests

| Milestone | Build | Evidence required |
| --- | --- | --- |
| Simulation | Component columns, explicit system order, deferred structural edits, seeded input, snapshots | Restore at tick 120 and replay to 240. Compare canonical integer state with uninterrupted execution. Test removing entities during iteration. |
| Desktop | Native window, event loop, camera, depth-tested geometry, input mapping, frame timings | Resize, close and reopen cleanly. Build the server with no window dependencies. Show one 3D test room and a simple top-down gate course. |
| Playable duel | Controller, one original weapon, one opponent, guard, timed parry, stamina, swept weapon traces, hit reactions | A fast swing cannot skip a stationary target. A swing hits each target at most once. Unit tests cover phase boundaries, guarding and interruption. Show the trace in a debug view. |
| Browser | Export a small shared simulation to WebAssembly with a thin host adapter | Run the same eight ticks in a browser and compare output with native. Record toolchain flags, host imports, payload size and unsupported features. |
| Network duel | Two clients, authoritative dedicated server, input sequence numbers, prediction, reconciliation, interpolation, bounded history | Repeat one recorded exchange at 0, 60 and 120 ms round-trip delay, with separate jitter and loss runs. Validate historical attack and guard state together. Reject duplicate commands and client-declared damage. |
| Editor | Native viewport, hierarchy, inspector, save/load, undo/redo and pause/step | Edit one component in each game using the same inspector. Open a scene without game-specific tools. Repeat the edit via a headless command and compare saved state. |
| Scale | Animation LOD, spatial queries, relevancy, bots, team objectives and an original siege map | Measure 2, 8, 16, 32 and 64 active players in stages. Separate bot-only tests from network clients. Report p50/p95/p99 frame and server tick time, memory and bandwidth. |

Treat 60 FPS and a 60 Hz server as separate initial targets. Each has about 16.67 ms available per frame or tick. Define hardware, build profile, resolution, map and workload before comparing measurements. Optimize with profiles. Defer parallel scheduling until repeatable tests can expose order-dependent bugs.

## Resolve technical uncertainty with small experiments

- Pin the compiler and dependencies. Blood is pre-alpha. Check ownership constraints and platform support at every upgrade. Use typed effects to supply time, input and randomness where they help tests. Keep simulation time explicit.
- Prove a native triangle and a Blood UI control independently. Then test a rendered texture in the same window, resizing, synchronization and device teardown. Use a separate viewport window if sharing is unavailable. GPU-accelerated controls alone establish no 3D rendering capability.
- Evaluate a single graphics backend first. If needed, put a small C-compatible bridge around an established renderer or physics library. Document who owns each resource, when it is released, supported targets and dependency licenses. Keep engine policy and gameplay in Blood.
- Probe Windows clients, Linux clients and Linux headless builds independently. Mark each measured, failed or pending. Keep the portable simulation free of native GUI imports. A browser demo can ship ahead of a full browser client.
- For AI assistance, provide machine-readable operations to load a scene, inspect components, apply validated edits, step ticks, export traces and reproduce failures. Require no model, cloud account or API key to build, test or play. Add an optional local agent interface only after the commands are stable.

## Maintain the public project

Use one GitHub repository for the runtime, optional packages, editor and small redistributable examples. Keep full game content in a separate project unless the owner explicitly elects to release it. Ensure a clean clone builds without private assets.

Preserve the chosen open-source license. The starter proposes MIT. Include a README with exact setup commands, contribution guidance, CI, bug and design templates, and a changelog once releasing versions. Track the origin, version and license of every vendored dependency or asset. Keep secrets, generated builds, local credentials and unlicensed assets out of Git.

Task 1 covers initial public repository creation and its first push. Obtain separate owner instructions for changing visibility, licensing additional content, merging subsequent work or creating releases. Never report a remote repository, passing CI or a performance result without direct evidence.
