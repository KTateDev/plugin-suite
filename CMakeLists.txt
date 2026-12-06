cmake_minimum_required(VERSION 3.25)

project(KoolcranePluginSuite VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

# Link the MSVC runtime statically so the plugins don't need the VC++ redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# ---------------------------------------------------------------------------
# Suite-wide settings. Rename the brand here and every plugin picks it up.
# ---------------------------------------------------------------------------
set(KC_COMPANY_NAME      "Koolcrane" CACHE STRING "Company name shown in the DAW")
set(KC_MANUFACTURER_CODE "Kcrn"      CACHE STRING "4-char manufacturer code, at least one uppercase")
set(KC_BUNDLE_PREFIX     "com.koolcrane" CACHE STRING "Bundle ID prefix")
set(KC_FORMATS VST3 Standalone CACHE STRING "Plugin formats to build")
option(KC_COPY_PLUGINS "Copy VST3s to the system VST3 folder after build (needs admin on Windows)" OFF)

# ---------------------------------------------------------------------------
# JUCE (pulled in at configure time, pinned to a release tag)
# ---------------------------------------------------------------------------
include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        9.0.6
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

# Shared code used by every plugin
juce_add_module(${CMAKE_CURRENT_SOURCE_DIR}/modules/kc_core)

# Fonts and other assets baked into every plugin binary
juce_add_binary_data(kc_assets
    HEADER_NAME KcAssets.h
    NAMESPACE   KcAssets
    SOURCES
        assets/fonts/JostMedium.ttf
        assets/fonts/JostBook.ttf
        assets/fonts/SpaceMonoRegular.ttf
)
set_target_properties(kc_assets PROPERTIES POSITION_INDEPENDENT_CODE ON)

include(cmake/KcPlugin.cmake)

add_subdirectory(plugins)

option(KC_BUILD_TESTS "Build the headless plugin smoke tests" ON)
if(KC_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
