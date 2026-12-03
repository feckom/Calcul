#include "calculator.h"

#include <cmath>
#include <cstdio>

namespace calcul {

namespace {

constexpr double kPi = 3.14159265358979323846;

// Text that can be re-entered into the expression: plain decimal, never exponent notation.
// Returns false for values that cannot be shown (infinite, NaN or too large).
bool toEnterableText(double value, std::string& out) {
    if (!std::isfinite(value) || std::fabs(value) >= 1e15) return false;
    if (std::fabs(value) < 1e-12) value = 0.0;  // cancels floating-point noise such as sin(180°)
    out = formatNumber(value);
    if (out.find('e') != std::string::npos) {
        char buf[64];
        std::snprintf(buf, sizeof buf, "%.15f", value);
        out = buf;
        while (out.back() == '0') out.pop_back();
        if (out.back() == '.') out.pop_back();
    }
    return true;
}

double degreesToRadians(double degrees) {
    return degrees * kPi / 180.0;
}

double snapZero(double value) {
    return std::fabs(value) < 1e-12 ? 0.0 : value;
}

double factorial(double x) {
    if (x < 0.0 || x > 170.0 || x != std::floor(x)) return std::nan("");
    double result = 1.0;
    for (int i = 2; i <= static_cast<int>(x); ++i) result *= i;
    return result;
}

}  // namespace

void Calculator::pressDigit(char digit) {
    if (showingResult_) {  // a new number replaces the displayed result
        expr_.clear();
        leaveResultState();
    }
    expr_.insertDigit(digit);
}

void Calculator::press(Key key) {
    // Keys that start a new calculation when a result is shown.
    bool startsNew = key == Key::Decimal || key == Key::OpenParen;
    if (showingResult_ && startsNew) {
        expr_.clear();
        leaveResultState();
    }
    switch (key) {
        case Key::Decimal: expr_.insertDecimal(); break;
        case Key::Add: expr_.insertOperator('+'); leaveResultState(); break;
        case Key::Subtract: expr_.insertOperator('-'); leaveResultState(); break;
        case Key::Multiply: expr_.insertOperator('*'); leaveResultState(); break;
        case Key::Divide: expr_.insertOperator('/'); leaveResultState(); break;
        case Key::Percent: expr_.insertPercent(); leaveResultState(); break;
        case Key::OpenParen: expr_.insertOpenParen(); break;
        case Key::CloseParen: expr_.insertCloseParen(); leaveResultState(); break;
        case Key::Equals: equals(); break;
        case Key::Backspace: expr_.backspace(); leaveResultState(); break;
        case Key::Delete: expr_.erase(); leaveResultState(); break;
        case Key::Clear: expr_.clear(); leaveResultState(); break;
        case Key::Left: expr_.moveLeft(); break;
        case Key::Right: expr_.moveRight(); break;
        case Key::Home: expr_.moveHome(); break;
        case Key::End: expr_.moveEnd(); break;
        case Key::MemoryClear: hasMemory_ = false; memory_ = 0.0; break;
        case Key::MemoryRecall:
            if (hasMemory_) insertConstant(memory_);
            break;
        case Key::MemoryAdd: memoryAdjust(1.0); break;
        case Key::MemorySubtract: memoryAdjust(-1.0); break;
        case Key::Square: replaceValue([](double x) { return x * x; }); break;
        case Key::SquareRoot: replaceValue([](double x) { return std::sqrt(x); }); break;
        case Key::Negate: replaceValue([](double x) { return x == 0.0 ? 0.0 : -x; }); break;
        case Key::Sine: replaceValue([](double x) { return snapZero(std::sin(degreesToRadians(x))); }); break;
        case Key::Cosine: replaceValue([](double x) { return snapZero(std::cos(degreesToRadians(x))); }); break;
        case Key::Tangent: replaceValue([](double x) { return snapZero(std::tan(degreesToRadians(x))); }); break;
        case Key::NaturalLog: replaceValue([](double x) { return std::log(x); }); break;
        case Key::Log10: replaceValue([](double x) { return std::log10(x); }); break;
        case Key::Reciprocal: replaceValue([](double x) { return 1.0 / x; }); break;
        case Key::Factorial: replaceValue(factorial); break;
        case Key::Pi: insertConstant(kPi); break;
        case Key::Euler: insertConstant(std::exp(1.0)); break;
    }
}

// Replaces the whole expression with fn(value). No-op when the value is invalid (e.g. sqrt of a negative).
void Calculator::replaceValue(double (*fn)(double)) {
    EvalResult r = evaluate(expr_.tokens());
    if (r.status != EvalStatus::Ok) return;
    const double value = fn(r.value);
    std::string text;
    if (!toEnterableText(value, text)) return;
    expr_.setText(text);
    showingResult_ = true;
}

// Inserts a constant or memory value at the cursor. After a result it starts a new expression;
// after an operand it multiplies implicitly (2π -> 2*3.14...).
void Calculator::insertConstant(double value) {
    std::string text;
    if (!toEnterableText(value, text)) return;
    if (showingResult_) {
        expr_.clear();
        leaveResultState();
    }
    const auto& tokens = expr_.tokens();
    const std::size_t cursor = expr_.cursor();
    if (cursor > 0) {
        const TokenKind kind = tokens[cursor - 1].kind;
        if (kind == TokenKind::Digit || kind == TokenKind::Decimal || kind == TokenKind::RParen ||
            kind == TokenKind::Percent) {
            expr_.insertOperator('*');
        }
    }
    expr_.insertText(text);
}

void Calculator::memoryAdjust(double sign) {
    EvalResult r = evaluate(expr_.tokens());
    if (r.status != EvalStatus::Ok) return;
    memory_ += sign * r.value;
    hasMemory_ = true;
}

void Calculator::equals() {
    if (showingResult_) return;  // already "=" – do not record twice
    EvalResult r = evaluate(expr_.tokens());
    if (r.status != EvalStatus::Ok) return;  // error or incomplete: keep editing

    bool isCalculation = false;
    for (const Token& t : expr_.tokens()) {
        if (t.kind == TokenKind::Operator || t.kind == TokenKind::Percent || t.kind == TokenKind::LParen) {
            isCalculation = true;
            break;
        }
    }
    std::string resultText = formatNumber(r.value);
    if (isCalculation) {
        history_.add(HistoryEntry{expr_.text(), resultText, currentUnixTime()});
    }
    expr_.setText(resultText);
    showingResult_ = true;
}

void Calculator::insertText(const std::string& text) {
    leaveResultState();
    expr_.insertText(text);
}

void Calculator::loadExpression(const std::string& text) {
    expr_.setText(text);
    leaveResultState();
}

}  // namespace calcul
