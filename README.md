# AceCursor

Cursors and desktop companions for Windows 10 and 11. An anime cat that walks after your pointer, swats when you click, then sits down and falls asleep, 33 cursor sets, 15 effects, and a studio for drawing your own.

![Home](docs/images/home.png)

- One small native app. No account, no ads, no network use.
- The real pointer is never slowed or smoothed. Only the decorations are animated.
- On Windows, your original pointers always come back, even after a crash.

**Read next:** [user guide](docs/USER_GUIDE.md), [what works and what doesn't yet](docs/STATUS.md), [measured performance](docs/PERFORMANCE.md), [pack format](docs/PACK_FORMAT.md), [developer guide](CLAUDE.md).

## Build

```
cmake -S . -B build
cmake --build build --config Release
```

Needs CMake 3.21 and Visual Studio 2022. Nothing else to install. To cross-compile from Linux: `pip install ziglang`, then `tools/cross-windows.sh x86_64`.

Every push builds the installers: open the run under Actions and look for Artifacts. To publish, create a release on GitHub with a new tag like `v0.4.0`. The build adds the installers to it a few minutes later.
