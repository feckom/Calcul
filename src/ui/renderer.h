// Direct2D / DirectWrite drawing of the calculator window.
#pragma once

#include <windows.h>
#include <d2d1.h>
#include <dwrite.h>
#include <dwrite_2.h>
#include <wrl/client.h>

#include <cstddef>
#include <cstdint>
#include <map>
#include <vector>

#include "calculator.h"
#include "keypad.h"
#include "theme.h"

namespace calcul::ui {

struct HistoryText {
    Microsoft::WRL::ComPtr<IDWriteTextLayout> layout;
    float x;
    float y;  // screen coordinates (DIP)
    std::uint32_t color;
};

struct HistoryRule {
    float x0;
    float x1;
    float y;
    std::uint32_t color;
};

struct HistoryHit {
    std::size_t entryIndex;
    float top;     // screen coordinates (DIP)
    float bottom;
};

// The history tape laid out for the current scroll position.
struct HistoryScene {
    std::vector<HistoryText> texts;
    std::vector<HistoryRule> rules;
    std::vector<HistoryHit> hits;
    float scroll = 0.0f;     // applied scroll, pixels above the bottom anchor
    float maxScroll = 0.0f;  // largest scroll that keeps the top of the tape visible
};

class Renderer {
public:
    bool initialize(HWND hwnd);
    // Re-reads the Windows colour settings (call on WM_SETTINGCHANGE / accent changes).
    void reloadTheme();
    const Theme& theme() const noexcept { return theme_; }
    // Call after the window size or DPI changed (WM_SIZE / WM_DPICHANGED).
    void resizeTarget(HWND hwnd);
    // Maps a client pixel position to design coordinates (inverse of the drawing transform).
    void toDesign(int pixelX, int pixelY, float& x, float& y) const;
    // Design size of the window (scientific mode widens it).
    void setDesignSize(float width, float height) noexcept {
        designWidth_ = width;
        designHeight_ = height;
    }
    void render(HWND hwnd, const Calculator& calc, float historyScroll, int pressedKey,
                const std::vector<KeyDef>& keys, const Panels& panels);
    HistoryScene layoutHistory(const Calculator& calc, float historyScroll);

private:
    bool createFormats();
    bool createTarget(HWND hwnd);
    void discardTarget();
    void updateTransform(HWND hwnd);
    ID2D1SolidColorBrush* brush(std::uint32_t rgb);

    Microsoft::WRL::ComPtr<IDWriteTextLayout> makeLayout(const std::wstring& text, IDWriteTextFormat* format,
                                                         float width, float height, DWRITE_TEXT_ALIGNMENT align);
    void drawHistory(const HistoryScene& scene);
    void drawDisplay(const Calculator& calc);
    void drawKeypad(const std::vector<KeyDef>& keys, int pressedKey);
    void drawToggles(const Panels& panels);
    void drawKeyIcon(KeyIcon icon, float cx, float cy, std::uint32_t color);


    Microsoft::WRL::ComPtr<ID2D1Factory> d2d_;
    Microsoft::WRL::ComPtr<IDWriteFactory> dwrite_;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> fmtDisplay_;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> fmtKey_;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> fmtTape_;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> fmtResult_;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> fmtHeader_;
    Microsoft::WRL::ComPtr<IDWriteTextFormat> fmtPreview_;

    // Device-dependent resources (recreated after device loss).
    Microsoft::WRL::ComPtr<ID2D1HwndRenderTarget> target_;
    Theme theme_;
    // Uniform scale that fits the design into the client area, centred (letterboxed).
    float dpi_ = 96.0f;
    float scale_ = 1.0f;
    float offsetX_ = 0.0f;
    float offsetY_ = 0.0f;
    float designWidth_ = kWindowWidth;
    float designHeight_ = kWindowHeight;
    std::map<std::uint32_t, Microsoft::WRL::ComPtr<ID2D1SolidColorBrush>> brushes_;
};

}  // namespace calcul::ui
