// Expression evaluator (recursive descent over the token sequence).
#pragma once

#include <string>
#include <vector>

#include "expression.h"

namespace calcul {

enum class EvalStatus {
    Empty,  // nothing to show (empty, incomplete or only operators)
    Ok,     // value is valid
    Error,  // error message is set (division by zero, syntax, overflow)
};

struct EvalResult {
    EvalStatus status = EvalStatus::Empty;
    double value = 0.0;
    std::string error;
};

// Evaluates a live preview / "=" result. Trailing operators are ignored and unclosed
// parentheses are closed implicitly, so incomplete input never throws.
// Percent follows Android: "a + b%" means a + a*b/100; standalone "b%" means b/100.
[[nodiscard]] EvalResult evaluate(const std::vector<Token>& tokens);

// Formats a value with up to 15 significant digits, no trailing zeros.
[[nodiscard]] std::string formatNumber(double value);

}  // namespace calcul
