#include "app.h"

#include <dwmapi.h>
#include <windowsx.h>

#include <cmath>

#include "keypad.h"
#include "theme.h"
#include "ui_metrics.h"

namespace calcul::ui {
namespace {

constexpr wchar_t kClassName[] = L"CalculWindow";
constexpr wchar_t kTitle[] = L"Calcul";
constexpr WORD kIconResource = 1;  // IDI_APP in resources/app.rc
constexpr DWORD kWindowStyle = WS_OVERLAPPEDWINDOW;  // caption, system buttons, resizable frame
constexpr DWORD kWindowExStyle = WS_EX_APPWINDOW;

// Outer window size that gives the design's client size at the given DPI.
SIZE outerSizeForDesign(UINT dpi, const Panels& panels) {
    RECT rc{0, 0, static_cast<LONG>(std::lround(designWidth(panels) * dpi / 96.0f)),
            static_cast<LONG>(std::lround(designHeight(panels) * dpi / 96.0f))};
    AdjustWindowRectExForDpi(&rc, kWindowStyle, FALSE, kWindowExStyle, dpi);
    return SIZE{rc.right - rc.left, rc.bottom - rc.top};
}

}  // namespace

bool App::create(HINSTANCE instance) {
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = &App::windowProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kClassName;
    wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(kIconResource));
    wc.hIconSm = static_cast<HICON>(LoadImageW(instance, MAKEINTRESOURCEW(kIconResource), IMAGE_ICON,
                                               GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR));
    if (!RegisterClassExW(&wc)) return false;

    dpi_ = GetDpiForSystem();
    keys_ = layoutKeys(panels_);
    const float height = designHeight(panels_);
    const SIZE size = outerSizeForDesign(dpi_, panels_);
    const int x = (GetSystemMetrics(SM_CXSCREEN) - size.cx) / 2;
    const int y = (GetSystemMetrics(SM_CYSCREEN) - size.cy) / 2;

    hwnd_ = CreateWindowExW(kWindowExStyle, kClassName, kTitle, kWindowStyle, x, y, size.cx, size.cy, nullptr,
                            nullptr, instance, this);
    if (!hwnd_) return false;
    renderer_.setDesignSize(designWidth(panels_), height);

    dpi_ = GetDpiForWindow(hwnd_);

    applyCaptionTheme();

    if (!renderer_.initialize(hwnd_)) return false;

    ShowWindow(hwnd_, SW_SHOW);
    UpdateWindow(hwnd_);
    return true;
}

int App::run() {
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

LRESULT CALLBACK App::windowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    App* self = nullptr;
    if (msg == WM_NCCREATE) {
        const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        self = static_cast<App*>(create->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->hwnd_ = hwnd;
    } else {
        self = reinterpret_cast<App*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }
    if (self) return self->handleMessage(msg, wParam, lParam);
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT App::handleMessage(UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_ERASEBKGND:
            return 1;  // everything is painted by Direct2D

        case WM_PAINT: {
            PAINTSTRUCT ps{};
            BeginPaint(hwnd_, &ps);
            renderer_.render(hwnd_, calc_, historyScroll_, pressedKey_, keys_, panels_);
            EndPaint(hwnd_, &ps);
            return 0;
        }

        case WM_SIZE:
            renderer_.resizeTarget(hwnd_);
            clampHistoryScroll();
            invalidate();
            return 0;

        case WM_GETMINMAXINFO: {
            // The design is the minimum size; the window cannot be shrunk below it.
            auto* info = reinterpret_cast<MINMAXINFO*>(lParam);
            const SIZE minimum = outerSizeForDesign(dpi_, panels_);
            info->ptMinTrackSize.x = minimum.cx;
            info->ptMinTrackSize.y = minimum.cy;
            return 0;
        }

        case WM_DPICHANGED: {
            dpi_ = HIWORD(wParam);
            const RECT* suggested = reinterpret_cast<const RECT*>(lParam);
            SetWindowPos(hwnd_, nullptr, suggested->left, suggested->top, suggested->right - suggested->left,
                         suggested->bottom - suggested->top, SWP_NOZORDER | SWP_NOACTIVATE);
            return 0;
        }

        case WM_LBUTTONDOWN: {
            float x = 0.0f;
            float y = 0.0f;
            designPoint(lParam, x, y);
            if (x < kDividerX) {
                // Click a history entry: insert its result, or Shift+click to load its expression.
                const int entry = historyEntryAt(y);
                if (entry >= 0) {
                    const auto& entries = calc_.history().entries();
                    const HistoryEntry& h = entries[static_cast<std::size_t>(entry)];
                    if (GetKeyState(VK_SHIFT) < 0) calc_.loadExpression(h.expression);
                    else calc_.insertText(h.result);
                }
            } else if (const int toggle = toggleAt(x, y); toggle >= 0) {
                if (toggle == 0) {  // fx
                    panels_.scientific = !panels_.scientific;
                    applyPanels();
                }
                return 0;
            } else {
                const int hit = keyAt(x, y);
                if (hit >= 0 && keys_[static_cast<std::size_t>(hit)].action != KeyAction::Disabled) {
                    pressedKey_ = hit;
                    SetCapture(hwnd_);
                }
            }
            invalidate();
            return 0;
        }

        case WM_LBUTTONUP: {
            float x = 0.0f;
            float y = 0.0f;
            designPoint(lParam, x, y);
            if (pressedKey_ >= 0 && keyAt(x, y) == pressedKey_) applyKey(pressedKey_);
            pressedKey_ = -1;
            if (GetCapture() == hwnd_) ReleaseCapture();
            invalidate();
            return 0;
        }

        case WM_CAPTURECHANGED:
            pressedKey_ = -1;
            invalidate();
            return 0;

        case WM_RBUTTONDOWN: {
            float x = 0.0f;
            float y = 0.0f;
            designPoint(lParam, x, y);
            if (x < kDividerX) {
                const int entry = historyEntryAt(y);
                if (entry >= 0) calc_.removeHistoryEntry(static_cast<std::size_t>(entry));
                clampHistoryScroll();
                invalidate();
            }
            return 0;
        }

        case WM_MOUSEWHEEL: {
            const int notches = GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA;
            historyScroll_ += static_cast<float>(notches) * kWheelStep;
            clampHistoryScroll();
            invalidate();
            return 0;
        }

        case WM_CHAR:
            handleChar(static_cast<wchar_t>(wParam));
            invalidate();
            return 0;

        case WM_KEYDOWN:
            handleKeyDown(wParam);
            invalidate();
            return 0;

        case WM_SETTINGCHANGE:
            if (lParam != 0 && lstrcmpW(reinterpret_cast<LPCWSTR>(lParam), L"ImmersiveColorSet") == 0) refreshTheme();
            break;

        case WM_DWMCOLORIZATIONCOLORCHANGED:
            refreshTheme();
            return 0;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;

        default:
            break;
    }
    return DefWindowProcW(hwnd_, msg, wParam, lParam);
}

void App::designPoint(LPARAM lParam, float& x, float& y) const {
    renderer_.toDesign(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), x, y);
}

int App::keyAt(float x, float y) const {
    for (std::size_t i = 0; i < keys_.size(); ++i) {
        const KeyDef& k = keys_[i];
        const float r = kKeyRadius;
        if (k.width > 2.0f * r + 0.5f) {  // pill
            if (std::fabs(x - k.cx) <= k.width / 2.0f && std::fabs(y - k.cy) <= r) return static_cast<int>(i);
        } else {
            const float dx = x - k.cx;
            const float dy = y - k.cy;
            if (dx * dx + dy * dy <= r * r) return static_cast<int>(i);
        }
    }
    return -1;
}

int App::historyEntryAt(float y) {
    const HistoryScene scene = renderer_.layoutHistory(calc_, historyScroll_);
    for (const HistoryHit& hit : scene.hits) {
        if (y >= hit.top && y <= hit.bottom) return static_cast<int>(hit.entryIndex);
    }
    return -1;
}

void App::applyKey(int keyIndex) {
    const KeyDef& k = keys_[static_cast<std::size_t>(keyIndex)];
    switch (k.action) {
        case KeyAction::Digit:
            calc_.pressDigit(k.digit);
            break;
        case KeyAction::Press:
            calc_.press(k.key);
            break;
        case KeyAction::ClearHistory:
            if (MessageBoxW(hwnd_, L"Clear all calculation history?", kTitle, MB_YESNO | MB_ICONQUESTION) == IDYES) {
                calc_.clearHistory();
            }
            break;
        case KeyAction::Disabled:
            break;
    }
}

void App::handleChar(wchar_t c) {
    if (c >= L'0' && c <= L'9') {
        calc_.pressDigit(static_cast<char>(c));
        return;
    }
    switch (c) {
        case L'.':
        case L',': calc_.press(Key::Decimal); break;
        case L'+': calc_.press(Key::Add); break;
        case L'-': calc_.press(Key::Subtract); break;
        case L'*': calc_.press(Key::Multiply); break;
        case L'/': calc_.press(Key::Divide); break;
        case L'%': calc_.press(Key::Percent); break;
        case L'(': calc_.press(Key::OpenParen); break;
        case L')': calc_.press(Key::CloseParen); break;
        case L'=': calc_.press(Key::Equals); break;
        default: break;
    }
}

void App::handleKeyDown(WPARAM virtualKey) {
    switch (virtualKey) {
        case VK_RETURN: calc_.press(Key::Equals); break;
        case VK_BACK: calc_.press(Key::Backspace); break;
        case VK_DELETE: calc_.press(Key::Delete); break;
        case VK_ESCAPE: calc_.press(Key::Clear); break;
        case VK_LEFT: calc_.press(Key::Left); break;
        case VK_RIGHT: calc_.press(Key::Right); break;
        case VK_HOME: calc_.press(Key::Home); break;
        case VK_END: calc_.press(Key::End); break;
        default: break;
    }
}

void App::applyPanels() {
    keys_ = layoutKeys(panels_);
    const float height = designHeight(panels_);
    renderer_.setDesignSize(designWidth(panels_), height);

    const SIZE size = outerSizeForDesign(dpi_, panels_);
    if (!IsZoomed(hwnd_)) {
        SetWindowPos(hwnd_, nullptr, 0, 0, size.cx, size.cy, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
    pressedKey_ = -1;
    clampHistoryScroll();
    invalidate();
}

void App::clampHistoryScroll() {
    historyScroll_ = renderer_.layoutHistory(calc_, historyScroll_).scroll;
}

void App::applyCaptionTheme() {
    const BOOL dark = systemUsesDarkMode() ? TRUE : FALSE;
    DwmSetWindowAttribute(hwnd_, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof dark);
}

void App::refreshTheme() {
    renderer_.reloadTheme();
    applyCaptionTheme();
    invalidate();
}

void App::invalidate() const {
    InvalidateRect(hwnd_, nullptr, FALSE);
}

}  // namespace calcul::ui
