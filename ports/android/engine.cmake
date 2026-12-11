# Initial cache for the engine on Android (scripts/engine.sh build): by the
# NDK (toolchain-cxx.cmake), from DXEngine's android branch
# (DXEngine-android/), into libmain.so, which SDL3's activity loads, beside
# DXEngine.pk3.
#
# SDL3's window, pads and sound (DXE_AUDIO_SDL3), its libSDL3.so built by
# port_deps into deps/prefix/android. X11, Wayland and SDL2 are not
# Android's.

# FORCE: this file is the truth, re-applied on every configure (an initial
# cache alone never overrides a value already in an existing build).
set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_LIST_DIR}/toolchain-cxx.cmake" CACHE FILEPATH "" FORCE)
set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
set(ENABLE_SDL2    OFF CACHE BOOL "" FORCE)
set(ENABLE_SDL3    ON  CACHE BOOL "" FORCE)
set(ENABLE_X11     OFF CACHE BOOL "" FORCE)
set(ENABLE_WAYLAND OFF CACHE BOOL "" FORCE)
set(DXE_AUDIO_SDL3 ON  CACHE BOOL "" FORCE)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON CACHE BOOL "" FORCE)
