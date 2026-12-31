# What works, and how we know

Last updated for 0.4.0. Windows only: the Mac version was dropped. "Tested" means a check ran and passed. "Built" means the code is there and runs, but nobody has confirmed that part on a real computer.

| Area | State | Evidence |
|---|---|---|
| Replacing all 17 Windows pointers, static and animated | Tested | `tests/windows-system.ps1` on Windows build 26100: another process sees each new pointer at the right size and hotspot |
| Getting the pointers back after a crash | Tested | Same test: the app is killed without warning and the originals return |
| Install and uninstall on Windows | Tested | CI, silent install and uninstall |
| 5 anime cats (one drawn cat in five coat colors): walk, turn, sit, lie down, sleep, wake, swat on click (0.4.0) | Tested | Unit tests: the walk steps through its drawings, the cat turns to face its travel, rests, sleeps, wakes and swats. Art stays inside its box at every size and style. Coats recolor fur, not eyes |
| How the anime cats look and move | Reviewed by eye | Frame sheets and the web playground. Not yet judged on a real Windows desktop |
| 12 classic vector cats: walk, trot, run, clicks, scroll, hold, drag, idle play, sleep, wake | Tested | Unit tests for each reaction and the rest sequence |
| Classic vector characters: line art, cel shading, jointed legs, sprung tail, ears and head (0.3.0). The owner judged this look poor; they are kept under "Classic" | Reviewed by eye | Frame-by-frame sheets from `ace_tool film`, `acts` and `cast`, and the web playground. Not yet judged on a real Windows desktop |
| Planted paws don't slide | Tested | At most 0.17 px a frame at 30, 60 and 144 fps |
| Timing fast frames to the screen refresh (`DwmGetCompositionTimingInfo`; it only moves our own wake-up time) | Built | On the CI desktop the app held 64 frames a second, that display's rate. Smoothness on a real monitor not judged |
| Import and export: PNG, APNG, GIF, WebP, CUR, ANI, sprite sheets, packs. Import only: SVG, JPEG, BMP, ICO | Tested, except JPEG, BMP and ICO | Round-trip tests, plus 6,000 damaged files under a memory checker |
| Settings, profiles, favorites, collections, custom cursors | Tested | Unit tests, including damaged settings files |
| Every page of the interface | Tested for crashes | 5,200 random clicks and keys. Layout reviewed at 980 x 660 and 1180 x 760 |
| Tray menu, global shortcuts | Built | Not exercised by a person yet |
| Switching profile by app, excluded apps | Logic tested | Not tried with real apps |
| Pausing for full-screen apps, lock, sleep and wake, battery | Built | Not tried |
| Several monitors, mixed scaling, 4K and 8K, virtual desktops | Built | Not tried. No hardware here |
| Sounds | Built | Synthesized and checked for level. Nobody has listened to them |
| Windows on ARM | Builds | Ran under Wine on ARM, not on a real ARM PC |
| Windows 10 | Not tested | |

## Known gaps against the original brief

- **Anime cats.** Art exists for walking, sitting, lying down, sleeping and swatting only. There is no run (the walk is stretched), no standing idle, grooming, drag or scroll reaction, and only left and right facing. The five cats are one drawing in five colors, not five designs. The frames were generated with SpriteCook; check its license terms before selling the app.

- **Friends.** 7 of the 20 requested exist: puppy, corgi, Shiba Inu, fox, red panda, rabbit, hamster. They share the cats' movements. Still to draw: penguin, owl, butterfly, baby dragon, slime, ghost, robot, astronaut, dinosaur, phoenix, magical spirit, pixel knight, miniature wizard.
- **Studio.** It edits the normal pointer. The other 16 roles of a custom cursor come from a built-in set. Cropping is automatic trimming only, and rotation is in quarter turns.
- **Pointer reactions.** A Windows pointer image can't react to a click or hover. Click effects and characters do that instead.
- **Drag to organize** works for reordering favorites and collections, not for the main library.
- **Processor use.** Measured on the CI desktop: the cat asleep costs 0.7% and lying up to 2.0%, against a 0.5% idle target, and the main window open costs about 18.5% against 3%. Background use while the cat is active (2.4%) is within target. Details in `docs/PERFORMANCE.md`.
- **Signing.** Installers aren't signed, so Windows SmartScreen will warn.
- **Updates.** There's no updater.
