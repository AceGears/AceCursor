# AceCursor developer guide

## Goal
A premium cursor manager and desktop companion for Windows 10 and 11. There is no Mac version. All artwork, sound, code and branding are original. CatCursor is a reference for behavior only.

## Rules that must not break
1. The user's normal pointer can always be restored: hotkey, tray, `--restore`, crash, uninstall.
2. Never delay, smooth or move the real pointer. No low-level mouse hooks. Smoothing applies to decorations only.
3. No injection, private APIs, admin rights, screen capture, network use, key logging or stored pointer positions.
4. No control without a working function, and no invented numbers. Metrics show "Measuring" until measured.
5. Imported files are hostile. Every decoder has limits and a fuzz test.
6. `docs/STATUS.md` is updated in the same commit as the feature. Say "Tested" only when a check ran.

## Layout
| Path | What it holds |
|---|---|
| `src/core/gfx` | plutovg helpers, color, surfaces |
| `src/core/rig`, `species` | The 3D skeleton drawn as vector art, and the 19 characters |
| `src/core/behavior` | State machine, gaits, steering, idle choice |
| `src/core/cursors` | 33 procedural cursor sets, 17 roles each |
| `src/core/effects`, `audio` | Particles and trails, synthesized sound |
| `src/core/codec` | Image, CUR, ANI, GIF, APNG, WebP and pack formats |
| `src/core/settings`, `app` | Saved state and profiles, and the controller. `Host` is the only door to the OS |
| `src/ui` | Immediate-mode toolkit, pages, studio |
| `src/win` | Overlay windows, input, tray, shortcuts, recovery |
| `src/web` | The engine compiled for the browser, for the playground page |
| `tests`, `tools` | Unit tests, Windows system test, screenshots, sprite export |

Core and UI never include an OS header.

## Why this stack
C++20 with a small software renderer, not Qt or a browser shell. The whole Windows app is about 2 MB and uses under 3 MB of private memory, and every page can be drawn and tested without a display. Settings are JSON, not SQLite: the data is a few kilobytes, read once and written whole with a backup.

## How characters work
- `Pose` is a flat list of floats, so any two poses blend. New fields must be floats.
- `Character::sample(action, time, ...)` is pure. Add an action there, give it a `duration`, then choose it in `chooseIdle` or `update`.
- Gaits advance by distance travelled, never by time. That is what keeps paws planted.
- One-sided actions belong in `oneSided` so they mirror toward the viewer.
- Legs are solved, not posed: a pose gives paw targets and `solveLeg` places the elbow, knee and hock.
- The tail, ears, head tilt and squash run through springs in `Character::update`, so they overshoot and settle. Don't spring the paws or body.
- Art style is anime cel animation on a real cat's proportions: dark line art, flat fills, one hard-edged shadow tone per form (`celLinear` and the head's radial stop), large eyes with a lash line and two highlights. No soft gradients. Keep markings to a few clean shapes.
- Motion should feel like a cat, not a cursor: gentle acceleration, arrival that eases out, turn rates a body could manage, steps that grow from nothing (`amp` in `gaitPose`), and quintic-eased blends between actions.
- A new animal is a `Species` entry: colors, pattern, ears, tail, proportions. A new body plan (bird, ghost) needs its own drawing function next to `drawCharacter`.
- Artwork must fit `Character::bounds`. A test checks it.

**Animation quality:** weight shifts before a move, eyes and ears lead the head, the tail follows late, nothing loops in lockstep, every action can be interrupted, eight headings look right, and it reads on both light and dark. Stills hide bad motion, so before committing look at `ace_tool film` (consecutive frames of a scripted pointer), `acts` (every action) and `cast` (every character on light and dark).

## How cursors work
On Windows, sets are written as `.cur` or `.ani` to the cache, loaded, and passed to `SetSystemCursor`. The registry is never touched, so `SPI_SETCURSORS` restores the user's own set. `cursors.active` marks that pointers are changed. The watchdog process and the next start both check it.

## Interface
Copy is plain, sentence case, American spelling. Buttons say what they do. Errors say what happened and what to do. Colors come from `Theme`. Everything clickable goes through `Ui::click` so Tab, Enter and focus rings work. Use `ui.live(rect, fps)` for a small moving area and `ui.animating` only for whole-window motion. Check pages at 980 x 660 and at 100%, 150% and 200%.

## Code style
C++20, 4 spaces, small functions, comments explain why. No exceptions across modules. No new dependency without a reason written here.

## Budgets
Asleep 0.5% processor, active 3%, background memory 100 MB, character drawing 2 ms at 1x. Results: `docs/PERFORMANCE.md`.

## Checks
```
cmake -S . -B build && cmake --build build -j
build/ace_tests                 # all tests; add a name to filter
build/ace_tool ui out/ui        # screenshot of every page
build/ace_tool sprites out/art  # sprite sheets: 14 actions, 8 directions, every character
build/ace_tool film out 0 1.5 6 32   # scenario 0-5, start s, every Nth frame, count [character] [scale]
build/ace_tool acts out 0 6 ; build/ace_tool cast out
tools/build-web.sh demo.wasm    # engine for src/web/index.html
build/ace_tool bench x          # drawing time
```
Before a release, also run the tests with `-fsanitize=address,undefined`. CI builds Windows x64 and ARM64, runs the unit tests there and under sanitizers on Linux, and runs `tests/windows-system.ps1` on a real desktop.

**By hand, on real computers, still to do:** two monitors with different scaling, moving between them, full-screen game, lock and unlock, sleep and wake, unplugging a monitor, permission prompts, a day of running, Windows 10, listening to every sound.

## Release
Update the version in `CMakeLists.txt`, `app.rc`, `windows.nsi` and the Privacy page. Create a GitHub release with the tag `vX.Y.Z`. CI builds and attaches the installers. Signing needs a Windows code-signing certificate, not set up yet.

## Roadmap
1. Hand testing above, and fixes.
2. Code signing.
3. The 13 missing friends, and distinct movement for each.
4. Studio: all 17 roles, free crop, any-angle rotation.
5. Character packs (pack format 2).
6. Lower processor use with the main window open.
