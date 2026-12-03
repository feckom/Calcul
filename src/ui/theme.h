// Colours that follow the Windows 11 personalisation settings: light or dark app mode
// and the accent colour.
#pragma once

#include <cstdint>

namespace calcul::ui {

struct Theme {
    bool dark = true;

    std::uint32_t pane = 0;             // window background
    std::uint32_t divider = 0;          // line between history and calculator
    std::uint32_t separator = 0;        // rules under history entries
    std::uint32_t text = 0;             // primary text
    std::uint32_t headerText = 0;       // date headers
    std::uint32_t secondaryText = 0;    // live preview
    std::uint32_t error = 0;
    std::uint32_t digitKey = 0;
    std::uint32_t digitKeyPressed = 0;
    std::uint32_t functionKey = 0;
    std::uint32_t functionKeyPressed = 0;
    std::uint32_t disabledIcon = 0;

    std::uint32_t accent = 0;           // operator and equals keys
    std::uint32_t accentPressed = 0;
    std::uint32_t accentText = 0;       // label on accent keys
    std::uint32_t accentOnPane = 0;     // accent used as text/caret on the background
};

// Reads the current app mode and accent colour from the registry.
Theme loadSystemTheme();

// Dark app mode flag for the title bar (DWMWA_USE_IMMERSIVE_DARK_MODE).
bool systemUsesDarkMode();

}  // namespace calcul::ui
