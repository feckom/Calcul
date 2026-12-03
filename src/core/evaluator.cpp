#include "evaluator.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace calcul {
namespace {

struct ParseError {
    std::string message;
    bool incomplete;  // input ended early; not shown as an error
};

// Result of a (possibly percent-suffixed) operand.
struct Operand {
    double value = 0.0;
    bool isPercent = false;  // exactly one '%' applied to a primary: raw% of the left side
    double raw = 0.0;        // the primary value before the percent
};

class Parser {
public:
    explicit Parser(const std::vector<Token>& tokens) : tokens_(tokens) {}

    Operand parseAdditive() {
        Operand left = parseMultiplicative();
        while (const Token* t = peek()) {
            if (t->kind != TokenKind::Operator || (t->ch != '+' && t->ch != '-')) break;
            char op = t->ch;
            ++pos_;
            Operand right = parseMultiplicative();
            // "a + b%" == a + a*b/100 (Android semantics)
            double rhs = right.isPercent ? left.value * right.raw / 100.0 : right.value;
            left = Operand{op == '+' ? left.value + rhs : left.value - rhs, false, 0.0};
        }
        return left;
    }

    [[nodiscard]] bool atEnd() const noexcept { return pos_ >= tokens_.size(); }

private:
    const Token* peek() const noexcept {
        return pos_ < tokens_.size() ? &tokens_[pos_] : nullptr;
    }

    Operand parseMultiplicative() {
        Operand left = parseUnary();
        while (const Token* t = peek()) {
            if (t->kind != TokenKind::Operator || (t->ch != '*' && t->ch != '/')) break;
            char op = t->ch;
            ++pos_;
            Operand right = parseUnary();
            if (op == '/') {
                if (right.value == 0.0) throw ParseError{"Cannot divide by zero", false};
                left.value /= right.value;
            } else {
                left.value *= right.value;
            }
            left.isPercent = false;
        }
        return left;
    }

    Operand parseUnary() {
        if (const Token* t = peek(); t && t->kind == TokenKind::Operator && t->ch == '-') {
            ++pos_;
            Operand o = parseUnary();
            o.value = -o.value;
            o.raw = -o.raw;
            return o;
        }
        return parsePostfix();
    }

    Operand parsePostfix() {
        Operand o;
        o.value = parsePrimary();
        double base = o.value;
        int percents = 0;
        while (const Token* t = peek()) {
            if (t->kind != TokenKind::Percent) break;
            ++pos_;
            ++percents;
            o.value /= 100.0;
        }
        if (percents == 1) {
            o.isPercent = true;
            o.raw = base;
        }
        return o;
    }

    double parsePrimary() {
        const Token* t = peek();
        if (!t) throw ParseError{"Incomplete", true};
        if (t->kind == TokenKind::LParen) {
            ++pos_;
            if (const Token* n = peek(); n && n->kind == TokenKind::RParen) {
                throw ParseError{"Incomplete", true};  // "()" is not a value yet
            }
            Operand inner = parseAdditive();
            const Token* close = peek();
            if (!close || close->kind != TokenKind::RParen) throw ParseError{"Syntax error", false};
            ++pos_;
            return inner.value;
        }
        if (t->kind == TokenKind::Digit || t->kind == TokenKind::Decimal) {
            std::string num;
            while (const Token* d = peek()) {
                if (d->kind != TokenKind::Digit && d->kind != TokenKind::Decimal) break;
                num.push_back(d->ch);
                ++pos_;
            }
            if (num == ".") throw ParseError{"Syntax error", false};
            return std::strtod(num.c_str(), nullptr);
        }
        if (t->kind == TokenKind::Operator || t->kind == TokenKind::RParen) {
            throw ParseError{"Incomplete", true};
        }
        throw ParseError{"Syntax error", false};
    }

    const std::vector<Token>& tokens_;
    std::size_t pos_ = 0;
};

// Removes trailing operators and closes unmatched parentheses.
std::vector<Token> normalise(const std::vector<Token>& input) {
    std::vector<Token> work = input;
    while (!work.empty() && work.back().kind == TokenKind::Operator) work.pop_back();
    int open = 0;
    for (const Token& t : work) {
        if (t.kind == TokenKind::LParen) ++open;
        else if (t.kind == TokenKind::RParen && open > 0) --open;
    }
    for (; open > 0; --open) work.push_back(Token{TokenKind::RParen, ')'});
    return work;
}

}  // namespace

EvalResult evaluate(const std::vector<Token>& tokens) {
    EvalResult result;
    std::vector<Token> work = normalise(tokens);
    if (work.empty()) return result;  // Empty

    try {
        Parser parser(work);
        Operand value = parser.parseAdditive();
        if (!parser.atEnd()) {
            result.status = EvalStatus::Error;
            result.error = "Syntax error";
            return result;
        }
        if (!std::isfinite(value.value)) {
            result.status = EvalStatus::Error;
            result.error = "Overflow";
            return result;
        }
        result.status = EvalStatus::Ok;
        result.value = value.value;
    } catch (const ParseError& e) {
        if (e.incomplete) return EvalResult{};  // Empty
        result.status = EvalStatus::Error;
        result.error = e.message;
    }
    return result;
}

std::string formatNumber(double value) {
    if (value == 0.0) return "0";  // also normalises -0
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.15g", value);
    return buf;
}

}  // namespace calcul
