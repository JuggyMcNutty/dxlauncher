#!/usr/bin/env bash
# The launcher's UI tests on this port's SDL3 drivers (sdl3/SDL_sdl2.c), on a
# PC: the launcher built for it with the package's SDL3, so its window, its
# OpenGL ES and its pads are an SDL2's, the PC's own, on an X display of the
# run's (Xvfb): nothing is shown, and no device is needed.
#
#   ports/portmaster/tools/driver-test.sh [<width>x<height>]      (1280x720)
#
# SDL2=<folder> takes the libSDL2-2.0.so.0 in it, another release's, for the
# PC's. SDL3 has HIDAPI here, which the package leaves out: the scripts'
# virtual pads are built with it. On a display of 480 lines or fewer
# test_ui_scripts_first fails: its defaults are a taller panel's.
set -euo pipefail

src="$(cd "$(dirname "$0")/../../.." && pwd)"
size="${1:-1280x720}"
b="$src/build/portmaster/driver-test"
d="$src/ports/portmaster/sdl3"
command -v Xvfb >/dev/null || { echo "driver-test.sh wants Xvfb" >&2; exit 1; }
mkdir -p "$b"

# The package's SDL3 options, from port.cmake itself
printf 'include("%s")\nmessage("${DXL_PORT_SDL3_ARGS}")\n' "$src/ports/portmaster/port.cmake" > "$b/args.cmake"
args="$(cmake -P "$b/args.cmake" 2>&1)"
cmake -S "$src" -B "$b/build" -DCMAKE_BUILD_TYPE=Release -DDXL_PORT=linux-x86_64 -DDXL_PORT_DEPS=vendored \
    "-DDXL_PORT_SDL3_ARGS=$args;-DSDL_HIDAPI=ON" "-DDXL_PORT_SDL3_DRIVER=$d/sdl3.cmake;$d/SDL_sdl2.c" >/dev/null
cmake --build "$b/build" -j"$(nproc)"

# Xvfb names a free display itself. Its RandR is off: it gives 1280x1024
# whatever the screen's size.
Xvfb -displayfd 1 -screen 0 "${size}x24" -extension RANDR -nolisten tcp > "$b/display" 2> "$b/xvfb.log" &
trap 'kill %1' EXIT
for _ in $(seq 50); do [ -s "$b/display" ] && break; sleep 0.1; done
[ -s "$b/display" ] || { cat "$b/xvfb.log" >&2; exit 1; }

unset WAYLAND_DISPLAY SDL_VIDEODRIVER
DISPLAY=":$(< "$b/display")"
export DISPLAY DXL_UI_ON_DESK=1 LIBGL_ALWAYS_SOFTWARE=1
[ -z "${SDL2:-}" ] || export LD_LIBRARY_PATH="$SDL2"
ctest --test-dir "$b/build" -L ui -j"$(nproc)" --output-on-failure
