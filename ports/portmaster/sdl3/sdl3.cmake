# Included by SDL3's project() (CMAKE_PROJECT_SDL3_INCLUDE, port.cmake): adds
# this port's video and joystick drivers, SDL_sdl2.c, to the static library
# once SDL3's own CMakeLists.txt has made it. SDL_VIDEO_DRIVER_PRIVATE and
# SDL_JOYSTICK_PRIVATE put them in SDL's lists (PRIVATE_bootstrap,
# SDL_PRIVATE_JoystickDriver), the latter with pad mappings of its own, which
# this port has none of. A deferred call's arguments are read as it runs, so
# the path is kept in a variable of its own.
set(DXL_SDL3_SDL2 "${CMAKE_CURRENT_LIST_DIR}/SDL_sdl2.c")
cmake_language(DEFER CALL target_sources SDL3-static PRIVATE "${DXL_SDL3_SDL2}")
cmake_language(DEFER CALL target_compile_definitions SDL3-static PRIVATE "SDL_PRIVATE_GAMEPAD_DEFINITIONS=")
