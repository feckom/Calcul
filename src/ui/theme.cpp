#include "theme.h"

#include <windows.h>

#include <algorithm>

namespace calcul::ui {
namespace {

constexpr wchar_t kPersonalizeKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize";
constexpr wchar_t kDwmKey[] = L"Software\\Microsoft\\Windows\\DWM";
constexpr std::uint32_t kDefaultAccent = 0x0067C0;  // Windows default blue (0xRRGGBB)

bool readDword(const wchar_t* key, const wchar_t* name, DWORD& value) {
    DWORD size = sizeof value;
    return RegGetValueW(HKEY_CURRENT_USER, key, name, RRF_RT_REG_DWORD, nullptr, &value, &size) == ERROR_SUCCESS;
}

std::uint32_t mix(std::uint32_t c, std::uint32_t target, float amount) {
    auto channel = [&](int shift) {
        const float a = static_cast<float>((c >> shift) & 0xFF);
        const float b = static_cast<float>((target >> shift) & 0xFF);
        return static_cast<std::uint32_t>(a + (b - a) * amount + 0.5f) & 0xFF;
    };
    return (channel(16) << 16) | (channel(8) << 8) | channel(0);
}

float luminance(std::uint32_t c) {
    const float r = static_cast<float>((c >> 16) & 0xFF) / 255.0f;
    const float g = static_cast<float>((c >> 8) & 0xFF) / 255.0f;
    const float b = static_cast<float>(c & 0xFF) / 255.0f;
    return 0.2126f * r + 0.7152f * g + 0.0722f * b;
}

// Windows stores the accent as 0xAABBGGRR; convert to 0xRRGGBB.
std::uint32_t accentFromRegistry() {
    DWORD abgr = 0;
    if (!readDword(kDwmKey, L"AccentColor", abgr)) return kDefaultAccent;
    const std::uint32_t r = abgr & 0xFF;
    const std::uint32_t g = (abgr >> 8) & 0xFF;
    const std::uint32_t b = (abgr >> 16) & 0xFF;
    return (r << 16) | (g << 8) | b;
}

}  // namespace

bool systemUsesDarkMode() {
    DWORD lightApps = 1;
    if (!readDword(kPersonalizeKey, L"AppsUseLightTheme", lightApps)) return true;
    return lightApps == 0;
}

Theme loadSystemTheme() {
    Theme t;
    t.dark = systemUsesDarkMode();
    const std::uint32_t accent = accentFromRegistry();

    if (t.dark) {
        t.pane = 0x202020;
        t.divider = 0x2B2B2B;
        t.separator = 0x3A3A3A;
        t.text = 0xFFFFFF;
        t.headerText = 0xA0A0A0;
        t.secondaryText = 0x9A9A9A;
        t.error = 0xFF99A4;
        t.digitKey = 0x3A3A3A;
        t.digitKeyPressed = 0x4A4A4A;
        t.functionKey = 0x2D2D2D;
        t.functionKeyPressed = 0x3D3D3D;
        t.disabledIcon = 0x5A5A5A;
        t.accentOnPane = luminance(accent) < 0.25f ? mix(accent, 0xFFFFFF, 0.4f) : accent;
    } else {
        t.pane = 0xF3F3F3;
        t.divider = 0xD6D6D6;
        t.separator = 0xD0D0D0;
        t.text = 0x1A1A1A;
        t.headerText = 0x5C5C5C;
        t.secondaryText = 0x6E6E6E;
        t.error = 0xC42B1C;
        t.digitKey = 0xFFFFFF;
        t.digitKeyPressed = 0xE5E5E5;
        t.functionKey = 0xEBEBEB;
        t.functionKeyPressed = 0xDADADA;
        t.disabledIcon = 0xA0A0A0;
        // A very light accent is unreadable as text on a light background; darken it for text.
        t.accentOnPane = luminance(accent) > 0.6f ? mix(accent, 0x000000, 0.35f) : accent;
    }

    t.accent = accent;
    t.accentPressed = mix(accent, 0x000000, 0.18f);
    t.accentText = luminance(accent) > 0.6f ? 0x1A1A1A : 0xFFFFFF;
    return t;
}

}  // namespace calcul::ui
