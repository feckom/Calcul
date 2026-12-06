// Geometry and colours of the reference design (maccalc.jpg, measured at 2x).
// All layout values are device-independent pixels (DIP): 1 DIP = 1 px at 96 DPI.
#pragma once

#include <cstdint>

namespace calcul::ui {

inline constexpr float kWindowWidth = 390.0f;
inline constexpr float kMemoryColumnX = 362.0f;  // memory keys column, right of the keypad
inline constexpr float kWindowHeight = 354.0f;

inline constexpr float kDividerX = 164.0f;
inline constexpr float kDividerWidth = 1.0f;

// History (left pane)
inline constexpr float kHistoryRight = 154.0f;      // right edge of the text column
inline constexpr float kHistoryTextWidth = 144.0f;  // maximum width before wrapping
inline constexpr float kLineHeight = 17.0f;         // uniform line pitch in the tape
inline constexpr float kBottomPadding = 8.0f;       // gap between last result and window bottom
inline constexpr float kWheelStep = 34.0f;          // pixels per wheel notch

// Display (right pane)
inline constexpr float kDisplayRightMargin = 12.0f;
inline constexpr float kDisplayBottom = 88.0f;      // baseline area of the main value
inline constexpr float kPreviewBottom = 56.0f;      // secondary line (live preview / error)
inline constexpr float kCaretWidth = 1.5f;

// Mode toggle buttons (top-left of the display pane)
inline constexpr float kToggleTop = 8.0f;
inline constexpr float kToggleHeight = 20.0f;
inline constexpr float kToggleWidth = 34.0f;
inline constexpr float kToggleGap = 6.0f;
inline constexpr float kToggleLeft = 174.0f;

// Keypad
inline constexpr float kKeyRadius = 18.0f;
inline constexpr float kKeyPillWidth = 78.0f;
inline constexpr float kKeyColumns[4] = {194.0f, 236.0f, 278.0f, 320.0f};
inline constexpr float kKeyRows[6] = {116.0f, 158.0f, 200.0f, 242.0f, 284.0f, 326.0f};


// Font sizes (DIP)
inline constexpr float kDisplayFontSize = 21.0f;
inline constexpr float kKeyFontSize = 17.0f;
inline constexpr float kTapeFontSize = 12.5f;
inline constexpr float kHeaderFontSize = 11.0f;
inline constexpr float kPreviewFontSize = 13.0f;

}  // namespace calcul::ui
