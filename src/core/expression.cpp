#include "expression.h"

#include <optional>

namespace calcul {
namespace {

bool isNumberPart(const Token& t) noexcept {
    return t.kind == TokenKind::Digit || t.kind == TokenKind::Decimal;
}

bool isBinaryOp(char c) noexcept {
    return c == '+' || c == '-' || c == '*' || c == '/';
}

std::optional<Token> tokenFromChar(char c) {
    if (c >= '0' && c <= '9') return Token{TokenKind::Digit, c};
    if (c == '.') return Token{TokenKind::Decimal, c};
    if (isBinaryOp(c)) return Token{TokenKind::Operator, c};
    if (c == '%') return Token{TokenKind::Percent, c};
    if (c == '(') return Token{TokenKind::LParen, c};
    if (c == ')') return Token{TokenKind::RParen, c};
    return std::nullopt;
}

}  // namespace

const Token* Expression::before() const noexcept {
    return cursor_ > 0 ? &tokens_[cursor_ - 1] : nullptr;
}

bool Expression::endsOperand() const noexcept {
    const Token* p = before();
    return p && (isNumberPart(*p) || p->kind == TokenKind::RParen || p->kind == TokenKind::Percent);
}

bool Expression::isUnaryMinusAt(std::size_t index) const noexcept {
    if (index >= tokens_.size()) return false;
    const Token& t = tokens_[index];
    if (t.kind != TokenKind::Operator || t.ch != '-') return false;
    if (index == 0) return true;
    const Token& prev = tokens_[index - 1];
    return prev.kind == TokenKind::Operator || prev.kind == TokenKind::LParen;
}

void Expression::insertAtCursor(Token t) {
    tokens_.insert(tokens_.begin() + static_cast<std::ptrdiff_t>(cursor_), t);
    ++cursor_;
}

void Expression::insertImplicitMultiplyIfNeeded(bool afterNumberToo) {
    const Token* p = before();
    if (!p) return;
    bool closing = p->kind == TokenKind::RParen || p->kind == TokenKind::Percent;
    if (closing || (afterNumberToo && isNumberPart(*p))) insertAtCursor(Token{TokenKind::Operator, '*'});
}

void Expression::insertDigit(char digit) {
    if (digit < '0' || digit > '9') return;
    insertImplicitMultiplyIfNeeded(false);
    // Leading zero: typing a digit over a standalone zero replaces it (Android behaviour).
    const Token* p = before();
    if (p && p->kind == TokenKind::Digit && p->ch == '0') {
        bool standalone = cursor_ == 1 || !isNumberPart(tokens_[cursor_ - 2]);
        bool followedByNumber = cursor_ < tokens_.size() && isNumberPart(tokens_[cursor_]);
        if (standalone && !followedByNumber) {
            tokens_[cursor_ - 1].ch = digit;
            return;
        }
    }
    insertAtCursor(Token{TokenKind::Digit, digit});
}

void Expression::insertDecimal() {
    // Only one decimal point per number: scan the number run around the cursor.
    std::size_t lo = cursor_;
    while (lo > 0 && isNumberPart(tokens_[lo - 1])) --lo;
    std::size_t hi = cursor_;
    while (hi < tokens_.size() && isNumberPart(tokens_[hi])) ++hi;
    for (std::size_t i = lo; i < hi; ++i) {
        if (tokens_[i].kind == TokenKind::Decimal) return;
    }
    insertImplicitMultiplyIfNeeded(false);
    if (!before() || !isNumberPart(*before())) insertAtCursor(Token{TokenKind::Digit, '0'});
    insertAtCursor(Token{TokenKind::Decimal, '.'});
}

void Expression::insertOperator(char op) {
    if (!isBinaryOp(op)) return;
    const Token* p = before();

    if (!p || p->kind == TokenKind::LParen) {
        // Only a leading minus (unary) makes sense here.
        if (op == '-') insertAtCursor(Token{TokenKind::Operator, '-'});
        return;
    }
    if (p->kind == TokenKind::Operator) {
        if (p->ch == '-' && isUnaryMinusAt(cursor_ - 1)) {
            if (op == '-') return;  // already negated
            // Drop the unary minus and retry with the new operator.
            tokens_.erase(tokens_.begin() + static_cast<std::ptrdiff_t>(cursor_ - 1));
            --cursor_;
            insertOperator(op);
            return;
        }
        // "-" after "*" or "/" is a unary minus (5*-2); after "+" or "-" it replaces the operator.
        if (op == '-' && (p->ch == '*' || p->ch == '/')) {
            insertAtCursor(Token{TokenKind::Operator, '-'});
            return;
        }
        tokens_[cursor_ - 1] = Token{TokenKind::Operator, op};  // replace previous operator
        return;
    }
    insertAtCursor(Token{TokenKind::Operator, op});
}

void Expression::insertPercent() {
    if (endsOperand()) insertAtCursor(Token{TokenKind::Percent, '%'});
}

void Expression::insertOpenParen() {
    insertImplicitMultiplyIfNeeded(true);
    insertAtCursor(Token{TokenKind::LParen, '('});
}

void Expression::insertCloseParen() {
    int open = 0;
    for (std::size_t i = 0; i < cursor_; ++i) {
        if (tokens_[i].kind == TokenKind::LParen) ++open;
        else if (tokens_[i].kind == TokenKind::RParen && open > 0) --open;
    }
    if (open <= 0 || !endsOperand()) return;
    insertAtCursor(Token{TokenKind::RParen, ')'});
}

bool Expression::backspace() {
    if (cursor_ == 0) return false;
    tokens_.erase(tokens_.begin() + static_cast<std::ptrdiff_t>(cursor_ - 1));
    --cursor_;
    return true;
}

bool Expression::erase() {
    if (cursor_ >= tokens_.size()) return false;
    tokens_.erase(tokens_.begin() + static_cast<std::ptrdiff_t>(cursor_));
    return true;
}

void Expression::moveLeft() {
    if (cursor_ > 0) --cursor_;
}

void Expression::moveRight() {
    if (cursor_ < tokens_.size()) ++cursor_;
}

void Expression::moveHome() {
    cursor_ = 0;
}

void Expression::moveEnd() {
    cursor_ = tokens_.size();
}

void Expression::setCursor(std::size_t pos) {
    cursor_ = pos > tokens_.size() ? tokens_.size() : pos;
}

void Expression::clear() {
    tokens_.clear();
    cursor_ = 0;
}

void Expression::setText(const std::string& text) {
    clear();
    insertText(text);
}

void Expression::insertText(const std::string& text) {
    for (char c : text) {
        if (auto t = tokenFromChar(c)) insertAtCursor(*t);
    }
}

std::string Expression::text() const {
    std::string out;
    out.reserve(tokens_.size());
    for (const Token& t : tokens_) out.push_back(t.ch);
    return out;
}

}  // namespace calcul
