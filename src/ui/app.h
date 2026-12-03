// Window lifetime, input routing and hit testing. Owns the Renderer.
#pragma once

#include <windows.h>

#include "calculator.h"
#include "renderer.h"

namespace calcul::ui {

class App {
public:
    explicit App(Calculator& calc) : calc_(calc) {}

    bool create(HINSTANCE instance);
    int run();

private:
    static LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT handleMessage(UINT msg, WPARAM wParam, LPARAM lParam);

    void designPoint(LPARAM lParam, float& x, float& y) const;
    int keyAt(float x, float y) const;
    int historyEntryAt(float y);
    void applyKey(int keyIndex);
    // Rebuilds the key list and window height after the optional rows change.
    void applyPanels();
    void handleChar(wchar_t c);
    void handleKeyDown(WPARAM virtualKey);
    void clampHistoryScroll();
    void invalidate() const;
    void applyCaptionTheme();
    void refreshTheme();

    Calculator& calc_;
    Renderer renderer_;
    HWND hwnd_ = nullptr;
    UINT dpi_ = 96;
    int pressedKey_ = -1;
    float historyScroll_ = 0.0f;
    Panels panels_;
    std::vector<KeyDef> keys_;  // keys for the current panels, index = hit-test index
};

}  // namespace calcul::ui
