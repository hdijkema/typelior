cmake_minimum_required(VERSION 3.24)
project(typelior-typography-probe LANGUAGES CXX)

# Separate opt-in headless probe: these dependencies are not app/core defaults yet.
find_package(turjan-docengine 0.3.2 CONFIG REQUIRED COMPONENTS core)
# This upstream CMake install has no package version file; main checks the pins.
find_package(harfbuzz CONFIG REQUIRED)
find_package(freetype 2.15 CONFIG REQUIRED)
set(TYPELIOR_PROBE_FONT "" CACHE FILEPATH "Explicit test font, never bundled automatically")
set(TYPELIOR_PROBE_FONT_SHA256 "" CACHE STRING "Expected SHA256 of the exact test font")
if(NOT EXISTS "${TYPELIOR_PROBE_FONT}" OR TYPELIOR_PROBE_FONT_SHA256 STREQUAL "")
    message(FATAL_ERROR "Supply TYPELIOR_PROBE_FONT and its pinned TYPELIOR_PROBE_FONT_SHA256")
endif()
file(SHA256 "${TYPELIOR_PROBE_FONT}" font_sha256)
string(TOLOWER "${TYPELIOR_PROBE_FONT_SHA256}" expected_sha256)
if(NOT font_sha256 STREQUAL expected_sha256)
    message(FATAL_ERROR "Test font hash differs from its pinned identity")
endif()

add_executable(typelior-typography-probe main.cpp)
target_compile_features(typelior-typography-probe PRIVATE cxx_std_20)
target_link_libraries(typelior-typography-probe PRIVATE
    turjan::core harfbuzz::harfbuzz Freetype::Freetype)
if(MSVC)
    target_compile_options(typelior-typography-probe PRIVATE /W4 /utf-8)
endif()
enable_testing()
add_test(NAME typelior-font-shaping
    COMMAND typelior-typography-probe "${TYPELIOR_PROBE_FONT}")
set_tests_properties(typelior-font-shaping PROPERTIES TIMEOUT 20)
