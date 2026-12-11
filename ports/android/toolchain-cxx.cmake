# Android, arm64-v8a, API 30 (port.sh's ANDROID_API): the NDK's own
# toolchain file, the NDK port_deps unpacked into deps/toolchains/android-sdk,
# and what port_deps builds for the device -- SDL3 -- found in
# deps/prefix/android. The C++ runtime the NDK's shared one, one copy in the
# app for every library of ours; libraries linked for pages of 16 KiB, which
# newer devices need and older ones take.
set(_and_sdk "${CMAKE_CURRENT_LIST_DIR}/../../deps/toolchains/android-sdk")
file(GLOB _and_ndk LIST_DIRECTORIES true "${_and_sdk}/ndk/*")
list(LENGTH _and_ndk _and_ndks)
if(NOT _and_ndks EQUAL 1 OR NOT EXISTS "${_and_ndk}/build/cmake/android.toolchain.cmake")
    message(FATAL_ERROR "not one NDK in ${_and_sdk}/ndk -- scripts/dx.sh deps android")
endif()
set(ANDROID_ABI arm64-v8a)
set(ANDROID_PLATFORM android-30)
set(ANDROID_STL c++_shared)
include("${_and_ndk}/build/cmake/android.toolchain.cmake")
set(CMAKE_SHARED_LINKER_FLAGS_INIT "${CMAKE_SHARED_LINKER_FLAGS_INIT} -Wl,-z,max-page-size=16384")
list(APPEND CMAKE_FIND_ROOT_PATH "${CMAKE_CURRENT_LIST_DIR}/../../deps/prefix/android")
