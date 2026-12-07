# Calcul — Agent Progress (short-term)

## Status
- Core library, Win32 + Direct2D UI, memory keys, scientific mode, system theme and app icon: done.
- 2026-12-06: Fixed core & UI bugs (scientific-notation corruption on `=`, cursor-aware `)` insertion, cursor navigation leaving result state, display width in scientific mode, dark-mode accent contrast, disabled key & mouse capture handling) and compacted the window layout from 528×518 DIP to 390×354 DIP (516×354 in scientific mode). `build.bat` builds cleanly and all CTest unit tests pass.
- 2026-12-07: App icon redrawn with a light palette (was near-black, hard to see on dark taskbars). Regenerated `calcul.ico` via `tools\make_icon.ps1`; `build.bat` and CTest pass.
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
