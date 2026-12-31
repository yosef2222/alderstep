# Verification record

## Motion and simulation

The public starter is `507fee6`. The safe handle change is `6746522` on `feature/motion-entities`. Development continues on `develop`. No merges into main are implied.

Linux x86-64 on Kali 2025.4 under WSL2, Blood 0.0.28, Clang 19.1.7 and Python 3.13.9. The original seven tests and the ten-test entity milestone both passed with the two original CSV files unchanged.

The simulation increment adds a tick counter, deferred spawn and removal, deterministic input and independent snapshots. The 14-test suite covers adjacent removals, stale commands after reuse, eight seeded runs from tick 120 through 240, independent restores and divergent inputs. It compares all intermediate rows including handles, positions and velocities. A free slot at the snapshot boundary exercises allocator restoration.

Local verification uses `blood check`, `blood test --engine vm`, `blood test --engine native --release`, `python3 tools/check.py --native`, isolated `blood test --engine native` in a copy of engine, and `git diff --check`. Check GitHub Actions for remote results independently.

## Browser

`python3 tools/browser.py --check` passed on Chromium 142.0.7444.175 with LLD 19.1.7. The linker was missing initially. A temporary copy of Debian's lld-19 passed verification against the signed package index. Set `BLOOD_WASM_LD` if the installation lacks an unversioned executable.

`blood build APP.main --target wasm32-wasip1 --release` produced 23,444 bytes for duel and 22,922 for checkpoints at the simulation revision. Both modules import only `wasi_snapshot_preview1.fd_write` and `wasi_snapshot_preview1.proc_exit`. The offline page was 70,488 bytes including both base64 modules. The browser executed each module with fresh memory and matched the eight rows and header against each native executable. The adapter supplies output and exit only. Filesystem, networking, graphics and threaded WASI applications are outside this test.

## Arena

`blood test examples/arena --engine native` and the VM equivalent passed five combat tests. The 19-test workspace passed with the original traces. The game owns a lane-based ash pike duel, guard timing, stamina, mirrored sweeps, hit reactions, simultaneous contact resolution and opponent inputs. This is separate from the minimal eight-tick duel fixture.

## Linux desktop

`bash tools/desktop.sh` built the interactive client and passed the GLX smoke check under Xvfb with Mesa software rendering. A first run on a resetting virtual display failed on window creation. Keeping the X server alive with `-noreset` allowed repeated close and reopen cycles. The test resizes each window, reads a near triangle in front of a later far triangle, checks pixels from both scenes, verifies a hit and finishes all four gates. It exercises X11 close events. The interactive frame was also inspected at 1080 by 680. Input tests use mapped flags. Physical keyboard, hardware GPU, Windows, macOS and the separate Blood UI package remain unverified. The frame readout is elapsed wall time, not a performance benchmark.

## Network replay

`python3 tools/network.py` passed five three-process runs of 128 ticks. Both clients agreed with the server on every final snapshot. The 0, 60 and 120 ms round-trip inputs and jitter ended at 75 health each. Loss omitted every thirteenth input and every eleventh return snapshot. Omitting the tick 13 parry left the defender at 50 health. The virtual one-way delay rounds up to the next tick. The last eight inputs are idle and the last snapshot is flushed immediately.

The workspace passed 22 tests. Cases include reversing a hit when a guard arrives late, rejecting duplicate, stale and impossible commands, and checking prediction correction and remote interpolation. `ldd build/netduel` showed only libc and the Linux loader. The demonstration uses blocking local sockets, fixed replay length and a compact replay-specific packet. Continuous interactive play and real impaired links remain open.

## Editor

`bash tools/editor.sh` opened Hall, River and the generic [preview](editor/preview.scene) in a real GLX inspector on Xvfb. It exercised the keyboard handler for select, increment, undo, redo and step. Each atomic save matched the CLI batch byte for byte and round-tripped. The game loaded both edited examples and retained the edited spawn after reset. Three editor tests passed in both VM and native modes. The full 25-test workspace, desktop smoke and original traces passed. The inspector is a transform preview. It does not simulate game rules, import meshes or edit hierarchy links.

## Scale

All 15 [Tarnwatch stages](docs/scale.md) passed with matching objective scores. A preliminary memory measurement included Python's peak before exec. The recorded run instead reads each program's Linux high-water mark. The 28-test workspace passed in VM, native and optimized native modes with both CSV traces unchanged. A 64-actor frame was inspected on Xvfb.

## Windows probe

The checksum-verified Windows x86-64 Blood 0.0.28 archive passed `blood check` and all 28 VM tests, including the eight replay seeds. `blood build duel.main` failed before native compilation because the compiler could not start `clang.exe`. No Windows C++ workload or Windows SDK was found in the standard installation paths. The current native viewport is Linux GLX only.

## Shared editor viewport

The inspector uses a Blood button control and a single GLX context. A color texture and depth renderbuffer hold the viewport. The same context samples that texture in the UI pass. The bridge reallocates storage after resize and releases all three framebuffer objects on close. No additional toolkit is required. `bash tools/editor.sh` now reads the standalone button color, resizes the window, sends X11 selection and toolbar clicks, reads back the composited viewport and checks all three resulting files. All cases passed. This exercises the local control library. Upstream `pkg/ui` interoperability is unmeasured.

## Live loopback duel

`tools/live.py --check` under Xvfb started a headless UDP host and two GLX clients. Both reported the same final tick (145) and health (75 each) as the host. The server uses a monotonic clock, a 16-tick history and nonblocking input. The live packet uses 64-bit sequence numbers. A new snapshot can resynchronize a client after a missed update. The fixed TCP replay and live clients share the [relay](examples/relay/) code. The simulated impairment matrix passed again. `ldd build/host` showed libc and the Linux loader only. Live input, interpolation and prediction are scoped to localhost. Physical two-player input and public networking remain unverified.

## Combined verification

The full `bash tools/verify.sh` run passed in a clean Linux clone of `7e386ac` with the verification script copied in and the verdict cache disabled. This included ten isolated core tests, 30 tests in each of VM, native and optimized native execution, the TCP replay matrix, desktop and editor smoke tests, two rendered UDP clients and Chromium trace parity. The Windows compiler also passed all 30 VM tests. No GitHub Actions conclusion was available when these results were recorded.

## Rematch and disconnect

The follow-up passed 31 Linux workspace tests in native and release modes and 31 Windows VM tests. The six relay tests passed in the Linux VM as well. A rematch requires both votes after the knockout leaves the rollback window. It clears old history and keeps the clock monotonic. The live smoke test verified two hits, then simulated a disappearing UDP peer without sending a leave message. The host continued processing input and notified the remaining participant at tick 300. The TCP matrix and both original traces still matched.

The complete suite passed in a clean clone of `186e289` with `BLOOD_NO_VERDICT_CACHE=1`, including all 31 tests in all three Linux execution modes.

## Hierarchy editing

The inspector and scenecli now share add, reparent and leaf deletion commands. The history includes parent links and aligned transform rows. Deleting a middle leaf repairs later indices. The 33-test workspace passed in VM, native and optimized native modes on Linux and in the Windows VM. Xvfb clicks added and deleted a child. The saved files for all three scenes matched headless edits including a parent change. Invalid batches wrote no output.

## Live recovery and interpolation

The UDP client now samples remote position on its own frame clock. A short gap interpolates the last tick of movement. A gap longer than the 16-tick history or a rematch jumps to the new sample. Render coordinates stay separate from combat. All 34 tests passed in Linux VM, native and release modes and in the Windows VM. The five TCP cases remained unchanged.

Under Xvfb both clients and host agreed on 75/75 health at tick 145. In the recovery test one process exited at tick 85 without leaving. A new process bound the same source port, regained the left role at tick 87, and landed a third hit. All three reported 75/50 at tick 145. A separate missing peer still timed out at tick 300. Loopback port reuse offers no authentication.

The [live impairment harness](tools/delay.py) forwards real local datagrams with 45–75 ms of requested delay per direction. It drops input sequences divisible by 13 and snapshots divisible by 11, preserving the last state and leave message. Three repeated second-client restarts under Xvfb all regained the right seat at tick 87 and agreed on 50/75 at tick 145. Each run dropped 17–20 client datagrams and 26 snapshots. Socket scheduling changes the counts.

## Workshop preview

Both games now share the same fixed-step clock between play and preview. Blood rejected importing the game and studio executable packages directly because of their window service providers. The shared scene and inspector libraries instead receive the window from each entry point. The workshop requires no network capability.

The native test edited a spawn, clicked Try scene, verified player movement, returned to the original document, undid the edit and compared the on-disk file. Both games passed under Xvfb. The generic studio and CLI still matched for all three documents. Linux VM, native and optimized native runs passed all 37 workspace tests without the verdict cache. Windows passed all 37 VM tests. Tests cover quick inputs, resets, pause, step, bounded catch-up and rejecting incompatible documents.

## OBJ import

The [beacon](geometry/beacon.obj) was authored here as 22 positions and 36 triangular faces. The CLI exports its coordinates and zero-based indices as JSON. The native preview passed the Xvfb pixel checks before and after a camera rotation and resize. The 960 by 640 window was also inspected visually. The importer accepts position-only triangles. Saved transform documents do not yet bind a mesh to a node.

The 41-test workspace passed without cached verdicts on Linux in native, release and VM modes and on Windows in the VM. Geometry tests cover bounds, coordinate validation, malformed and degenerate faces, unsupported directives, comments and capacity limits. The ten isolated core tests passed without the geometry or desktop packages.

## Linux CI and portable scene assets

The GitHub runner for `ff4f1a1` passed the isolated engine but lacked `GL/glx.h` for three desktop-dependent tests. [Run 52911153594](https://github.com/yosef2222/alderstep/actions/runs/52911153594) passed after `8c755d4` installed the GLX dependencies after the isolated engine step and added the native desktop and editor smoke tests.

The [binding test](tools/bindings.py) compares a native click with a CLI batch, exercises undo and redo, checks a changed pixel under Xvfb, verifies two references to one mesh, moves a bundle and rejects missing, invalid and symlinked assets. Both games passed. Clearing the final reference produced the original version 1 bytes. All 43 Linux native tests and 43 Windows VM tests passed. The two original traces stayed unchanged.

[GitHub Actions](https://github.com/yosef2222/alderstep/actions/runs/52911761406) passed the new tests on `163dcaf`. The follow-up renders attachments in both local games and F5 previews. Xvfb readback verified a pixel changed when the root mesh was present and returned to the same value after redrawing. The simulation test compares unadorned and linked combat ticks, racer position and first-gate scoring. All 44 tests passed in Linux native, release and VM modes and on the Windows VM. The two-fighter play window was inspected at 1080 by 680.

## Repeated peer interruption

[GitHub Actions](https://github.com/yosef2222/alderstep/actions/runs/52912072891) passed `6e37805`. Under Xvfb, [the contention test](tools/live_stress.py) ran the actual UDP host alongside a worker pinned to the same logical CPU. The rendered player regained its seat twice. The other player retained 50 health after two hits. The rejoined client recovered after a 60-tick pause and was still active at tick 558. A final suspension produced a leave message after 5.00 seconds at tick 858. This test exercises host recovery. It launches replacements directly and keeps the normal launcher's retry limit unchanged.

## Loss during shutdown

The host sends a self-contained terminal snapshot and retries each unacknowledged result up to 12 sends. The delayed test dropped tick 145, the first two terminal messages to both clients and one receipt. Both clients agreed with the host at 50/75 health. The missing receipt triggered exactly 12 sends for that seat. The first dropout assertion assumed the survivor was left. The harness now checks its assigned seat and the complete final state. Three repeated disconnect tests passed, followed by the full live suite and the CPU contention test.

All 46 Linux native and release tests and 46 Windows VM tests passed. Nine relay tests passed in the Linux VM, including malformed, stale, wrong-seat and missed final frames. The original executable traces were unchanged.

## Windows native headless build

[Run 52912842162](https://github.com/yosef2222/alderstep/actions/runs/52912842162) passed on Linux and Windows for `90ccc92`. Windows Server 2022 with Blood 0.0.28 and Clang 19.1.5 ran 46 VM tests and 14 native tests. Both Windows executables matched their CSV fixtures. This resolves the native headless build question on a hosted machine with Visual C++ and the Windows SDK. The local Windows shell still lacks that toolchain. Desktop rendering runs on Linux.

An uncached clean Linux clone of that commit passed `bash tools/verify.sh` and all 15 scale stages. The 64-actor bot, TCP and frame modes each finished at 231/224. The recorded CSV in docs retains the earlier run.

## Per-node mesh controls

The Outpost scene shows three instances with two scales and three angles using a shared object. The v3 inspector and CLI saved matching files in both games and the bindings test checked canonical v2 and v1 output. The 48-test suite covers a quarter turn, pose bounds, preserving redo on failure and restoring mesh parameters after undo. Linux VM, native and release runs and the Windows VM passed.

## Headless scene inspection

[Both hosted jobs](https://github.com/yosef2222/alderstep/actions/runs/52913353994) passed the pose changes at `a54d33e`. The scene CLI now exports typed JSON snapshots and up to 240 transform steps. A separate Python reader checked all 241 states for the expected motion, clamping, escaped node name and pose. It verified that the first state matched a standalone snapshot and the file remained unchanged. Invalid batches, excessive lengths and a tick overflow produced no partial output. The workspace passed 50 tests each in Linux VM, native and optimized native runs and 50 Windows VM tests. Native CSV checks remained unchanged.

## Scene trace comparison

[Both jobs](https://github.com/yosef2222/alderstep/actions/runs/52913648181) passed for `9b0865c`. The generated offline viewer compares two 13-frame Outpost runs. Chromium located Scout's velocity change at tick 6 and the first position change at tick 7. The [browser checks](tools/scene-viewer-test.js) cover equal inputs, missing frames, malformed records, markup in names, consecutive ticks near the unsigned limit and reset during a read. The check supplies file text in memory because Chromium can dump the page before asynchronous disk reads complete. Both WebAssembly examples matched native output and the original fixtures. All 50 Linux native tests passed.

The default Chromium launcher on the hosted Ubuntu runner aborted during startup on `f9eaadf`. Selecting the installed Google Chrome binary explicitly passed [both jobs](https://github.com/yosef2222/alderstep/actions/runs/52915503495) at `4c19b06`.

## Windows desktop bridge

The [standalone C probe](tools/wgl-smoke.c) compiled under WSL with MinGW GCC 15 and ran locally on Windows with OpenGL 4.6, Intel Iris Xe driver 31.0.101.4502. Two hidden windows opened in sequence. Both passed depth, resize, key down and release, focus loss, mouse clicks, viewport replacement, pixel readback, timing, close and resource cleanup. The input messages went to the probe's own window. Physical controls remain untested.

After extracting shared OpenGL drawing, both Linux games and all three inspector scenes passed the portable checks under Xvfb. The Linux native and Windows VM suites passed 50 tests. The hosted Windows job now requests full native tests and runs the same game and editor scripts as Linux.

## Tarnwatch crossings

The simulation and renderer share the three deck positions and river width. A second rank removes duplicate spawn positions above 32 units. Tests cover six-unit clearance, all 64 spawns approaching each of three objectives, both travel directions on every deck and a team order reversal at tick 75. They check both corners of diagonal moves for unintended water crossings. Actor-to-actor overlap remains possible.

Windows Blood 0.0.28 passed `blood check` and all 54 VM tests. Optimized LLVM IR generation succeeded for both the rendered field and the scale driver. The existing Linux CSV was measured before the route change. Keep those timings separate from future traversal measurements.

## Linux verification from clean clones

At `68086cb`, a clean WSL2 checkout with `BLOOD_NO_VERDICT_CACHE=1` passed `python3 tools/check.py --native`, `bash tools/verify.sh`, `git diff --check` and all 15 [Tarnwatch measurements](docs/scale-bridges-linux.csv). The 54 workspace tests passed in VM, native and optimized native modes. The isolated engine passed 10 tests. Bot, TCP and frame modes agreed on the score at every scale. The 64-actor run finished at 203/236. The [report](docs/scale.md) retains the original map's results separately.

The [hosted Linux job](https://github.com/yosef2222/alderstep/actions/runs/52968940339) passed at this commit. The Windows native desktop step failed. Follow-up work is focused on Linux.

Two direct HTTPS clone attempts in WSL ended in connection resets. A fresh bare fetch from GitHub over HTTPS followed by `git clone --no-local` inside WSL yielded the same `68086cb`. This second checkout passed `git fsck --full`, the full uncached verification script and the additional [live contention test](tools/live_stress.py). The right seat recovered twice, resumed after a 60-tick stall and timed out after a later five-second pause at tick 858. The checkout remained clean.

## Bridge traffic

The previous reversal test required opponents to occupy the same point at tick 75. A regression reproduced zero separation. A first reservation pass prevented overlaps but stalled all eight actors in one opposing-column test. The final movement uses separate lanes, a turn before the entrance, staggered goals and adjacent passing on reversal. The [tests](examples/siege/traffic_tests.blood) check swept movement, stationary queues and both banks. All actors reached the far bank within 240 ticks at 2, 8, 16, 32 and 64 actors. The three-period replay uses 32 actors to stay within the VM instruction budget. The crossing test still uses all 64.

Blood 0.0.28 on WSL passed all 60 tests in VM, native and optimized native modes, the isolated 10 tests, both fixtures, browser, editor, live and replay checks and all 15 scale stages. The three 64-actor workloads agreed at 362/216.
