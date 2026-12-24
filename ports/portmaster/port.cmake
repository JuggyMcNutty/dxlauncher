# PortMaster handhelds (aarch64): DXLauncher cross built with linux-aarch64's
# SDK (toolchain-c.cmake), at glibc 2.28 as every Linux build. SDL3, FreeType,
# SDL3_ttf and libxmp-lite are built in from cmake/deps.lock's sources: the
# programs need only the C library, and the launcher links none of the
# device's libraries. SDL3 takes its window, its OpenGL ES and its pads from
# the device's own SDL2, by this port's drivers (sdl3/), so that it draws
# wherever the engine does; the sysroot (fetch-sysroot.sh) gives it ALSA's,
# PipeWire's and OpenGL ES's headers, and the GPU probe its Vulkan and EGL.
# Every program is linked for pages of 64 KiB, as linux-aarch64's are, the
# SDK the same and its linker's 16 KiB the luck of each build's layout on a
# kernel of larger pages: harmless at the device's 4 KiB, and one rule for
# every aarch64 program scripts/check-abi.sh reads (bugs.md LPORT.11).
set(DXL_PORT_LINK_OPTIONS "LINKER:-z,max-page-size=65536")
set(DXL_PORT_SYSROOT      "${DXL_ROOT}/deps/sysroots/portmaster")
set(DXL_PORT_GLIBC_MAX    2.28)
set(DXL_PORT_INCLUDE_DIRS "${DXL_PORT_SYSROOT}/include")
set(DXL_PORT_DEPS_DEFAULT vendored)
# The SDK's .pc files in lib/pkgconfig, Debian's in usr/: pkg-config puts the
# sysroot before each -I and -L.
set(DXL_PORT_DEPS_ENV
    "PKG_CONFIG_LIBDIR=${DXL_PORT_SYSROOT}/lib/pkgconfig:${DXL_PORT_SYSROOT}/usr/lib/aarch64-linux-gnu/pkgconfig:${DXL_PORT_SYSROOT}/usr/share/pkgconfig"
    "PKG_CONFIG_SYSROOT_DIR=${DXL_PORT_SYSROOT}")
set(DXL_PORT_DEPS_C_FLAGS "-mcpu=cortex-a53 -I${DXL_PORT_SYSROOT}/usr/include/aarch64-linux-gnu")
# SDL3 with this port's video and joystick drivers alone (sdl3/): the
# device's own SDL2, opened at run time. HAVE_LINUX_INPUT_H off leaves out
# SDL3's own joystick driver, which would find each pad a second time and
# number its buttons otherwise. Nothing else a handheld cannot use: no
# desktop GL, no Vulkan, no udev, D-Bus or HIDAPI. A driver that fails shows
# as no window, not as an invisible one. ALSA and PipeWire are opened at run
# time.
set(DXL_PORT_SDL3_DRIVER
    "${CMAKE_CURRENT_LIST_DIR}/sdl3/sdl3.cmake"
    "${CMAKE_CURRENT_LIST_DIR}/sdl3/SDL_sdl2.c")
set(DXL_PORT_SDL3_ARGS
    -DSDL_VIDEO_DRIVER_PRIVATE=ON -DSDL_JOYSTICK_PRIVATE=ON -DHAVE_LINUX_INPUT_H=OFF
    -DCMAKE_PROJECT_SDL3_INCLUDE=${CMAKE_CURRENT_LIST_DIR}/sdl3/sdl3.cmake
    -DSDL_UNIX_CONSOLE_BUILD=ON
    -DSDL_X11=OFF -DSDL_RPI=OFF -DSDL_ROCKCHIP=OFF -DSDL_WAYLAND=OFF -DSDL_KMSDRM=OFF
    -DSDL_OFFSCREEN=OFF -DSDL_DUMMYVIDEO=OFF
    -DSDL_OPENGL=OFF -DSDL_OPENGLES=ON -DSDL_VULKAN=OFF -DSDL_RENDER_VULKAN=OFF -DSDL_RENDER_GPU=OFF
    -DSDL_PULSEAUDIO=OFF -DSDL_PIPEWIRE=ON -DSDL_PIPEWIRE_SHARED=ON -DSDL_ALSA=ON -DSDL_ALSA_SHARED=ON
    -DSDL_LIBUDEV=OFF -DSDL_DBUS=OFF -DSDL_IBUS=OFF -DSDL_HIDAPI=OFF)
