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

# The launcher's version, the APK's name too (port.sh's and_version_name
# reads it from the build's version.txt): the build's date and the branch's
# commit, <date>-<sha8>, -dirty from a tree with changes. CMakeLists.txt's
# git describe would name the nearest tag, linux-aarch64's, which the branch
# began from: no Android launcher is tagged, its release the workspace's APK.
execute_process(COMMAND git describe --always --dirty --abbrev=8 --exclude=*
                WORKING_DIRECTORY "${DXL_ROOT}"
                OUTPUT_VARIABLE dxl_commit OUTPUT_STRIP_TRAILING_WHITESPACE
                ERROR_QUIET)
if(dxl_commit)
    string(TIMESTAMP dxl_date "%Y.%m.%d" UTC)
    set(DXL_VERSION "${dxl_date}-${dxl_commit}")
    file(WRITE "${CMAKE_BINARY_DIR}/version.txt" "${DXL_VERSION}\n")
endif()
