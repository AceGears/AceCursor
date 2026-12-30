# Measured performance

Numbers come from the app's own counters (`ACECURSOR_BENCH=1` prints one line a second). Processor use is a share of the whole machine.

**Windows**, GitHub runner, 4 virtual processors, no graphics card, 0.1.0:

| Situation | Processor | Private memory | Frames a second |
|---|---|---|---|
| Animated cursor set, no character | 0.00% | 2.8 MB | 10 checks |
| Cat asleep | 0 to 0.4% | 2.7 MB | 10 |
| Cat sitting or lying | 0.4 to 1.2% | 2.7 MB | 15 |
| Cat playing | 2.3 to 2.7% | 2.7 MB | 59 |
| Main window open, scene playing | 4.8 to 9.2% | 5.5 MB | 50 to 60 |

Working set was 12.6 MB in the background and 21.3 MB with the window open.

**macOS**, GitHub runner, window open: 3.4 to 14.1% across two runs, 61 MB. Not yet measured with the window closed.

| Target | Result |
|---|---|
| Idle below 0.5% | Met while asleep. Sitting peaks at 1.2% on this runner |
| Active below 3% | Met on Windows in the background. Not met with the main window open on either system |
| Memory below 100 MB | Met on both |
| 60 fps | Met on Windows |
| 90 to 144 fps | Selectable, not measured |
| Start in under 2 seconds | Not measured |
| Added pointer delay | None by design: the system draws the pointer, and no mouse hook is installed |

Drawing is on the processor, so graphics use is only the system compositing two small windows. `ace_tool bench x` times the artwork alone.
