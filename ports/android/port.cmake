# Android, arm64-v8a, API 30 (the android preset, toolchain-c.cmake: the
# NDK's). DXLauncher is the app's first activity: SDL3's, its main the
# launcher's, built as libdxlauncher.so, which port.sh's port_stage puts in
# the APK beside the engine's libmain.so (README.md). The platform's code is
# POSIX's but where Android's own differs (src/platform/android/).
set(DXL_OS android)

# SDL3 is the one libSDL3.so the engine and the app's Java are built with
# (port.sh's port_deps, deps/prefix/android); FreeType, SDL3_ttf and
# libxmp-lite are built here from cmake/deps.lock's sources, static.
set(DXL_PORT_DEPS_DEFAULT vendored)
set(DXL_PORT_SDL3_PREFIX "${DXL_ROOT}/deps/prefix/android")
set(DXL_PORT_SDL3_LIB libSDL3.so)
# bionic has dl, pthread and rt in its C library; the log for logcat.
set(DXL_PORT_SYSTEM_LIBS m dl log android)
set(DXL_PORT_LINK_OPTIONS "LINKER:-z,max-page-size=16384")

# No desktop, a pad the way in: the big screen alone (src/screens/window.c),
# DXController always on, as the Xbox 360's (src/core/dxcontroller.c).
add_compile_definitions(DXL_DXC_ALWAYS)
set(DXL_PLACES src/core/finder_places_android.c)
