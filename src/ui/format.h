// Text formatting for the UI: symbols, thousands separators and date headers.
// Pure functions, no Win32 or Direct2D dependencies.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace calcul::ui {

struct TextRange {
    std::size_t start;
    std::size_t length;
};

struct FormattedText {
    std::wstring text;
    std::vector<TextRange> operators;  // binary operator characters (drawn in accent colour)
};

// Compact expression ("56+89", "-4*(2-1)%") -> spaced, grouped text ("56 + 89", "−4 × (2 − 1)%").
FormattedText formatExpressionForHistory(const std::string& compact);

// Result value ("-15000", "0.5") -> "−15,000", "0.5".
std::wstring formatResultNumber(const std::string& number);

// Compact expression -> one display character per token, so caret indices stay exact.
std::wstring formatDisplayExpression(const std::string& compact);

// Local calendar day as "YYYY-MM-DD" (used to group history entries).
std::string dayKey(std::int64_t unixSeconds);

// "Wed Sep 13, 2023" for a Unix timestamp, in local time.
std::wstring headerDateText(std::int64_t unixSeconds);

}  // namespace calcul::ui
