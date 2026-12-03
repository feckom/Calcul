# Calcul — Agent Progress (short-term)

## Status
- Core library, Win32 + Direct2D UI, memory keys, scientific mode, system theme and app icon: done.
- 2026-12-03: `build.bat clean` builds and CTest passes; `run.bat` starts a responding window.
- Local Git repository initialized on 2026-12-03 (no remote).

## Known limitations
- SF Pro is not available on Windows; text metrics differ slightly from the reference.
- Icons (fork, clock, backspace) are line-drawn approximations.
- History is in memory only (by design).
- The scientific layout has not been checked visually.
- `pic/maccalc.jpg` is a local reference image and is not committed.

## Ordered next steps
1. Manual check by the user: keyboard and keypad input, history click / Shift-click / right-click,
   clear history confirmation, memory keys, fx (scientific) toggle, resizing, light/dark theme.
2. Optional: refine icons and font weight against the reference.
