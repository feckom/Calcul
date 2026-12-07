# Calcul

An Android-style calculator for Windows 11 (x64), written in modern C++20 with a native Win32 window
rendered through Direct2D and DirectWrite. There are no third-party UI frameworks or runtime dependencies.

![Calcul main window](docs/screenshots/main.png)

## Features

- Expression entry with a cursor: insert and edit anywhere in the expression, with live preview of the result.
- Parentheses, percent (Android semantics), `+ − × ÷`, and implicit multiplication where it is unambiguous.
- Scrollable history tape grouped by day. Click inserts a result, Shift+click loads an expression,
  right click deletes an entry, and the clock button clears history after confirmation.
- Memory keys: `MC`, `MR`, `M+`, `M−`, with an `M` marker while memory holds a value.
- Scientific mode (`fx` button): `sin cos tan`, `ln log`, `x²`, `√x`, `1/x`, `n!`, `±`, `π`, `e`. Trigonometry uses degrees.
- Keyboard input (digits, operators, Enter, Backspace, Delete, Escape, arrow/Home/End keys).
- Follows the Windows light/dark app mode and the accent colour; the window resizes and scales uniformly.
- Icon generated from `tools/make_icon.ps1`.

## Technologies

| Area        | Technology                                               |
|-------------|----------------------------------------------------------|
| Language    | C++20                                                    |
| Compiler    | MSVC (Visual Studio 2022 Build Tools or newer)           |
| Build       | CMake (≥ 3.20) with Ninja                                |
| UI          | Win32 window, Direct2D, DirectWrite, DWM                 |
| Tests       | Minimal CHECK-based harness, run through CTest           |

## Architecture

```
src/core/   calcul_core (static library, no GUI dependencies)
  expression   token vector + cursor, editing rules
  evaluator    recursive-descent parser and evaluation
  history      in-memory history (max 500 entries)
  calculator   key handling facade used by the UI

src/ui/     Calcul.exe (Windows only)
  app          window, input, hit testing
  renderer     Direct2D / DirectWrite drawing and history layout
  keypad       key table
  format       symbols, digit grouping, date headers
  theme        system colours and dark/light mode
  ui_metrics   geometry and colours

tests/      test_core.cpp (unit tests for calcul_core)
tools/      make_icon.ps1 (regenerates the application icon)
```

More detail is in [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## Installation

Requirements:

- Windows 10/11, x64
- Visual Studio 2022 (or newer) with the "Desktop development with C++" workload.
  CMake and Ninja that ship with Visual Studio are picked up automatically.

No installer is provided; build from source as described below.

## Build and run

From the repository root:

```bat
build.bat            :: configure, build Release, run unit tests
build.bat clean      :: remove the build directory first
run.bat              :: start build\Calcul.exe (builds it first if missing)
run.bat rebuild      :: force a rebuild before starting
```

Manual equivalent (from a Developer Command Prompt):

```bat
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=cl
cmake --build build
ctest --test-dir build --output-on-failure
build\Calcul.exe
```

To build only the core library and tests on a non-Windows platform, configure with
`-DCALCUL_BUILD_UI=OFF`.

## Configuration

Calcul has no configuration file and writes no files at runtime. The theme is read from the Windows
settings (`AppsUseLightTheme` and the DWM accent colour), and history lives in memory only.

## Usage examples

- Type `12+3.5*2` and press `=`: the tape shows `12.5 × 2 = 25`.
- Type `200*15%`: percent is applied to the left operand (Android behaviour), giving `30`.
- Press `fx`, enter `30`, then press `sin`: the result is `0.5` (degrees).
- Press `M+` after calculating a value to store it in memory; `MR` recalls it.
- Click a history entry to insert its result at the cursor; Shift+click to load the full expression.

## Screenshots

Main window (basic mode):

![Calcul main window](docs/screenshots/main.png)

Scientific mode is not yet shown: the automated capture could not toggle it. See the limitations below.

## Known limitations

- Segoe UI is used instead of SF Pro (macOS), so text metrics differ slightly from the reference design.
- The fork, clock and backspace icons are line-drawn approximations.
- History is not persisted; it is cleared when the application closes.
- The scientific layout has not been verified visually.
- Windows only for the UI (`Calcul.exe`); the core library is portable.

## Documentation

- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md): module layout and key design decisions.
- [CHANGELOG.md](CHANGELOG.md): notable changes per version.

## License

No license has been chosen yet. All rights are reserved by the copyright holder; the source is
published for viewing only, and no permission to use, copy, modify or distribute it is granted.
