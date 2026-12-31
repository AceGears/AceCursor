# Measured performance

Numbers come from the app's own counters (`ACECURSOR_BENCH=1` prints one line a second). Processor use is a share of the whole machine.

**Windows** build 26100, GitHub runner, 4 virtual processors, no graphics card, 64 Hz virtual display, 0.3.0:

| Situation | Processor | Private memory | Frames a second |
|---|---|---|---|
| Animated cursor set, no character | 0.1 to 0.2% | 2.7 MB | 10 checks |
| Cat asleep | 0.7% once settled (up to 1.6% while settling) | 2.9 MB | 15, up to 47 while settling |
| Cat lying | 0.8 to 2.0% | 2.9 to 3.0 MB | 20 to 51 |
| Cat sitting, tail swishing | 2.1 to 2.4% | 2.9 MB | 64 |
| Main window open, scene playing | 18.5 to 18.8% | 5.9 MB | 64 |

Working set was 13.2 MB in the background and 21.8 MB with the window open. Drawing the cat took 1.2 to 1.5 ms a frame on this machine. Each row is 2 to 4 one-second samples from one run, so treat them as a rough guide.

**How processor use is measured.** Since 0.3.0 the figure is the larger of two measurements: the system's process counter, and the time the main loop spent awake. The system counter is sampled on the clock tick and read 0.00% for most of this run even at 64 frames a second, because the work is short bursts timed to the screen. The 0.2.0 figures (asleep 0 to 0.7%, sitting 1.2%, window open 9.3 to 11.3%) used that counter alone and were probably low. The awake time counts only the main thread and includes any moment it was held up, so it can read slightly high.

| Target | Result |
|---|---|
| Idle below 0.5% | Not met. Asleep is 0.7%, lying 0.8 to 2.0%. Met with a cursor set and no character |
| Active below 3% | Met in the background (2.4% at most). Not met with the main window open (18.5%) |
| Memory below 100 MB | Met |
| 60 fps | Met (64 on this display) |
| 90 to 144 fps | Selectable, not measured |
| Start in under 2 seconds | Not measured |
| Added pointer delay | None by design: the system draws the pointer, and no mouse hook is installed |

Drawing the 0.3.0 artwork alone, on the Linux build machine (`ace_tool bench x`): 0.84 ms mean and 1.8 ms worst at 1x, 1.28 ms mean at 1.5x, 1.72 ms mean at 2x. The budget is 2 ms at 1x.

Drawing is on the processor, so graphics use is only the system compositing two small windows. `ace_tool bench x` times the artwork alone.
