#include <cstdio>
#include <iostream>
#include <string>

#include "calculator.h"
#include "evaluator.h"
#include "expression.h"
#include "history.h"

using namespace calcul;

namespace {

int g_failures = 0;

#define CHECK(cond)                                                                   \
    do {                                                                              \
        if (!(cond)) {                                                                \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK failed: " #cond "\n"; \
            ++g_failures;                                                             \
        }                                                                             \
    } while (0)

#define CHECK_STR(actual, expected)                                                        \
    do {                                                                                   \
        std::string a_ = (actual);                                                         \
        std::string e_ = (expected);                                                       \
        if (a_ != e_) {                                                                    \
            std::cerr << __FILE__ << ":" << __LINE__ << ": expected [" << e_ << "] got [" \
                      << a_ << "]\n";                                                     \
            ++g_failures;                                                                  \
        }                                                                                  \
    } while (0)

// Evaluates a compact expression string and returns "ERR"/"" or the formatted value.
std::string evalText(const std::string& text) {
    Expression e;
    e.setText(text);
    EvalResult r = evaluate(e.tokens());
    if (r.status == EvalStatus::Empty) return "";
    if (r.status == EvalStatus::Error) return "ERR:" + r.error;
    return formatNumber(r.value);
}

void testExpressionEditing() {
    Expression e;
    e.insertDigit('1');
    e.insertDigit('2');
    e.insertOperator('+');
    e.insertDigit('3');
    CHECK_STR(e.text(), "12+3");
    CHECK(e.cursor() == 4);

    // Insert in the middle of the expression.
    e.setCursor(1);
    e.insertDigit('9');
    CHECK_STR(e.text(), "192+3");
    CHECK(e.cursor() == 2);

    // Operator typed right after an existing operator replaces it.
    e.setCursor(4);  // after '+'
    e.insertOperator('*');
    CHECK_STR(e.text(), "192*3");
    CHECK(e.cursor() == 4);

    // Backspace / Delete around the cursor.
    CHECK(e.backspace());  // removes '*'
    CHECK_STR(e.text(), "1923");
    CHECK(e.erase());      // removes '3' after cursor
    CHECK_STR(e.text(), "192");

    // Leading zero is replaced by the typed digit.
    Expression z;
    z.insertDigit('0');
    z.insertDigit('5');
    CHECK_STR(z.text(), "5");

    // Only one decimal point per number.
    Expression d;
    d.insertDigit('1');
    d.insertDecimal();
    d.insertDecimal();
    d.insertDigit('5');
    CHECK_STR(d.text(), "1.5");

    // Decimal after an operator gets a leading zero.
    Expression d2;
    d2.insertDigit('2');
    d2.insertOperator('*');
    d2.insertDecimal();
    CHECK_STR(d2.text(), "2*0.");

    // Switching between + and - replaces the operator, in both directions.
    Expression sw;
    sw.insertDigit('5');
    sw.insertOperator('+');
    sw.insertOperator('-');
    CHECK_STR(sw.text(), "5-");
    sw.insertOperator('+');
    CHECK_STR(sw.text(), "5+");

    // Unary minus is allowed at the start and after operators.
    Expression n;
    n.insertOperator('-');
    n.insertDigit('4');
    n.insertOperator('*');
    n.insertOperator('-');
    n.insertDigit('2');
    CHECK_STR(n.text(), "-4*-2");

    // Parentheses: closing requires an open one and an operand.
    Expression p;
    p.insertCloseParen();
    CHECK_STR(p.text(), "");
    p.insertOpenParen();
    p.insertDigit('3');
    p.insertCloseParen();
    CHECK_STR(p.text(), "(3)");

    // Empty backspace is a no-op.
    Expression empty;
    CHECK(!empty.backspace());
    CHECK(!empty.erase());
}

void testEvaluation() {
    CHECK_STR(evalText("2+3*4"), "14");
    CHECK_STR(evalText("(2+3)*4"), "20");
    CHECK_STR(evalText("10/4"), "2.5");
    CHECK_STR(evalText("-3*2"), "-6");
    CHECK_STR(evalText("5*-2"), "-10");
    CHECK_STR(evalText("0.1+0.2"), "0.3");
    CHECK_STR(evalText("2*(3+4"), "14");       // unclosed parenthesis is closed implicitly
    CHECK_STR(evalText("5+"), "5");           // trailing operator ignored
    CHECK_STR(evalText("5*-"), "5");
    CHECK_STR(evalText("("), "");             // incomplete -> nothing to show
    CHECK_STR(evalText("2+(3*"), "5");        // "2+(3" with implicit ")"
    CHECK_STR(evalText(""), "");
    CHECK_STR(evalText("1/0"), "ERR:Cannot divide by zero");
    CHECK_STR(evalText("50%"), "0.5");
    CHECK_STR(evalText("200+10%"), "220");    // Android: a + a*b/100
    CHECK_STR(evalText("200-10%"), "180");
    CHECK_STR(evalText("200*10%"), "20");     // percent inside a product is plain /100
    CHECK_STR(evalText("(2+3)%"), "0.05");
    CHECK_STR(evalText("2%*3"), "0.06");
    CHECK_STR(evalText(std::string(400, '9')), "ERR:Overflow");  // 10^400 literal -> inf
    CHECK_STR(formatNumber(1.0 / 3.0), "0.333333333333333");
    CHECK_STR(formatNumber(-0.0), "0");
    CHECK_STR(formatNumber(1e20), "1e+20");
}

void testCalculatorFlow() {
    Calculator c;  // no persistence
    c.pressDigit('1');
    c.pressDigit('2');
    c.press(Key::Add);
    c.pressDigit('3');
    CHECK_STR(c.expression().text(), "12+3");
    CHECK_STR(c.preview().status == EvalStatus::Ok ? formatNumber(c.preview().value) : "?", "15");

    c.press(Key::Equals);
    CHECK_STR(c.expression().text(), "15");
    CHECK(c.history().entries().size() == 1);
    CHECK_STR(c.history().entries()[0].expression, "12+3");
    CHECK_STR(c.history().entries()[0].result, "15");

    // A digit after "=" starts a new calculation.
    c.pressDigit('7');
    CHECK_STR(c.expression().text(), "7");

    // An operator after "=" continues with the result.
    c.press(Key::Equals);
    c.press(Key::Multiply);
    c.pressDigit('2');
    CHECK_STR(c.expression().text(), "7*2");

    // Errors keep the expression for editing and record nothing.
    Calculator e;
    e.pressDigit('1');
    e.press(Key::Divide);
    e.pressDigit('0');
    e.press(Key::Equals);
    CHECK_STR(e.expression().text(), "1/0");
    CHECK(e.history().empty());

    // Loading a history expression and inserting a result at the cursor.
    Calculator h;
    h.loadExpression("2*3");
    h.press(Key::Home);
    h.press(Key::Right);
    h.press(Key::Right);
    h.insertText("10");
    CHECK_STR(h.expression().text(), "2*103");
}

void testMemoryAndUnary() {
    // Square and square root replace the value; negative roots are a no-op.
    Calculator c;
    c.pressDigit('7');
    c.press(Key::Square);
    CHECK_STR(c.expression().text(), "49");
    c.press(Key::SquareRoot);
    CHECK_STR(c.expression().text(), "7");
    c.press(Key::Negate);
    CHECK_STR(c.expression().text(), "-7");
    c.press(Key::SquareRoot);
    CHECK_STR(c.expression().text(), "-7");
    c.press(Key::Negate);
    CHECK_STR(c.expression().text(), "7");

    // Memory: M+ and M- accumulate, MR inserts, MC clears.
    Calculator m;
    CHECK(!m.hasMemory());
    m.pressDigit('5');
    m.press(Key::MemoryAdd);
    CHECK(m.hasMemory());
    m.press(Key::Clear);
    m.pressDigit('2');
    m.press(Key::MemorySubtract);
    m.press(Key::Clear);
    m.press(Key::MemoryRecall);
    CHECK_STR(m.expression().text(), "3");
    m.press(Key::MemoryClear);
    CHECK(!m.hasMemory());
    m.press(Key::Clear);
    m.press(Key::MemoryRecall);
    CHECK_STR(m.expression().text(), "");

    // Scientific functions (degrees for trigonometry).
    Calculator s;
    s.pressDigit('3');
    s.press(Key::Sine);  // sin(3°)... replaces the value
    CHECK(s.expression().text() != "3");
    Calculator t;
    t.pressDigit('3');
    t.pressDigit('0');
    t.press(Key::Sine);
    CHECK_STR(t.expression().text(), "0.5");
    t.press(Key::Clear);
    t.pressDigit('1');
    t.pressDigit('8');
    t.pressDigit('0');
    t.press(Key::Sine);
    CHECK_STR(t.expression().text(), "0");
    t.press(Key::Clear);
    t.pressDigit('5');
    t.press(Key::Factorial);
    CHECK_STR(t.expression().text(), "120");
    t.press(Key::Clear);
    t.pressDigit('1');
    t.pressDigit('0');
    t.press(Key::Log10);
    CHECK_STR(t.expression().text(), "1");
    t.press(Key::Clear);
    t.pressDigit('4');
    t.press(Key::Reciprocal);
    CHECK_STR(t.expression().text(), "0.25");
    t.press(Key::Clear);
    t.press(Key::Factorial);  // 0 cannot be a factorial of a negative: empty stays empty
    CHECK_STR(t.expression().text(), "");
    t.pressDigit('2');
    t.press(Key::Pi);
    CHECK_STR(t.expression().text(), "2*3.14159265358979");

    // MR after "=" replaces the result; the expression text is not appended to it.
    Calculator r;
    r.pressDigit('2');
    r.press(Key::MemoryAdd);  // memory = 2
    r.press(Key::Clear);
    r.pressDigit('4');
    r.press(Key::Multiply);
    r.pressDigit('2');
    r.press(Key::Equals);     // 8
    r.press(Key::MemoryRecall);
    CHECK_STR(r.expression().text(), "2");
}

void testBugFixes() {
    // 1. Small results that formatNumber() prints in scientific notation (1e-05)
    //    must not be corrupted into "1-05" on Equals.
    Calculator small;
    small.loadExpression("1/100000");
    small.press(Key::Equals);
    CHECK_STR(small.expression().text(), "0.00001");

    // Very large results (>= 1e15) must not be corrupted into "1+16" on Equals.
    Calculator large;
    large.loadExpression("100000000*100000000");
    large.press(Key::Equals);
    CHECK_STR(large.expression().text(), "100000000*100000000");

    // 2. Closing paren cannot be inserted before a matching '(' when cursor is moved left.
    Expression paren;
    paren.setText("1+(2");
    paren.setCursor(1);  // right after '1', before '('
    paren.insertCloseParen();
    CHECK_STR(paren.text(), "1+(2");

    // 3. Moving the cursor after "=" leaves result state so typing edits instead of wiping.
    Calculator cur;
    cur.loadExpression("2+3");
    cur.press(Key::Equals);
    CHECK_STR(cur.expression().text(), "5");
    cur.press(Key::Left);
    cur.pressDigit('1');
    CHECK_STR(cur.expression().text(), "15");
}

}  // namespace

int main() {
    testExpressionEditing();
    testEvaluation();
    testCalculatorFlow();
    testMemoryAndUnary();
    testBugFixes();

    if (g_failures == 0) {
        std::cout << "All calcul core tests passed.\n";
        return 0;
    }
    std::cerr << g_failures << " check(s) failed.\n";
    return 1;
}
