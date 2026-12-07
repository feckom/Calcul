cmake_minimum_required(VERSION 3.20)

project(Calcul VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8 /W4 /permissive- /Zc:__cplusplus)
endif()

# Core library: no GUI dependencies.
add_library(calcul_core STATIC
    src/core/expression.cpp
    src/core/evaluator.cpp
    src/core/history.cpp
    src/core/calculator.cpp
)
target_include_directories(calcul_core PUBLIC src/core)
target_compile_features(calcul_core PUBLIC cxx_std_20)

# Unit tests (no third-party framework).
enable_testing()
add_executable(calcul_tests tests/test_core.cpp)
target_link_libraries(calcul_tests PRIVATE calcul_core)
add_test(NAME calcul_core COMMAND calcul_tests)

# Desktop UI: native Win32 window with Direct2D and DirectWrite rendering.
option(CALCUL_BUILD_UI "Build the Windows desktop application" ON)
if(CALCUL_BUILD_UI)
    if(NOT WIN32)
        message(FATAL_ERROR "The desktop UI is Windows-only. Configure with -DCALCUL_BUILD_UI=OFF elsewhere.")
    endif()

    add_executable(Calcul WIN32
        src/ui/main.cpp
        src/ui/app.cpp
        src/ui/app.h
        src/ui/renderer.cpp
        src/ui/renderer.h
        src/ui/format.cpp
        src/ui/format.h
        src/ui/keypad.h
        src/ui/ui_metrics.h
        src/ui/theme.cpp
        src/ui/theme.h
        src/ui/resources/app.rc
        src/ui/resources/calcul.ico
    )
    # Rebuild the resource (and so the exe icon) when calcul.ico changes.
    set_source_files_properties(src/ui/resources/app.rc PROPERTIES
        OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/ui/resources/calcul.ico")
    target_link_libraries(Calcul PRIVATE calcul_core d2d1 dwrite dwmapi)
    target_compile_definitions(Calcul PRIVATE UNICODE _UNICODE NOMINMAX)
endif()
