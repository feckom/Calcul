# Calcul — Agent Progress (short-term)

## Status
- Core library, Win32 + Direct2D UI, memory keys, scientific mode, system theme and app icon: done.
- 2026-12-06: Fixed core & UI bugs (scientific-notation corruption on `=`, cursor-aware `)` insertion, cursor navigation leaving result state, display width in scientific mode, dark-mode accent contrast, disabled key & mouse capture handling) and compacted the window layout from 528×518 DIP to 390×354 DIP (516×354 in scientific mode). `build.bat` builds cleanly and all CTest unit tests pass.
- 2026-12-07: App icon redrawn with a light palette (was near-black, hard to see on dark taskbars). Regenerated `calcul.ico` via `tools\make_icon.ps1`; `build.bat` and CTest pass.
- Local Git repository initialized on 2026-12-03.
- 2026-12-07: Published to GitHub as public repo `feckom/Calcul` (remote `origin`, branch `master`, pushed without force). Commits and author e-mail in history were left unchanged on purpose.
- 2026-12-07: Added README.md, CHANGELOG.md, docs/ARCHITECTURE.md and docs/screenshots/main.png (captured from the real app). `publish-config.json` was absent, so defaults were used: visibility public, no license (all rights reserved), no screenshots of scientific mode.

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
3. Scientific-mode screenshot: the automated capture could not toggle `fx` (clicks did not register). Take it manually and save as `docs/screenshots/scientific.png`, then link it from README.md.
4. Decide a license (none chosen yet) and, if desired, add `publish-config.json`-style metadata topics to the repo (`gh repo edit feckom/Calcul --add-topic ...`).
5. Decide whether the author e-mail in history (`feckom@gmail.com`) should stay public; changing it requires a history rewrite and explicit approval.
