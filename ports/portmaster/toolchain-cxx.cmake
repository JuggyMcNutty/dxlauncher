# Cross-compile C++20 for PortMaster's aarch64 handhelds: the engine
# (engine.cmake).
#
# The launcher's toolchain (toolchain-c.cmake), Godot's Buildroot SDK
# godot-2023.08.x-4: GCC 13.2 on glibc 2.28. A file of its own for the
# engine's link: libstdc++ and libgcc static, our sysroot's libraries found
# for it, and pkg-config on that sysroot alone.
#
# libstdc++ and libgcc are linked statically: the SDK's libstdc++ is 6.0.32
# (GLIBCXX_3.4.32), the firmwares' are older (the Smart Pro's 6.0.28).
#
# SDL2 is linked by its soname, each firmware's own at run time, against
# TrimUI's SDK's 2.26.1: the oldest SDL2 the engine must run on
# (fetch-sysroot.sh). The SDK's libraries were built against a newer glibc
# than 2.28, so the link ignores what shared libraries leave undefined; the
# engine's own references stay at or below 2.28 (scripts/check-abi.sh).
# Linked for pages of 64 KiB, as the launcher's programs are (port.cmake).

set(CMAKE_SYSTEM_NAME      Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

get_filename_component(DXL_ROOT "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
set(PM_TOOLCHAIN "${DXL_ROOT}/deps/toolchains/aarch64-godot-linux-gnu_sdk-buildroot-2023.08.x-4")
set(PM_SYSROOT   "${DXL_ROOT}/deps/sysroots/portmaster")

if(NOT EXISTS "${PM_TOOLCHAIN}/bin/aarch64-godot-linux-gnu-g++")
    message(FATAL_ERROR "toolchain missing -- run scripts/dx.sh deps portmaster")
endif()

set(CMAKE_C_COMPILER   "${PM_TOOLCHAIN}/bin/aarch64-godot-linux-gnu-gcc")
set(CMAKE_CXX_COMPILER "${PM_TOOLCHAIN}/bin/aarch64-godot-linux-gnu-g++")
set(CMAKE_AR      "${PM_TOOLCHAIN}/bin/aarch64-godot-linux-gnu-ar"      CACHE FILEPATH "")
set(CMAKE_RANLIB  "${PM_TOOLCHAIN}/bin/aarch64-godot-linux-gnu-ranlib"  CACHE FILEPATH "")
set(CMAKE_STRIP   "${PM_TOOLCHAIN}/bin/aarch64-godot-linux-gnu-strip"   CACHE FILEPATH "")
set(CMAKE_OBJDUMP "${PM_TOOLCHAIN}/bin/aarch64-godot-linux-gnu-objdump" CACHE FILEPATH "")

set(CMAKE_SYSROOT "${PM_TOOLCHAIN}/aarch64-godot-linux-gnu/sysroot")

set(CMAKE_C_FLAGS_INIT   "-mcpu=cortex-a53")
set(CMAKE_CXX_FLAGS_INIT "-mcpu=cortex-a53")
set(CMAKE_EXE_LINKER_FLAGS_INIT
    "-static-libstdc++ -static-libgcc -Wl,-z,max-page-size=65536 -L${PM_SYSROOT}/lib -Wl,-rpath-link,${PM_SYSROOT}/lib -Wl,--unresolved-symbols=ignore-in-shared-libs")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "${CMAKE_EXE_LINKER_FLAGS_INIT}")

# SDL2, EGL, GLES, OpenAL and Vulkan headers and libraries from our sysroot,
# never the host's.
include_directories(SYSTEM "${PM_SYSROOT}/include")
list(APPEND CMAKE_FIND_ROOT_PATH "${PM_SYSROOT}")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

# pkg-config resolves against our sysroot alone: not the host's /usr, nor
# the SDK's sysroot, whose glib and fontconfig DXWidgets would take.
set(ENV{PKG_CONFIG_LIBDIR}      "${PM_SYSROOT}/lib/pkgconfig")
set(ENV{PKG_CONFIG_SYSROOT_DIR} "${PM_SYSROOT}")
set(ENV{PKG_CONFIG_PATH}        "")
