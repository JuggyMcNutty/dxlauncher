# PortMaster handhelds (aarch64): DXLauncher cross built with linux-aarch64's
# SDK (toolchain-c.cmake), at glibc 2.28 as every Linux build. SDL3, FreeType,
# SDL3_ttf and libxmp-lite are built in from cmake/deps.lock's sources: the
# programs need only the C library, and the launcher links none of the
# device's libraries. SDL3 draws by the firmware's display: a compositor's
# (Wayland: ROCKNIX), KMSDRM's (ArkOS, dArkOS, AmberELEC), or, on the TrimUI
# handhelds where neither is, this port's own driver (sdl3/: fb0 and the
# PowerVR EGL); each opened at run time, built against the sysroot's headers
# (fetch-sysroot.sh), which give the GPU probe its Vulkan and EGL headers too.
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
# SDL3 with this port's video driver first (sdl3/: fb0 and the PowerVR EGL,
# the TrimUI handhelds' only display path; it gives way where PowerVR's NULL
# window system is not), then Wayland and KMSDRM, each opened at run time;
# nothing a handheld cannot use: no X11, no desktop GL, no Vulkan, no udev,
# D-Bus or HIDAPI. A driver that fails shows as no window, not as an
# invisible one. ALSA and PipeWire are opened at run time; the pads are found
# by an inotify scan.
set(DXL_PORT_SDL3_DRIVER
    "${CMAKE_CURRENT_LIST_DIR}/sdl3/sdl3.cmake"
    "${CMAKE_CURRENT_LIST_DIR}/sdl3/SDL_fbvideo.c")
set(DXL_PORT_SDL3_ARGS
    -DSDL_VIDEO_DRIVER_PRIVATE=ON
    -DCMAKE_PROJECT_SDL3_INCLUDE=${CMAKE_CURRENT_LIST_DIR}/sdl3/sdl3.cmake
    -DSDL_UNIX_CONSOLE_BUILD=ON
    -DSDL_X11=OFF -DSDL_RPI=OFF -DSDL_ROCKCHIP=OFF
    -DSDL_WAYLAND=ON -DSDL_WAYLAND_SHARED=ON -DSDL_WAYLAND_LIBDECOR=OFF
    -DSDL_KMSDRM=ON -DSDL_KMSDRM_SHARED=ON
    -DSDL_OFFSCREEN=OFF -DSDL_DUMMYVIDEO=OFF
    -DSDL_OPENGL=OFF -DSDL_OPENGLES=ON -DSDL_VULKAN=OFF -DSDL_RENDER_VULKAN=OFF -DSDL_RENDER_GPU=OFF
    -DSDL_PULSEAUDIO=OFF -DSDL_PIPEWIRE=ON -DSDL_PIPEWIRE_SHARED=ON -DSDL_ALSA=ON -DSDL_ALSA_SHARED=ON
    -DSDL_LIBUDEV=OFF -DSDL_DBUS=OFF -DSDL_IBUS=OFF -DSDL_HIDAPI=OFF)
