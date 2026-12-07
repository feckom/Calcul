# Calcul — Project Memory (long-term)

## Purpose
Android-style calculator for Windows 11 x64, written in modern C++20.

## Tech stack
- C++20, MSVC (found via `vswhere -latest`; verified 2026-12-03 with VS 2022 Build Tools, cl 19.44), CMake, Ninja.
- Core library `calcul_core` (static, no GUI dependencies) + unit tests `calcul_tests`.
- UI: native Win32 window (borderless popup) rendered with Direct2D + DirectWrite (Segoe UI). No third-party UI framework.

## Build / run
- `build.bat` (add `clean` to wipe `build` first): configures, builds Release, runs CTest.
- `run.bat` (add `rebuild` to force a build): starts `build\Calcul.exe`.
- CMake and Ninja need not be on the global PATH: `build.bat` checks for them after `vcvars64.bat`.
  The "'vswhere.exe' is not recognized" line printed by vcvars is harmless.
- Manual commands below need a VS developer prompt (`vcvars64.bat`).
- Configure: `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=cl`
- Build: `cmake --build build`
- Tests: `ctest --test-dir build --output-on-failure`

## Layout
- `src/core/`  `expression` (tokens + cursor, editing rules), `evaluator` (recursive descent),
  `history` (in-memory list), `calculator` (key handling facade). No UI includes.
- `src/ui/`    `app` (window, input, hit testing), `renderer` (D2D/DWrite drawing + history layout), `keypad` (key table), `format` (symbols, grouping, date headers), `ui_metrics` (geometry and colours measured from the reference screenshot).
- `tests/`     `test_core.cpp` — minimal CHECK-based harness, no third-party framework.
- No files are written at runtime. History is in memory only and is cleared when the app closes.

## Key decisions
- Expression = flat token vector (one token per char: digit, '.', operator, '%', '(', ')') + `cursor_`.
  Editing happens at the cursor; no prev/op/curr state.
- Implicit multiplication is inserted only where it is unambiguous: `(` after a number/`)`/`%`,
  and digits/`.` after `)`/`%`.
- Operator typed after an operator replaces it; unary minus is allowed at start, after `(` and after
  another operator. Typing a binary operator over a unary minus removes the minus first.
- Digit typed over a standalone `0` replaces it (Android behaviour).
- Percent follows Android: `a + b%` == a + a*b/100; standalone `b%` == b/100; `a*b%` == a*(b/100).
- Evaluation is non-throwing at API level: trailing operators are dropped and unclosed parentheses are
  closed for the live preview; an incomplete input yields `EvalStatus::Empty`.
- Numbers are formatted with `%.15g` (no locale issues, no trailing zeros).
- History: in-memory only (max 500 entries). Not persisted; cleared when the application closes.
- Tests run from CTest.

## Dependencies
- None third-party. Win32, Direct2D, DirectWrite, DWM (system libraries).


## UI design
- Target: pixel-faithful copy of `pic/maccalc.jpg` (local only, git-ignored) (macOS Calculator style). Geometry is in DIP
  (480 x 618 window = the 2x screenshot divided by 2). Colours and sizes were sampled from the image.
- Font: Segoe UI (SF Pro is not available on Windows, so glyph shapes differ slightly).
- History tape: right-aligned, grouped by calendar day ("Today" / "Wed Sep 13, 2023"), bottom anchored,
  scrollable with the wheel; click = insert result, Shift+click = load expression, right click = delete entry.
- Keypad: `C`, fork (disabled), clock (clear history, asks for confirmation), backspace; then ( ) % ÷, digits, × − +, 0 . =.
- Display: caret position comes from `IDWriteTextLayout::HitTestTextPosition`. Live preview is shown above
  the main value only when it differs from the displayed value; errors replace it in red.
- Window: standard overlapped window with native caption, minimise, maximise and close. Dark title bar (DWM immersive mode).
- Scaling: the design is drawn in fixed design units and scaled uniformly to the client area (centred, letterboxed). Minimum window size = design size at the current DPI (WM_GETMINMAXINFO). Mouse positions are mapped back with the same transform (`Renderer::toDesign`).
- fx button at the top-left of the display pane (`toggleAt`) toggles scientific mode. Scientific keys (sin cos tan π / ln log x² √x / 1/x n! ± e) form three columns to the right of the memory column, on the keypad's four top rows. The window widens (`designWidth(Panels)`, 390 -> 516 DIP; height 354 DIP); the keypad does not move.
- Memory keys (MC MR M+ M−) are always a column right of the keypad (`kMemoryColumnX`, 362 DIP).
- Unary functions (x², √x, ±, sin/cos/tan, ln, log, 1/x, n!) apply to the whole current value; the expression
  is replaced by the result. Invalid results are ignored. Trigonometry uses degrees. π and e are inserted
  at the cursor (implicit * after a number). Values with exponent notation are re-entered as plain decimals.
- M+/M− use the evaluated current value. The "M" marker shows when memory holds a value.
- Build defines `NOMINMAX` (windows.h min/max macros clash with std::max).

## Theme and icon
- Colours come from `ui::loadSystemTheme()`: app mode (`AppsUseLightTheme`) and the accent colour
  (`HKCU\Software\Microsoft\Windows\DWM\AccentColor`, stored ABGR). The app reloads them on
  `WM_SETTINGCHANGE` ("ImmersiveColorSet") and `WM_DWMCOLORIZATIONCOLORCHANGED`.
- Operator and equals keys use the accent colour; label colour on accent keys is chosen for contrast.
- Title bar follows the app mode via `DWMWA_USE_IMMERSIVE_DARK_MODE`.
- Icon: `src\ui\resources\calcul.ico`, generated by `tools\make_icon.ps1` (16–256 px PNG frames),
  embedded through `src\ui\resources\app.rc` (IDI_APP = 1) and set on the window class.
- Icon palette matches the app's dark theme (tile `#202020`, display `#2D2D2D`, digit keys `#3A3A3A`,
  operator keys and caret red `#E0453A`). Regenerate with
  `powershell -ExecutionPolicy Bypass -File tools\make_icon.ps1`, then rebuild. `app.rc` depends on `calcul.ico`
  (CMakeLists `OBJECT_DEPENDS`), so the exe rebuilds when the icon changes.
- `build.bat` finds vswhere via a subroutine with delayed expansion (the `(x86)` in its path broke parenthesised blocks);
  vcvars stderr is redirected because it prints a harmless vswhere error.
- `System.Drawing.Icon` cannot load the multi-size file (also true of the previous version); preview by extracting the 256 px PNG entry.
