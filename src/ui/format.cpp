#include "format.h"

#include <algorithm>
#include <cstdio>
#include <ctime>

namespace calcul::ui {
namespace {

constexpr wchar_t kMinus[] = L"−";
constexpr wchar_t kTimes[] = L"×";
constexpr wchar_t kDivide[] = L"÷";

std::wstring widen(const std::string& s) {
    return std::wstring(s.begin(), s.end());  // all produced text is ASCII
}

// "1234567.25" -> "1,234,567.25"
std::string groupDigits(const std::string& number) {
    const std::size_t dot = number.find('.');
    const std::string integer = number.substr(0, dot);
    const std::string fraction = dot == std::string::npos ? std::string() : number.substr(dot);

    std::string grouped;
    std::size_t count = 0;
    for (auto it = integer.rbegin(); it != integer.rend(); ++it) {
        if (count != 0 && count % 3 == 0) grouped.push_back(',');
        grouped.push_back(*it);
        ++count;
    }
    std::reverse(grouped.begin(), grouped.end());
    return grouped + fraction;
}

bool isNumberChar(char c) {
    return (c >= '0' && c <= '9') || c == '.';
}

}  // namespace

FormattedText formatExpressionForHistory(const std::string& compact) {
    FormattedText out;
    bool expectOperand = true;  // at start, after an operator or after '('
    std::size_t i = 0;
    while (i < compact.size()) {
        const char c = compact[i];
        if (isNumberChar(c)) {
            std::size_t j = i;
            while (j < compact.size() && isNumberChar(compact[j])) ++j;
            out.text += widen(groupDigits(compact.substr(i, j - i)));
            expectOperand = false;
            i = j;
            continue;
        }
        if (c == '+' || c == '-' || c == '*' || c == '/') {
            if (expectOperand) {
                // Unary sign: attached to the following operand.
                if (c == '-') out.text += kMinus;
                else if (c == '*') out.text += kTimes;
                else if (c == '/') out.text += kDivide;
                else out.text += L"+";
            } else {
                out.text += L' ';
                const std::size_t at = out.text.size();
                switch (c) {
                    case '+': out.text += L'+'; break;
                    case '-': out.text += kMinus; break;
                    case '*': out.text += kTimes; break;
                    default: out.text += kDivide; break;
                }
                out.operators.push_back(TextRange{at, 1});
                out.text += L' ';
            }
            expectOperand = true;
            ++i;
            continue;
        }
        if (c == '(') {
            out.text += L'(';
            expectOperand = true;
        } else if (c == ')') {
            out.text += L')';
            expectOperand = false;
        } else if (c == '%') {
            out.text += L'%';
            expectOperand = false;
        }
        ++i;
    }
    return out;
}

std::wstring formatResultNumber(const std::string& number) {
    if (number.find('e') != std::string::npos) return widen(number);  // exponent form: keep as is
    if (!number.empty() && number[0] == '-') {
        return std::wstring(kMinus) + widen(groupDigits(number.substr(1)));
    }
    return widen(groupDigits(number));
}

std::wstring formatDisplayExpression(const std::string& compact) {
    std::wstring out;
    out.reserve(compact.size());
    for (char c : compact) {
        switch (c) {
            case '*': out += kTimes; break;
            case '/': out += kDivide; break;
            case '-': out += kMinus; break;
            default: out += static_cast<wchar_t>(c); break;
        }
    }
    return out;
}

std::string dayKey(std::int64_t unixSeconds) {
    const std::time_t t = static_cast<std::time_t>(unixSeconds);
    std::tm local{};
    if (localtime_s(&local, &t) != 0) return {};
    char buf[16];
    std::snprintf(buf, sizeof buf, "%04d-%02d-%02d", local.tm_year + 1900, local.tm_mon + 1, local.tm_mday);
    return buf;
}

std::wstring headerDateText(std::int64_t unixSeconds) {
    const std::time_t t = static_cast<std::time_t>(unixSeconds);
    std::tm local{};
    if (localtime_s(&local, &t) != 0) return {};
    char buf[64];
    std::strftime(buf, sizeof buf, "%a %b %#d, %Y", &local);  // %#d: no leading zero (MSVC)
    return widen(buf);
}

}  // namespace calcul::ui
