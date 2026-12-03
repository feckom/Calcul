// Calculator facade: applies key presses to the expression, evaluates the live
// preview and records "=" results in the in-memory history.
#pragma once

#include <cstddef>
#include <string>

#include "evaluator.h"
#include "expression.h"
#include "history.h"

namespace calcul {

enum class Key {
    Decimal,
    Add,
    Subtract,
    Multiply,
    Divide,
    Percent,
    OpenParen,
    CloseParen,
    Equals,
    Backspace,
    Delete,
    Clear,
    Left,
    Right,
    Home,
    End,
    // Memory (M+ / M- add or subtract the current value, MR recalls, MC clears).
    MemoryClear,
    MemoryRecall,
    MemoryAdd,
    MemorySubtract,
    // Unary operations applied to the whole current value.
    Square,
    SquareRoot,
    Negate,
    // Scientific functions (trigonometry uses degrees).
    Sine,
    Cosine,
    Tangent,
    NaturalLog,
    Log10,
    Reciprocal,
    Factorial,
    // Constants are inserted at the cursor.
    Pi,
    Euler,
};

class Calculator {
public:
    // Digits are passed separately so that keyboard and keypad share one entry point.
    void pressDigit(char digit);
    void press(Key key);

    // Inserts a result (or any text) at the cursor, e.g. when a history item's result is picked.
    void insertText(const std::string& text);
    // Replaces the expression with a history entry's expression for further editing.
    void loadExpression(const std::string& text);

    [[nodiscard]] const Expression& expression() const noexcept { return expr_; }
    [[nodiscard]] EvalResult preview() const { return evaluate(expr_.tokens()); }
    [[nodiscard]] const History& history() const noexcept { return history_; }
    void clearHistory() { history_.clear(); }
    void removeHistoryEntry(std::size_t index) { history_.remove(index); }

    [[nodiscard]] bool hasMemory() const noexcept { return hasMemory_; }

private:
    void equals();
    void replaceValue(double (*fn)(double));
    void memoryAdjust(double sign);
    void insertConstant(double value);
    void leaveResultState() { showingResult_ = false; }

    Expression expr_;
    History history_;
    bool showingResult_ = false;  // expression currently holds a "=" result
    double memory_ = 0.0;
    bool hasMemory_ = false;
};

}  // namespace calcul
