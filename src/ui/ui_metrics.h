// Geometry and colours of the reference design (maccalc.jpg, measured at 2x).
// All layout values are device-independent pixels (DIP): 1 DIP = 1 px at 96 DPI.
#pragma once

#include <cstdint>

namespace calcul::ui {

inline constexpr float kWindowWidth = 528.0f;
inline constexpr float kMemoryColumnX = 495.0f;  // memory keys column, right of the keypad
inline constexpr float kWindowHeight = 518.0f;

inline constexpr float kDividerX = 240.0f;
inline constexpr float kDividerWidth = 1.0f;

// History (left pane)
inline constexpr float kHistoryRight = 223.5f;      // right edge of the text column
inline constexpr float kHistoryTextWidth = 200.0f;  // maximum width before wrapping
inline constexpr float kLineHeight = 20.5f;         // uniform line pitch in the tape
inline constexpr float kBottomPadding = 9.25f;      // gap between last result and window bottom
inline constexpr float kWheelStep = 40.0f;          // pixels per wheel notch

// Display (right pane)
inline constexpr float kDisplayRight = 462.5f;
inline constexpr float kDisplayBottom = 168.0f;     // baseline area of the main value
inline constexpr float kPreviewBottom = 136.0f;     // secondary line (live preview / error)
inline constexpr float kCaretWidth = 1.5f;

// Mode toggle buttons (top-left of the display pane)
inline constexpr float kToggleTop = 12.0f;
inline constexpr float kToggleHeight = 24.0f;
inline constexpr float kToggleWidth = 40.0f;
inline constexpr float kToggleGap = 6.0f;
inline constexpr float kToggleLeft = 252.0f;

// Keypad
inline constexpr float kKeyRadius = 23.0f;
inline constexpr float kKeyPillWidth = 100.0f;
inline constexpr float kKeyColumns[4] = {279.0f, 333.0f, 387.0f, 441.0f};
inline constexpr float kKeyRows[6] = {208.0f, 262.0f, 316.0f, 370.0f, 424.0f, 478.0f};


// Font sizes (DIP)
inline constexpr float kDisplayFontSize = 22.0f;
inline constexpr float kKeyFontSize = 21.0f;
inline constexpr float kTapeFontSize = 14.0f;
inline constexpr float kHeaderFontSize = 12.0f;
inline constexpr float kPreviewFontSize = 14.0f;

}  // namespace calcul::ui
