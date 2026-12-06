#include "renderer.h"

#include <algorithm>
#include <string>

#include "evaluator.h"
#include "format.h"
#include "history.h"
#include "ui_metrics.h"

using Microsoft::WRL::ComPtr;

namespace calcul::ui {
namespace {

constexpr wchar_t kFontFamily[] = L"Segoe UI";

D2D1_COLOR_F rgb(std::uint32_t c) {
    return D2D1::ColorF(c);
}

D2D1_POINT_2F pt(float x, float y) {
    return D2D1::Point2F(x, y);
}

std::wstring widen(const std::string& s) {
    return std::wstring(s.begin(), s.end());
}

}  // namespace

void Renderer::reloadTheme() {
    theme_ = loadSystemTheme();
    brushes_.clear();  // brushes are rebuilt with the new colours on the next frame
}

bool Renderer::initialize(HWND hwnd) {
    theme_ = loadSystemTheme();
    if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, d2d_.GetAddressOf()))) return false;

    IUnknown* factory = nullptr;
    if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), &factory))) return false;
    dwrite_.Attach(static_cast<IDWriteFactory*>(factory));

    if (!createFormats()) return false;
    return createTarget(hwnd);
}

bool Renderer::createFormats() {
    // Tape text uses a uniform line pitch so that rows match the reference spacing.
    auto make = [this](float size, DWRITE_FONT_WEIGHT weight, ComPtr<IDWriteTextFormat>& out, float pitch) {
        if (FAILED(dwrite_->CreateTextFormat(kFontFamily, nullptr, weight, DWRITE_FONT_STYLE_NORMAL,
                                             DWRITE_FONT_STRETCH_NORMAL, size, L"en-us", out.GetAddressOf()))) {
            return false;
        }
        if (pitch > 0.0f) {
            ComPtr<IDWriteTextFormat1> f1;
            if (FAILED(out.As(&f1))) return false;
            f1->SetLineSpacing(DWRITE_LINE_SPACING_METHOD_UNIFORM, pitch, pitch * 0.73f);
        }
        return true;
    };

    return make(kDisplayFontSize, DWRITE_FONT_WEIGHT_NORMAL, fmtDisplay_, 0.0f) &&
           make(kKeyFontSize, DWRITE_FONT_WEIGHT_NORMAL, fmtKey_, 0.0f) &&
           make(kTapeFontSize, DWRITE_FONT_WEIGHT_NORMAL, fmtTape_, kLineHeight) &&
           make(kTapeFontSize, DWRITE_FONT_WEIGHT_BOLD, fmtResult_, kLineHeight) &&
           make(kHeaderFontSize, DWRITE_FONT_WEIGHT_SEMI_BOLD, fmtHeader_, kLineHeight) &&
           make(kPreviewFontSize, DWRITE_FONT_WEIGHT_NORMAL, fmtPreview_, 0.0f);
}

bool Renderer::createTarget(HWND hwnd) {
    RECT rc{};
    GetClientRect(hwnd, &rc);
    const float dpi = static_cast<float>(GetDpiForWindow(hwnd));
    const auto props = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT, D2D1::PixelFormat(), dpi, dpi);
    const auto hwndProps = D2D1::HwndRenderTargetProperties(hwnd, D2D1::SizeU(rc.right - rc.left, rc.bottom - rc.top));
    brushes_.clear();
    if (FAILED(d2d_->CreateHwndRenderTarget(props, hwndProps, target_.ReleaseAndGetAddressOf()))) return false;
    updateTransform(hwnd);
    return true;
}

void Renderer::discardTarget() {
    brushes_.clear();
    target_.Reset();
}

void Renderer::resizeTarget(HWND hwnd) {
    if (!target_) return;
    RECT rc{};
    GetClientRect(hwnd, &rc);
    const float dpi = static_cast<float>(GetDpiForWindow(hwnd));
    target_->SetDpi(dpi, dpi);
    target_->Resize(D2D1::SizeU(rc.right - rc.left, rc.bottom - rc.top));
    updateTransform(hwnd);
}

void Renderer::updateTransform(HWND hwnd) {
    RECT rc{};
    GetClientRect(hwnd, &rc);
    dpi_ = static_cast<float>(GetDpiForWindow(hwnd));
    const float widthDip = static_cast<float>(rc.right - rc.left) * 96.0f / dpi_;
    const float heightDip = static_cast<float>(rc.bottom - rc.top) * 96.0f / dpi_;
    scale_ = std::min(widthDip / designWidth_, heightDip / designHeight_);
    if (scale_ <= 0.0f) scale_ = 1.0f;
    offsetX_ = (widthDip - designWidth_ * scale_) / 2.0f;
    offsetY_ = (heightDip - designHeight_ * scale_) / 2.0f;
}

void Renderer::toDesign(int pixelX, int pixelY, float& x, float& y) const {
    const float dipX = static_cast<float>(pixelX) * 96.0f / dpi_;
    const float dipY = static_cast<float>(pixelY) * 96.0f / dpi_;
    x = (dipX - offsetX_) / scale_;
    y = (dipY - offsetY_) / scale_;
}

ID2D1SolidColorBrush* Renderer::brush(std::uint32_t color) {
    if (!target_) return nullptr;
    auto it = brushes_.find(color);
    if (it != brushes_.end()) return it->second.Get();
    ComPtr<ID2D1SolidColorBrush> created;
    const D2D1_COLOR_F value = rgb(color);
    if (FAILED(target_->CreateSolidColorBrush(&value, nullptr, created.GetAddressOf()))) return nullptr;
    ID2D1SolidColorBrush* raw = created.Get();
    brushes_.emplace(color, std::move(created));
    return raw;
}

ComPtr<IDWriteTextLayout> Renderer::makeLayout(const std::wstring& text, IDWriteTextFormat* format, float width,
                                               float height, DWRITE_TEXT_ALIGNMENT align) {
    ComPtr<IDWriteTextLayout> layout;
    if (FAILED(dwrite_->CreateTextLayout(text.c_str(), static_cast<UINT32>(text.size()), format, width, height,
                                         layout.GetAddressOf()))) {
        return nullptr;
    }
    layout->SetTextAlignment(align);
    return layout;
}

void Renderer::render(HWND hwnd, const Calculator& calc, float historyScroll, int pressedKey,
                      const std::vector<KeyDef>& keys, const Panels& panels) {
    if (!target_ && !createTarget(hwnd)) return;

    const HistoryScene scene = layoutHistory(calc, historyScroll);

    updateTransform(hwnd);
    target_->BeginDraw();
    target_->SetTransform(D2D1::Matrix3x2F(scale_, 0.0f, 0.0f, scale_, offsetX_, offsetY_));
    target_->Clear(rgb(theme_.pane));

    target_->PushAxisAlignedClip(D2D1::RectF(0.0f, 0.0f, kDividerX, designHeight_), D2D1_ANTIALIAS_MODE_ALIASED);
    drawHistory(scene);
    target_->PopAxisAlignedClip();

    target_->FillRectangle(D2D1::RectF(kDividerX, 0.0f, kDividerX + kDividerWidth, designHeight_), brush(theme_.divider));

    drawDisplay(calc);
    drawToggles(panels);
    drawKeypad(keys, pressedKey);

    if (target_->EndDraw() == D2DERR_RECREATE_TARGET) discardTarget();
}

void Renderer::drawHistory(const HistoryScene& scene) {
    for (const HistoryRule& rule : scene.rules) {
        if (ID2D1SolidColorBrush* b = brush(rule.color)) {
            target_->DrawLine(pt(rule.x0, rule.y + 0.5f), pt(rule.x1, rule.y + 0.5f), b, 1.0f);
        }
    }
    for (const HistoryText& text : scene.texts) {
        if (ID2D1SolidColorBrush* b = brush(text.color)) {
            target_->DrawTextLayout(pt(text.x, text.y), text.layout.Get(), b);
        }
    }
}

void Renderer::drawDisplay(const Calculator& calc) {
    const Expression& expr = calc.expression();
    const std::wstring text = formatDisplayExpression(expr.text());
    const float displayRight = designWidth_ - kDisplayRightMargin;
    const float width = displayRight - kDividerX;

    ComPtr<IDWriteTextLayout> layout = makeLayout(text, fmtDisplay_.Get(), width, 400.0f, DWRITE_TEXT_ALIGNMENT_TRAILING);
    if (!layout) return;

    DWRITE_TEXT_METRICS metrics{};
    layout->GetMetrics(&metrics);
    const float originY = kDisplayBottom - metrics.height;
    target_->DrawTextLayout(pt(kDividerX, originY), layout.Get(), brush(theme_.text));

    // Caret: exact position of the cursor index inside the laid-out text.
    float caretX = displayRight;
    float caretTop = kDisplayBottom - kDisplayFontSize * 1.25f;
    float caretHeight = kDisplayFontSize * 1.25f;
    if (!text.empty()) {
        float x = 0.0f;
        float y = 0.0f;
        DWRITE_HIT_TEST_METRICS hit{};
        layout->HitTestTextPosition(static_cast<UINT32>(expr.cursor()), FALSE, &x, &y, &hit);
        caretX = kDividerX + x;
        caretTop = originY + hit.top;
        caretHeight = hit.height;
    }
    if (ID2D1SolidColorBrush* caret = brush(theme_.accentOnPane)) {
        target_->FillRectangle(D2D1::RectF(caretX, caretTop + 2.0f, caretX + kCaretWidth, caretTop + caretHeight - 2.0f),
                               caret);
    }

    // Memory marker, left of the secondary line.
    if (calc.hasMemory()) {
        if (ComPtr<IDWriteTextLayout> mark = makeLayout(L"M", fmtPreview_.Get(), 20.0f, 20.0f, DWRITE_TEXT_ALIGNMENT_LEADING)) {
            if (ID2D1SolidColorBrush* b = brush(theme_.secondaryText)) {
                target_->DrawTextLayout(pt(kDividerX + 10.0f, kPreviewBottom - 18.0f), mark.Get(), b);
            }
        }
    }

    // Secondary line: live preview, or the error message.
    if (!text.empty()) {
        const EvalResult result = calc.preview();
        std::wstring line;
        std::uint32_t color = theme_.secondaryText;
        if (result.status == EvalStatus::Ok) {
            const std::string shown = formatNumber(result.value);
            if (shown != expr.text()) line = formatResultNumber(shown);
        } else if (result.status == EvalStatus::Error) {
            line = widen(result.error);
            color = theme_.error;
        }
        if (!line.empty()) {
            if (ComPtr<IDWriteTextLayout> preview = makeLayout(line, fmtPreview_.Get(), width, 100.0f, DWRITE_TEXT_ALIGNMENT_TRAILING)) {
                DWRITE_TEXT_METRICS pm{};
                preview->GetMetrics(&pm);
                if (ID2D1SolidColorBrush* b = brush(color)) {
                    target_->DrawTextLayout(pt(kDividerX, kPreviewBottom - pm.height), preview.Get(), b);
                }
            }
        }
    }
}

void Renderer::drawToggles(const Panels& panels) {
    const bool states[kToggleCount] = {panels.scientific};
    const wchar_t* labels[kToggleCount] = {L"fx"};
    for (int i = 0; i < kToggleCount; ++i) {
        const ToggleButton t = toggleButton(i);
        const bool on = states[i];
        ID2D1SolidColorBrush* fill = brush(on ? theme_.accent : theme_.functionKey);
        const std::uint32_t textColor = on ? theme_.accentText : theme_.text;
        if (!fill) continue;
        target_->FillRoundedRectangle(
            D2D1::RoundedRect(D2D1::RectF(t.left, t.top, t.left + t.width, t.top + t.height), t.height / 2.0f, t.height / 2.0f),
            fill);
        if (ComPtr<IDWriteTextLayout> label = makeLayout(labels[i], fmtPreview_.Get(), t.width, t.height, DWRITE_TEXT_ALIGNMENT_CENTER)) {
            label->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            if (ID2D1SolidColorBrush* b = brush(textColor)) {
                target_->DrawTextLayout(pt(t.left, t.top), label.Get(), b);
            }
        }
    }
}

void Renderer::drawKeypad(const std::vector<KeyDef>& keys, int pressedKey) {
    for (std::size_t i = 0; i < keys.size(); ++i) {
        const KeyDef& key = keys[i];
        const bool pressed = static_cast<int>(i) == pressedKey;

        std::uint32_t fill = theme_.functionKey;
        switch (key.style) {
            case KeyStyle::Digit: fill = pressed ? theme_.digitKeyPressed : theme_.digitKey; break;
            case KeyStyle::Function: fill = pressed ? theme_.functionKeyPressed : theme_.functionKey; break;
            case KeyStyle::Operator: fill = pressed ? theme_.accentPressed : theme_.accent; break;
            case KeyStyle::Equals: fill = pressed ? theme_.accentPressed : theme_.accent; break;
        }
        ID2D1SolidColorBrush* fillBrush = brush(fill);
        if (!fillBrush) continue;

        const float r = kKeyRadius;
        const float left = key.cx - key.width / 2.0f;
        if (key.width > 2.0f * r + 0.5f) {
            target_->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(left, key.cy - r, left + key.width, key.cy + r), r, r),
                                          fillBrush);
        } else {
            target_->FillEllipse(D2D1::Ellipse(pt(key.cx, key.cy), r, r), fillBrush);
        }

        const bool accentKey = key.style == KeyStyle::Operator || key.style == KeyStyle::Equals;
        const std::uint32_t labelColor = accentKey ? theme_.accentText : theme_.text;

        if (key.icon != KeyIcon::None) {
            drawKeyIcon(key.icon, key.cx, key.cy, key.action == KeyAction::Disabled ? theme_.disabledIcon : labelColor);
        } else if (key.label[0] != L'\0') {
            if (ComPtr<IDWriteTextLayout> label = makeLayout(key.label, fmtKey_.Get(), key.width, 2.0f * r, DWRITE_TEXT_ALIGNMENT_CENTER)) {
                label->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                if (ID2D1SolidColorBrush* b = brush(labelColor)) {
                    target_->DrawTextLayout(pt(left, key.cy - r), label.Get(), b);
                }
            }
        }
    }
}

void Renderer::drawKeyIcon(KeyIcon icon, float cx, float cy, std::uint32_t color) {
    ID2D1SolidColorBrush* b = brush(color);
    if (!b) return;
    constexpr float sw = 1.6f;
    auto line = [&](float x0, float y0, float x1, float y1) {
        target_->DrawLine(pt(x0, y0), pt(x1, y1), b, sw);
    };

    switch (icon) {
        case KeyIcon::Fork:
            line(cx, cy + 6.5f, cx, cy);
            line(cx, cy, cx - 5.0f, cy - 5.5f);
            line(cx, cy, cx + 5.0f, cy - 5.5f);
            break;
        case KeyIcon::Clock:
            target_->DrawEllipse(D2D1::Ellipse(pt(cx, cy), 6.8f, 6.8f), b, sw);
            line(cx, cy, cx, cy - 3.6f);
            line(cx, cy, cx + 2.8f, cy + 1.2f);
            line(cx - 8.8f, cy - 2.4f, cx - 6.8f, cy);
            line(cx - 8.8f, cy - 2.4f, cx - 6.0f, cy - 4.0f);
            break;
        case KeyIcon::Backspace:
            line(cx - 7.5f, cy, cx - 3.2f, cy - 5.5f);
            line(cx - 3.2f, cy - 5.5f, cx + 8.0f, cy - 5.5f);
            line(cx + 8.0f, cy - 5.5f, cx + 8.0f, cy + 5.5f);
            line(cx + 8.0f, cy + 5.5f, cx - 3.2f, cy + 5.5f);
            line(cx - 3.2f, cy + 5.5f, cx - 7.5f, cy);
            line(cx - 0.8f, cy - 2.4f, cx + 4.0f, cy + 2.4f);
            line(cx + 4.0f, cy - 2.4f, cx - 0.8f, cy + 2.4f);
            break;
        case KeyIcon::None:
            break;
    }
}

HistoryScene Renderer::layoutHistory(const Calculator& calc, float requestedScroll) {
    HistoryScene scene;
    const auto& entries = calc.history().entries();
    const std::string today = dayKey(currentUnixTime());
    const float right = kHistoryRight;
    const float left = right - kHistoryTextWidth;

    // Pass 1: content coordinates, top to bottom.
    float contentBottom = 0.0f;
    bool hasPrev = false;
    float prevSeparator = 0.0f;
    std::string prevDay;

    for (std::size_t i = 0; i < entries.size(); ++i) {
        const HistoryEntry& h = entries[i];
        const std::string day = dayKey(h.timestamp);

        float y = 0.0f;
        if (!hasPrev || day != prevDay) {
            const float headerTop = hasPrev ? prevSeparator + 14.0f : 0.0f;
            const std::wstring label = day == today ? std::wstring(L"Today") : headerDateText(h.timestamp);
            ComPtr<IDWriteTextLayout> header = makeLayout(label, fmtHeader_.Get(), kHistoryTextWidth, kLineHeight, DWRITE_TEXT_ALIGNMENT_TRAILING);
            float headerWidth = 0.0f;
            if (header) {
                DWRITE_TEXT_METRICS hm{};
                header->GetMetrics(&hm);
                headerWidth = hm.width;
                scene.texts.push_back(HistoryText{header, left, headerTop, theme_.headerText});
            }
            const float underline = headerTop + 17.5f;
            scene.rules.push_back(HistoryRule{right - headerWidth, right, underline, theme_.separator});
            y = underline + 6.0f;
        } else {
            y = prevSeparator + 6.0f;
        }

        const FormattedText expr = formatExpressionForHistory(h.expression);
        ComPtr<IDWriteTextLayout> exprLayout = makeLayout(expr.text, fmtTape_.Get(), kHistoryTextWidth, 2000.0f, DWRITE_TEXT_ALIGNMENT_TRAILING);
        ComPtr<IDWriteTextLayout> resultLayout = makeLayout(L"= " + formatResultNumber(h.result), fmtResult_.Get(),
                                                            kHistoryTextWidth, 2000.0f, DWRITE_TEXT_ALIGNMENT_TRAILING);
        if (!exprLayout || !resultLayout) continue;

        if (ID2D1SolidColorBrush* op = brush(theme_.accentOnPane)) {
            for (const TextRange& r : expr.operators) {
                exprLayout->SetDrawingEffect(op, DWRITE_TEXT_RANGE{static_cast<UINT32>(r.start), static_cast<UINT32>(r.length)});
            }
        }

        DWRITE_TEXT_METRICS em{};
        DWRITE_TEXT_METRICS rm{};
        exprLayout->GetMetrics(&em);
        resultLayout->GetMetrics(&rm);
        const float exprHeight = std::max(em.height, kLineHeight);

        const float exprTop = y;
        const float resultTop = exprTop + exprHeight;
        const float separator = resultTop + 21.5f;
        const float blockWidth = std::max(em.width, rm.width);

        scene.texts.push_back(HistoryText{exprLayout, left, exprTop, theme_.text});
        scene.texts.push_back(HistoryText{resultLayout, left, resultTop, theme_.text});
        scene.rules.push_back(HistoryRule{right - blockWidth, right, separator, theme_.separator});
        scene.hits.push_back(HistoryHit{i, exprTop, separator});

        hasPrev = true;
        prevSeparator = separator;
        prevDay = day;
        contentBottom = resultTop + kLineHeight;
    }

    // Pass 2: anchor the last result above the bottom edge, then apply the user's scroll.
    const float shift = designHeight_ - kBottomPadding - contentBottom;
    scene.maxScroll = std::max(0.0f, -shift);
    scene.scroll = std::clamp(requestedScroll, 0.0f, scene.maxScroll);
    const float offset = shift + scene.scroll;

    for (HistoryText& t : scene.texts) t.y += offset;
    for (HistoryRule& r : scene.rules) r.y += offset;
    for (HistoryHit& h : scene.hits) {
        h.top += offset;
        h.bottom += offset;
    }
    return scene;
}

}  // namespace calcul::ui
