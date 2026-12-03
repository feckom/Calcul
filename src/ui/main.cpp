// Win32 entry point. Per-monitor DPI aware (v2). The history is kept in memory
// only and is discarded when the application closes.

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>

#include "app.h"
#include "calculator.h"

int APIENTRY wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR, int) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    calcul::Calculator calculator;
    calcul::ui::App app(calculator);
    if (!app.create(instance)) return 1;
    return app.run();
}
