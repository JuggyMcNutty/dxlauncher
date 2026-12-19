# Initial cache for DXEngine on PortMaster's handhelds (scripts/engine.sh build).
#
# SDL2 only, each firmware's own at run time: every PortMaster firmware
# ships its own patched SDL2, its one display path for a program, and
# PortMaster's rules are that a port takes it. No X11, no Wayland window of
# the engine's own, no desktop GL. The toolchain links libstdc++ statically
# and keeps every symbol at or below glibc 2.28.

# FORCE: this file is the truth, re-applied on every configure (an initial
# cache alone never overrides a value already in an existing build).
set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_LIST_DIR}/toolchain-cxx.cmake" CACHE FILEPATH "" FORCE)
set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
set(ENABLE_SDL3    OFF CACHE BOOL "" FORCE)
set(ENABLE_SDL2    ON  CACHE BOOL "" FORCE)
set(ENABLE_X11     OFF CACHE BOOL "" FORCE)
set(ENABLE_WAYLAND OFF CACHE BOOL "" FORCE)
# Fullscreen as a borderless window covering the display: TrimUI's vendor SDL2
# deadlocks switching a GL window with SDL_SetWindowFullscreen; under KMSDRM
# every window covers the display either way.
set(DXE_SDL2_BORDERLESS_FULLSCREEN ON CACHE BOOL "" FORCE)
