# Measured performance

Numbers come from the app's own counters (`ACECURSOR_BENCH=1` prints one line a second). Processor use is a share of the whole machine.

**Windows** build 26100, GitHub runner, 4 virtual processors, no graphics card, 0.2.0:

| Situation | Processor | Private memory | Frames a second |
|---|---|---|---|
| Animated cursor set, no character | 0.00% | 2.8 MB | 10 checks |
| Cat asleep | 0 to 0.7% | 2.2 MB | 12 to 40 |
| Cat lying, tail still | 0.8% | 2.2 MB | 22 to 26 |
| Cat sitting, tail swishing | 1.2% | 2.2 MB | 59 |
| Cat playing | 1.6% | 2.3 MB | 59 |
| Main window open, scene playing | 9.3 to 11.3% | 5.8 MB | 59 |

Working set was 12.4 MB in the background and 21.5 MB with the window open. Drawing the cat took 0.7 to 1.1 ms a frame.

| Target | Result |
|---|---|
| Idle below 0.5% | Met only part of the time asleep (0 to 0.7%). Sitting is 1.2% |
| Active below 3% | Met in the background. Not met with the main window open |
| Memory below 100 MB | Met |
| 60 fps | Met |
| 90 to 144 fps | Selectable, not measured |
| Start in under 2 seconds | Not measured |
| Added pointer delay | None by design: the system draws the pointer, and no mouse hook is installed |

Drawing the 0.3.0 artwork alone, on the Linux build machine (`ace_tool bench x`): 0.84 ms mean and 1.8 ms worst at 1x, 1.28 ms mean at 1.5x, 1.72 ms mean at 2x. The budget is 2 ms at 1x.

Drawing is on the processor, so graphics use is only the system compositing two small windows. `ace_tool bench x` times the artwork alone.
