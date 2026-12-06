// Keypad definition: positions, labels and actions of the reference design.
#pragma once

#include <vector>

#include "calculator.h"
#include "ui_metrics.h"

namespace calcul::ui {

enum class KeyAction { Digit, Press, ClearHistory, Disabled };
enum class KeyStyle { Digit, Function, Operator, Equals };
enum class KeyIcon { None, Fork, Clock, Backspace };

struct KeyDef {
    KeyAction action;
    KeyStyle style;
    KeyIcon icon;
    const wchar_t* label;
    char digit;  // for KeyAction::Digit
    Key key;     // for KeyAction::Press
    float cx;
    float cy;
    float width;  // equals 2 * kKeyRadius except for the wide zero key
};

namespace detail {
inline constexpr float c0 = kKeyColumns[0];
inline constexpr float c1 = kKeyColumns[1];
inline constexpr float c2 = kKeyColumns[2];
inline constexpr float c3 = kKeyColumns[3];
inline constexpr float r0 = kKeyRows[0];
inline constexpr float r1 = kKeyRows[1];
inline constexpr float r2 = kKeyRows[2];
inline constexpr float r3 = kKeyRows[3];
inline constexpr float r4 = kKeyRows[4];
inline constexpr float r5 = kKeyRows[5];
inline constexpr float d = 2.0f * kKeyRadius;
}  // namespace detail

inline constexpr KeyDef kKeys[] = {
    // Row 1
    {KeyAction::Press, KeyStyle::Function, KeyIcon::None, L"C", 0, Key::Clear, detail::c0, detail::r0, detail::d},
    {KeyAction::Disabled, KeyStyle::Function, KeyIcon::Fork, L"", 0, Key::Clear, detail::c1, detail::r0, detail::d},
    {KeyAction::ClearHistory, KeyStyle::Function, KeyIcon::Clock, L"", 0, Key::Clear, detail::c2, detail::r0, detail::d},
    {KeyAction::Press, KeyStyle::Function, KeyIcon::Backspace, L"", 0, Key::Backspace, detail::c3, detail::r0, detail::d},
    // Row 2
    {KeyAction::Press, KeyStyle::Digit, KeyIcon::None, L"(", 0, Key::OpenParen, detail::c0, detail::r1, detail::d},
    {KeyAction::Press, KeyStyle::Digit, KeyIcon::None, L")", 0, Key::CloseParen, detail::c1, detail::r1, detail::d},
    {KeyAction::Press, KeyStyle::Digit, KeyIcon::None, L"%", 0, Key::Percent, detail::c2, detail::r1, detail::d},
    {KeyAction::Press, KeyStyle::Operator, KeyIcon::None, L"÷", 0, Key::Divide, detail::c3, detail::r1, detail::d},
    // Row 3
    {KeyAction::Digit, KeyStyle::Digit, KeyIcon::None, L"7", '7', Key::Clear, detail::c0, detail::r2, detail::d},
    {KeyAction::Digit, KeyStyle::Digit, KeyIcon::None, L"8", '8', Key::Clear, detail::c1, detail::r2, detail::d},
    {KeyAction::Digit, KeyStyle::Digit, KeyIcon::None, L"9", '9', Key::Clear, detail::c2, detail::r2, detail::d},
    {KeyAction::Press, KeyStyle::Operator, KeyIcon::None, L"×", 0, Key::Multiply, detail::c3, detail::r2, detail::d},
    // Row 4
    {KeyAction::Digit, KeyStyle::Digit, KeyIcon::None, L"4", '4', Key::Clear, detail::c0, detail::r3, detail::d},
    {KeyAction::Digit, KeyStyle::Digit, KeyIcon::None, L"5", '5', Key::Clear, detail::c1, detail::r3, detail::d},
    {KeyAction::Digit, KeyStyle::Digit, KeyIcon::None, L"6", '6', Key::Clear, detail::c2, detail::r3, detail::d},
    {KeyAction::Press, KeyStyle::Operator, KeyIcon::None, L"−", 0, Key::Subtract, detail::c3, detail::r3, detail::d},
    // Row 5
    {KeyAction::Digit, KeyStyle::Digit, KeyIcon::None, L"1", '1', Key::Clear, detail::c0, detail::r4, detail::d},
    {KeyAction::Digit, KeyStyle::Digit, KeyIcon::None, L"2", '2', Key::Clear, detail::c1, detail::r4, detail::d},
    {KeyAction::Digit, KeyStyle::Digit, KeyIcon::None, L"3", '3', Key::Clear, detail::c2, detail::r4, detail::d},
    {KeyAction::Press, KeyStyle::Operator, KeyIcon::None, L"+", 0, Key::Add, detail::c3, detail::r4, detail::d},
    // Row 6
    {KeyAction::Digit, KeyStyle::Digit, KeyIcon::None, L"0", '0', Key::Clear, (detail::c0 + detail::c1) / 2.0f, detail::r5, kKeyPillWidth},
    {KeyAction::Press, KeyStyle::Digit, KeyIcon::None, L".", 0, Key::Decimal, detail::c2, detail::r5, detail::d},
    {KeyAction::Press, KeyStyle::Equals, KeyIcon::None, L"=", 0, Key::Equals, detail::c3, detail::r5, detail::d},
};

inline constexpr int kKeyCount = static_cast<int>(sizeof(kKeys) / sizeof(kKeys[0]));

// Scientific mode (fx) adds three function columns to the right of the memory column.
// Both the memory column and the scientific columns use the keypad's four row positions,
// so the keypad itself never moves.
inline constexpr int kScientificColumns = 3;
inline constexpr float kScientificColumnPitch = 42.0f;

struct Panels {
    bool scientific = false;
};

// Memory column, aligned with the first four keypad rows.
inline constexpr KeyDef kMemoryKeys[] = {
    {KeyAction::Press, KeyStyle::Function, KeyIcon::None, L"MC", 0, Key::MemoryClear, kMemoryColumnX, 0.0f, detail::d},
    {KeyAction::Press, KeyStyle::Function, KeyIcon::None, L"MR", 0, Key::MemoryRecall, kMemoryColumnX, 0.0f, detail::d},
    {KeyAction::Press, KeyStyle::Function, KeyIcon::None, L"M+", 0, Key::MemoryAdd, kMemoryColumnX, 0.0f, detail::d},
    {KeyAction::Press, KeyStyle::Function, KeyIcon::None, L"M−", 0, Key::MemorySubtract, kMemoryColumnX, 0.0f, detail::d},
};

// Scientific keys, three per row, rows matching the keypad. Centre positions are set by layoutKeys().
inline constexpr KeyDef kScientificKeys[] = {
    {KeyAction::Press, KeyStyle::Function, KeyIcon::None, L"sin", 0, Key::Sine, 0.0f, 0.0f, detail::d},
    {KeyAction::Press, KeyStyle::Function, KeyIcon::None, L"cos", 0, Key::Cosine, 0.0f, 0.0f, detail::d},
    {KeyAction::Press, KeyStyle::Function, KeyIcon::None, L"tan", 0, Key::Tangent, 0.0f, 0.0f, detail::d},
    {KeyAction::Press, KeyStyle::Function, KeyIcon::None, L"π", 0, Key::Pi, 0.0f, 0.0f, detail::d},
    {KeyAction::Press, KeyStyle::Function, KeyIcon::None, L"ln", 0, Key::NaturalLog, 0.0f, 0.0f, detail::d},
    {KeyAction::Press, KeyStyle::Function, KeyIcon::None, L"log", 0, Key::Log10, 0.0f, 0.0f, detail::d},
    {KeyAction::Press, KeyStyle::Function, KeyIcon::None, L"x²", 0, Key::Square, 0.0f, 0.0f, detail::d},
    {KeyAction::Press, KeyStyle::Function, KeyIcon::None, L"√x", 0, Key::SquareRoot, 0.0f, 0.0f, detail::d},
    {KeyAction::Press, KeyStyle::Function, KeyIcon::None, L"1/x", 0, Key::Reciprocal, 0.0f, 0.0f, detail::d},
    {KeyAction::Press, KeyStyle::Function, KeyIcon::None, L"n!", 0, Key::Factorial, 0.0f, 0.0f, detail::d},
    {KeyAction::Press, KeyStyle::Function, KeyIcon::None, L"±", 0, Key::Negate, 0.0f, 0.0f, detail::d},
    {KeyAction::Press, KeyStyle::Function, KeyIcon::None, L"e", 0, Key::Euler, 0.0f, 0.0f, detail::d},
};

// Mode toggle buttons: 0 = scientific on/off (fx).
inline constexpr int kToggleCount = 1;

struct ToggleButton {
    float left;
    float top;
    float width;
    float height;
};

inline ToggleButton toggleButton(int index) noexcept {
    return ToggleButton{kToggleLeft + static_cast<float>(index) * (kToggleWidth + kToggleGap), kToggleTop, kToggleWidth,
                        kToggleHeight};
}

// Index of the toggle under the design point, or -1.
inline int toggleAt(float x, float y) noexcept {
    for (int i = 0; i < kToggleCount; ++i) {
        const ToggleButton t = toggleButton(i);
        if (x >= t.left && x <= t.left + t.width && y >= t.top && y <= t.top + t.height) return i;
    }
    return -1;
}

// Design size of the window for the current mode. Scientific mode widens the window to the right.
inline float designWidth(const Panels& p) noexcept {
    if (!p.scientific) return kWindowWidth;
    return kMemoryColumnX + kScientificColumnPitch * kScientificColumns + kKeyRadius + 10.0f;
}

inline float designHeight(const Panels&) noexcept {
    return kWindowHeight;
}

// All keys for the current mode, with final centre positions.
// Index order matches the array the app uses for hit testing and pressed-key state.
inline std::vector<KeyDef> layoutKeys(const Panels& p) {
    std::vector<KeyDef> keys;
    keys.reserve(kKeyCount + 16);
    for (const KeyDef& k : kKeys) keys.push_back(k);
    for (int i = 0; i < static_cast<int>(sizeof(kMemoryKeys) / sizeof(kMemoryKeys[0])); ++i) {
        KeyDef placed = kMemoryKeys[i];
        placed.cy = kKeyRows[i];
        keys.push_back(placed);
    }
    if (p.scientific) {
        for (int i = 0; i < static_cast<int>(sizeof(kScientificKeys) / sizeof(kScientificKeys[0])); ++i) {
            KeyDef placed = kScientificKeys[i];
            const int column = i % kScientificColumns;
            const int row = i / kScientificColumns;
            placed.cx = kMemoryColumnX + kScientificColumnPitch * static_cast<float>(column + 1);
            placed.cy = kKeyRows[row];
            keys.push_back(placed);
        }
    }
    return keys;
}

}  // namespace calcul::ui
