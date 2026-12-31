# Measured performance

Numbers come from the app's own counters (`ACECURSOR_BENCH=1` prints one line a second). Processor use is a share of the whole machine.

**Windows** build 26100, GitHub runner, 4 virtual processors, no graphics card, 64 Hz virtual display, 0.4.0 with the default anime cat (Mikan):

| Situation | Processor | Private memory | Frames a second |
|---|---|---|---|
| Animated cursor set, no character | 0.1 to 0.2% | 3.3 MB | 10 checks |
| Cat asleep | 0.1% | 4.7 MB | 4 |
| Cat lying | 0.2 to 0.8% | 4.7 to 4.8 MB | 16 |
| Cat sitting | 0.2 to 0.4% | 4.8 MB | 16 |
| Main window open, scene playing | 5.8 to 6.1% | 9.5 MB | 16 to 22 |

Working set was 15.8 MB in the background and 25.9 MB with the window open. Copying a held drawing to the overlay took about 0.2 ms. Each row is 2 to 4 one-second samples from one run, so treat them as a rough guide. The cat walking was not sampled in this run.

The drawn cat is far cheaper than the classic vector cats, which measured 0.7% asleep and 2.1 to 2.4% sitting in 0.3.0: a drawing is scaled once and then copied, and it only changes about 12 times a second.

**How processor use is measured.** Since 0.3.0 the figure is the larger of two measurements: the system's process counter, and the time the main loop spent awake. The system counter is sampled on the clock tick and read 0.00% for most of this run even at 64 frames a second, because the work is short bursts timed to the screen. The 0.2.0 figures (asleep 0 to 0.7%, sitting 1.2%, window open 9.3 to 11.3%) used that counter alone and were probably low. The awake time counts only the main thread and includes any moment it was held up, so it can read slightly high.

| Target | Result |
|---|---|
| Idle below 0.5% | Met asleep (0.1%) and sitting (0.2 to 0.4%). Lying peaked at 0.8% in one sample |
| Active below 3% | Not measured for walking in 0.4.0. Not met with the main window open (about 6%) |
| Memory below 100 MB | Met |
| 60 fps | Travel and turning run at the display rate. The drawings themselves change about 12 times a second, as in drawn animation |
| 90 to 144 fps | Selectable, not measured |
| Start in under 2 seconds | Not measured |
| Added pointer delay | None by design: the system draws the pointer, and no mouse hook is installed |

Drawing alone, on the Linux build machine (`ace_tool bench x`), at 1x: a drawn cat takes 0.14 ms for a new drawing and 0.02 ms for a held one. A classic vector cat takes 0.84 ms on average and 1.8 ms at worst. The budget is 2 ms.

Drawing is on the processor, so graphics use is only the system compositing two small windows. `ace_tool bench x` times the artwork alone.
