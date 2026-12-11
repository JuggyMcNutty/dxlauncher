# Android on arm64-v8a, Android 11 (API 30) or newer -- sourced by
# scripts/dx.sh. See README.md.
#
# Android starts Java, never a native program: SDL3's SDLActivity loads
# libSDL3.so and libmain.so, the engine, and calls its SDL_main. The app is
# an APK made here by the SDK's own tools (aapt2, javac, d8, zipalign,
# apksigner), no Gradle. The engine alone for now: no launcher program yet.
PORT_DESC="Android (arm64-v8a, API 30+): DXEngine as an app, cross-built by the NDK"
PORT_ENGINE=1
PORT_LAUNCHER=""
PORT_ENGINE_FILES="libmain.so DXEngine.pk3"

# The device, adb over Wi-Fi: its address and the port Wireless debugging
# shows, which changes whenever it restarts.
DEVICE=${DEVICE:-192.168.1.245:43185}
# The engine-alone app's id, debug-signed, never released (README.md).
ANDROID_APP_ID=io.github.juggymcnutty.dx.engine

# What the build takes, each a zip or tarball pinned by our own SHA256
# (Google's index gives SHA1 alone): the SDK's packages from
# dl.google.com/android/repository, as sdkmanager would unpack them, with
# no sdkmanager; the owner has accepted the SDK's licences. A JDK for
# javac, d8 and apksigner: Temurin's.
ANDROID_API=30                       # minSdk, the floor
ANDROID_TARGET_API=36                # targetSdk and the android.jar compiled against
ANDROID_BUILD_TOOLS=37.0.0
ANDROID_NDK=30.0.16248370            # r30, the current LTS
ANDROID_DL=https://dl.google.com/android/repository
ANDROID_PKGS=(
    # <folder under the SDK> <zip> <sha256> <a file it must hold>
    "platform-tools platform-tools_r37.0.3-linux.zip 214548146cadb2ca3508143d8a1d4be4c59de5bb837253e3ede89ed74cf450d1 adb"
    "build-tools/$ANDROID_BUILD_TOOLS build-tools_r37_linux.zip 01af179347cbcd9c208b7f8171f7b21f6dd1d2f85bcd15e88caa51d5d7b86060 aapt2"
    "platforms/android-$ANDROID_TARGET_API platform-36_r02.zip 37607369a28c5b640b3a7998868d45898ebcb777565a0e85f9acf36f29631d2e android.jar"
    "ndk/$ANDROID_NDK android-ndk-r30-linux.zip 753611f410d002cfcd3f3dc2ef49aad532089d3180b436c060a90bf0fcb64df2 build/cmake/android.toolchain.cmake"
)
JDK_NAME=jdk-17.0.21.1+2
JDK_FILE=OpenJDK17U-jdk_x64_linux_hotspot_17.0.21.1_2.tar.gz
JDK_URL=https://github.com/adoptium/temurin17-binaries/releases/download/jdk-17.0.21.1%2B2/$JDK_FILE
JDK_SHA256=0b0ac5eab6db6abaec68c9913bcddb31321e5da411c45073d520d9c125e6f7b4

ANDROID_SDK="$DX_DEPS/toolchains/android-sdk"
ANDROID_JDK="$DX_DEPS/toolchains/$JDK_NAME"
ANDROID_NDK_DIR="$ANDROID_SDK/ndk/$ANDROID_NDK"

# The SDK's tools, the JDK first on the path for them.
and_env() {
    export JAVA_HOME="$ANDROID_JDK"
    export ANDROID_HOME="$ANDROID_SDK"
    export PATH="$ANDROID_JDK/bin:$ANDROID_SDK/platform-tools:$ANDROID_SDK/build-tools/$ANDROID_BUILD_TOOLS:$PATH"
}

# and_unzip_into <zip> <dir> <path>: the zip's one top folder becomes <dir>,
# replacing it, and is refused unless it holds <path>; dx_unpack_into's
# way, for a zip, its files' modes kept (unzip, which tar is not for zips).
and_unzip_into() {
    local zip="$1" dir="$2" need="$3"
    mkdir -p "$(dirname "$dir")"
    local tmp; tmp="$(mktemp -d "$(dirname "$dir")/.unpack.XXXXXX")"
    unzip -q "$zip" -d "$tmp" || { rm -rf "$tmp"; die "$zip would not unzip"; }
    local top; top="$(ls "$tmp")"
    if [ -z "$top" ] || [ "$(printf '%s\n' "$top" | wc -l)" != 1 ] || [ ! -e "$tmp/$top/$need" ]; then
        rm -rf "$tmp"
        die "$zip holds no one folder with $need"
    fi
    rm -rf "$dir"
    mv "$tmp/$top" "$dir"
    rmdir "$tmp"
}

# The SDK's packages and the JDK, each unpacked once and stamped with what
# it was unpacked from (.dx-recipe), again whenever its pin moves.
and_sdk() {
    local entry dir file sha need zip
    command -v unzip >/dev/null || die "no unzip on this machine"
    for entry in "${ANDROID_PKGS[@]}"; do
        read -r dir file sha need <<<"$entry"
        if [ "$(cat "$ANDROID_SDK/$dir/.dx-recipe" 2>/dev/null)" = "$file $sha" ]; then
            say "present: $dir"
            continue
        fi
        zip="$(dx_fetch_cached "$file" "$ANDROID_DL/$file" "$sha")"
        say "unpacking $file ..."
        and_unzip_into "$zip" "$ANDROID_SDK/$dir" "$need"
        printf '%s %s\n' "$file" "$sha" > "$ANDROID_SDK/$dir/.dx-recipe"
    done
    if [ "$(cat "$ANDROID_JDK/.dx-recipe" 2>/dev/null)" = "$JDK_FILE $JDK_SHA256" ]; then
        say "present: $JDK_NAME"
    else
        local tar; tar="$(dx_fetch_cached "$JDK_FILE" "$JDK_URL" "$JDK_SHA256")"
        say "unpacking $JDK_FILE ..."
        dx_unpack_into "$tar" "$ANDROID_JDK" bin/javac
        printf '%s %s\n' "$JDK_FILE" "$JDK_SHA256" > "$ANDROID_JDK/.dx-recipe"
    fi
    and_env
    say "Android SDK: $ANDROID_SDK ($(adb version | head -n 1); NDK $ANDROID_NDK; $(javac -version 2>&1))"
}

port_deps() {
    # The launcher's vendored sources: SDL3's, which the engine's libSDL3.so
    # and the app's Java are built from, one version for both
    dx_fetch_src "$SRC/cmake/deps.lock" sdl3 freetype sdl3_ttf xmp_lite sqlite dxcontroller
    and_sdk
}
