// Expression model: a flat token sequence with an insertion cursor.
// Pure C++20, no GUI dependencies.
#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace calcul {

enum class TokenKind { Digit, Decimal, Operator, Percent, LParen, RParen };

struct Token {
    TokenKind kind;
    char ch;  // '0'..'9', '.', '+', '-', '*', '/', '%', '(', ')'

    bool operator==(const Token&) const = default;
};

class Expression {
public:
    // Editing at the cursor. Each call applies Android-like normalisation.
    void insertDigit(char digit);
    void insertDecimal();
    void insertOperator(char op);  // one of + - * /
    void insertPercent();
    void insertOpenParen();
    void insertCloseParen();

    // Removing. Return false when nothing was removed.
    bool backspace();  // removes the token before the cursor
    bool erase();      // removes the token after the cursor

    void moveLeft();
    void moveRight();
    void moveHome();
    void moveEnd();
    void setCursor(std::size_t pos);

    void clear();
    // Replaces the whole expression (cursor goes to the end). Unknown chars and spaces are ignored.
    void setText(const std::string& text);
    // Inserts raw text at the cursor (same char filtering as setText).
    void insertText(const std::string& text);

    [[nodiscard]] std::string text() const;  // compact form, e.g. "(12+3)*4%"
    [[nodiscard]] const std::vector<Token>& tokens() const noexcept { return tokens_; }
    [[nodiscard]] std::size_t cursor() const noexcept { return cursor_; }
    [[nodiscard]] bool empty() const noexcept { return tokens_.empty(); }

private:
    void insertAtCursor(Token t);
    void insertImplicitMultiplyIfNeeded(bool afterNumberToo);
    [[nodiscard]] const Token* before() const noexcept;
    [[nodiscard]] bool isUnaryMinusAt(std::size_t index) const noexcept;
    [[nodiscard]] bool endsOperand() const noexcept;  // number, ')' or '%' before cursor

    std::vector<Token> tokens_;
    std::size_t cursor_ = 0;
};

}  // namespace calcul
