# =============================================================================
#  Lumbra — top-level CMake build
#
#  One CMakeLists drives every target:
#    * Desktop (Linux / Windows):  cmake -S . -B build && cmake --build build -j
#    * Android: invoked by Gradle (android/app/build.gradle) through the NDK
#    * Web:     emcmake cmake -S . -B build-web && cmake --build build-web
#
#  The code is split into libraries that mirror the source layers:
#    lumbra_logic  = src/core + src/game   (pure C++17, NO raylib, unit-testable)
#    lumbra        = src/platform + src/app (raylib front-end, the real game)
# =============================================================================
cmake_minimum_required(VERSION 3.20)
project(lumbra VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)          # -std=c++17, not gnu++17
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)  # helps VS Code IntelliSense

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Are we building for a phone or a browser?  (Set by the toolchain files.)
set(LUMBRA_ANDROID OFF)
set(LUMBRA_WEB OFF)
if(ANDROID)
    set(LUMBRA_ANDROID ON)
elseif(EMSCRIPTEN)
    set(LUMBRA_WEB ON)
endif()

# Tests only make sense on the desktop host.
if(LUMBRA_ANDROID OR LUMBRA_WEB)
    set(_lumbra_tests_default OFF)
else()
    set(_lumbra_tests_default ON)
endif()
option(LUMBRA_BUILD_TESTS "Build the doctest unit + playthrough tests" ${_lumbra_tests_default})
option(LUMBRA_BUILD_GAME "Build the raylib game executable" ON)

# -----------------------------------------------------------------------------
# Warnings: strict for OUR code only (never applied to raylib / doctest).
# -----------------------------------------------------------------------------
function(lumbra_set_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wshadow
                                                 -Wnon-virtual-dtor -Wold-style-cast)
    endif()
endfunction()

include(FetchContent)

# -----------------------------------------------------------------------------
# Logic library: src/core + src/game. Pure standard C++, no raylib at all.
# -----------------------------------------------------------------------------
file(GLOB LUMBRA_LOGIC_SOURCES CONFIGURE_DEPENDS
     ${CMAKE_SOURCE_DIR}/src/core/*.cpp
     ${CMAKE_SOURCE_DIR}/src/game/*.cpp)
add_library(lumbra_logic STATIC ${LUMBRA_LOGIC_SOURCES})
target_include_directories(lumbra_logic PUBLIC ${CMAKE_SOURCE_DIR}/src)
lumbra_set_warnings(lumbra_logic)

# -----------------------------------------------------------------------------
# The game: raylib front-end.
# -----------------------------------------------------------------------------
if(LUMBRA_BUILD_GAME)
    # Tip for limited data: if you already have raylib 5.5 extracted somewhere,
    # pass -DFETCHCONTENT_SOURCE_DIR_RAYLIB=/path/to/raylib-5.5 to skip the download.
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
    set(CUSTOMIZE_BUILD OFF CACHE BOOL "" FORCE)
    if(LUMBRA_ANDROID)
        set(PLATFORM "Android" CACHE STRING "" FORCE)
    elseif(LUMBRA_WEB)
        set(PLATFORM "Web" CACHE STRING "" FORCE)
    else()
        set(PLATFORM "Desktop" CACHE STRING "" FORCE)
    endif()
    # DOWNLOAD_EXTRACT_TIMESTAMP only exists from CMake 3.24; the Android SDK
    # ships CMake 3.22, which would mis-read it as part of URL_HASH.
    set(LUMBRA_RAYLIB_EXTRA_ARGS "")
    if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.24)
        set(LUMBRA_RAYLIB_EXTRA_ARGS DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    endif()
    FetchContent_Declare(
        raylib
        URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz
        URL_HASH SHA256=aea98ecf5bc5c5e0b789a76de0083a21a70457050ea4cc2aec7566935f5e258e
        ${LUMBRA_RAYLIB_EXTRA_ARGS})
    FetchContent_MakeAvailable(raylib)
    # raylib is third-party code: silence ITS warnings so ours stay visible.
    if(NOT MSVC)
        target_compile_options(raylib PRIVATE -w)
    endif()

    file(GLOB LUMBRA_GAME_SOURCES CONFIGURE_DEPENDS
         ${CMAKE_SOURCE_DIR}/src/platform/*.cpp
         ${CMAKE_SOURCE_DIR}/src/app/*.cpp
         ${CMAKE_SOURCE_DIR}/src/app/screens/*.cpp)

    if(LUMBRA_ANDROID)
        # On Android the game is a shared library loaded by NativeActivity.
        add_library(lumbra SHARED ${LUMBRA_GAME_SOURCES})
        target_compile_definitions(lumbra PRIVATE PLATFORM_ANDROID)
        # raylib compiles android_native_app_glue.c itself but keeps the header
        # path private; Haptics.cpp needs the header for struct android_app.
        target_include_directories(lumbra PRIVATE ${ANDROID_NDK}/sources/android/native_app_glue)
        # Keep the NativeActivity entry point that android_native_app_glue exports.
        target_link_options(lumbra PRIVATE -u ANativeActivity_onCreate)
        target_link_libraries(lumbra PRIVATE android log EGL GLESv2 OpenSLES)
    else()
        add_executable(lumbra ${LUMBRA_GAME_SOURCES})
    endif()

    target_link_libraries(lumbra PRIVATE lumbra_logic raylib)
    lumbra_set_warnings(lumbra)
    target_compile_definitions(lumbra PRIVATE LUMBRA_VERSION="${PROJECT_VERSION}")

    if(WIN32)
        # A GUI app on Windows: no console window in Release builds.
        set_target_properties(lumbra PROPERTIES WIN32_EXECUTABLE $<CONFIG:Release>)
        if(MSVC)
            target_link_options(lumbra PRIVATE $<$<CONFIG:Release>:/ENTRY:mainCRTStartup>)
        endif()
    endif()

    if(LUMBRA_WEB)
        set_target_properties(lumbra PROPERTIES SUFFIX ".html")
        target_link_options(lumbra PRIVATE
            -sUSE_GLFW=3 -sALLOW_MEMORY_GROWTH=1 -sASYNCIFY -sFORCE_FILESYSTEM=1
            --preload-file ${CMAKE_SOURCE_DIR}/assets@assets
            --shell-file ${CMAKE_SOURCE_DIR}/web/shell.html)
    elseif(NOT LUMBRA_ANDROID)
        # Copy assets next to the executable so ./build/lumbra finds them.
        # A separate ALL target (not POST_BUILD) so an edited level file is
        # copied on every build, even when no C++ changed. The assets are tiny.
        add_custom_target(lumbra_assets ALL
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                    ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:lumbra>/assets
            COMMENT "Copying assets next to the game")
    endif()
endif()

# -----------------------------------------------------------------------------
# Tests (doctest, header-only, fetched once: ~0.3 MB).
# -----------------------------------------------------------------------------
if(LUMBRA_BUILD_TESTS)
    enable_testing()
    FetchContent_Declare(
        doctest
        URL https://raw.githubusercontent.com/doctest/doctest/v2.4.12/doctest/doctest.h
        DOWNLOAD_NO_EXTRACT TRUE)
    FetchContent_MakeAvailable(doctest)

    file(GLOB LUMBRA_TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/tests/*.cpp)
    add_executable(lumbra_tests ${LUMBRA_TEST_SOURCES})
    target_include_directories(lumbra_tests PRIVATE ${doctest_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/tests)
    target_link_libraries(lumbra_tests PRIVATE lumbra_logic)
    target_compile_definitions(lumbra_tests PRIVATE
        LUMBRA_LEVEL_DIR="${CMAKE_SOURCE_DIR}/assets/levels"
        # Let doctest include <ostream> etc. itself (MSVC needs it to print string_view).
        DOCTEST_CONFIG_USE_STD_HEADERS)
    lumbra_set_warnings(lumbra_tests)
    add_test(NAME lumbra_tests COMMAND lumbra_tests)
endif()
