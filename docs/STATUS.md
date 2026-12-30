# What works, and how we know

Last updated for 0.1.0. "Tested" means a check ran and passed. "Built" means the code is there and runs, but nobody has confirmed that part on a real computer.

| Area | State | Evidence |
|---|---|---|
| Replacing all 17 Windows pointers, static and animated | Tested | `tests/windows-system.ps1` on Windows build 26100: another process sees each new pointer at the right size and hotspot |
| Getting the pointers back after a crash | Tested | Same test: the app is killed without warning and the originals return |
| Install and uninstall on Windows | Tested | CI, silent install and uninstall |
| 12 cats: walk, trot, run, clicks, scroll, hold, drag, idle play, sleep, wake | Tested | Unit tests for each reaction and the rest sequence. Artwork reviewed by eye |
| Planted paws don't slide | Tested | At most 0.27 px a frame at 30, 60 and 144 fps |
| Import and export: PNG, APNG, GIF, WebP, CUR, ANI, sprite sheets, packs. Import only: SVG, JPEG, BMP, ICO | Tested, except JPEG, BMP and ICO | Round-trip tests, plus 6,000 damaged files under a memory checker |
| Settings, profiles, favorites, collections, custom cursors | Tested | Unit tests, including damaged settings files |
| Every page of the interface | Tested for crashes | 5,200 random clicks and keys. Layout reviewed at 980 x 660 and 1180 x 760 |
| macOS app | Runs | Builds as a universal app, passes the unit tests, starts, and shows the character over the desktop on a CI Mac |
| Tray and menu bar menus, global shortcuts | Built | Not exercised by a person yet |
| Switching profile by app, excluded apps | Logic tested | Not tried with real apps |
| Pausing for full-screen apps, lock, sleep and wake, battery | Built | Not tried |
| Several monitors, mixed scaling, 4K and 8K, virtual desktops | Built | Not tried. No hardware here |
| Sounds | Built | Synthesized and checked for level. Nobody has listened to them |
| macOS: artwork beside the pointer in Static and Animated modes | Built | Not seen on a Mac yet |
| Windows on ARM | Builds | Ran under Wine on ARM, not on a real ARM PC |
| Windows 10 | Not tested | |

## Known gaps against the original brief

- **macOS pointer images.** Apple offers no supported way to replace them in other apps. AceCursor doesn't use private APIs.
- **Friends.** 7 of the 20 requested exist: puppy, corgi, Shiba Inu, fox, red panda, rabbit, hamster. They share the cats' movements. Still to draw: penguin, owl, butterfly, baby dragon, slime, ghost, robot, astronaut, dinosaur, phoenix, magical spirit, pixel knight, miniature wizard.
- **Studio.** It edits the normal pointer. The other 16 roles of a custom cursor come from a built-in set. Cropping is automatic trimming only, and rotation is in quarter turns.
- **Pointer reactions.** A Windows pointer image can't react to a click or hover. Click effects and characters do that instead.
- **Drag to organize** works for reordering favorites and collections, not for the main library.
- **Signing.** Installers aren't signed, so Windows SmartScreen and macOS Gatekeeper will warn.
- **Updates.** There's no updater.
