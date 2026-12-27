# Android on arm64-v8a, Android 11 (API 30) or newer -- sourced by
# scripts/dx.sh. See README.md.
#
# Android starts Java, never a native program: SDL3's SDLActivity loads
# libSDL3.so and the activity's library and calls its SDL_main. The app is
# DXLauncher, its first activity (libdxlauncher.so), and the engine in a
# second process of the app (libmain.so); an APK made here by the SDK's own
# tools (aapt2, javac, d8, zipalign, apksigner), no Gradle.
PORT_DESC="Android (arm64-v8a, API 30+): DXLauncher and DXEngine as one app, cross-built by the NDK"
PORT_ENGINE=1
PORT_LAUNCHER="libdxlauncher.so"
PORT_ENGINE_FILES="libmain.so DXEngine.pk3"

# The device, adb over Wi-Fi: its mDNS name, which adb connects to at
# whatever port Wireless debugging has (README.md, Build and run), or an
# address:port.
DEVICE=${DEVICE:-adb-MQ66142509142584-k4taB7._adb-tls-connect._tcp}
# The app's id, permanent, as its release key is (CI signs with that one; a
# build here signs with a debug key). The engine-alone app's,
# io.github.juggymcnutty.dx.engine, is gone with the launcher.
ANDROID_APP_ID=io.github.juggymcnutty.dx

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
    dx_fetch_src "$SRC/cmake/deps.lock" sdl3 freetype sdl3_ttf xmp_lite sqlite dxcontroller lzma_sdk zlib
    and_sdk
}

# SDL3, cmake/deps.lock's, built by the NDK into deps/prefix/android, shared
# (libSDL3.so, as SDL means it on Android), for pages of 16 KiB; its Java
# from the same tarball, kept beside it (share/sdl3-java/), so the two are
# one version. Again whenever the version, the NDK or the flags move.
AND_PREFIX="$DX_DEPS/prefix/android"
and_cmake_args() {
    printf '%s\n' -G Ninja -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_DIR/build/cmake/android.toolchain.cmake" \
        -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-$ANDROID_API -DANDROID_STL=c++_shared \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_SHARED_LINKER_FLAGS=-Wl,-z,max-page-size=16384
}
and_sdl3() {
    local lock="$SRC/cmake/deps.lock" ver file args
    ver=$(awk '$1 == "sdl3" { print $2 }' "$lock")
    file=$(awk '$1 == "sdl3" { print $3 }' "$lock")
    mapfile -t args < <(and_cmake_args)
    local recipe="SDL3 $ver, NDK $ANDROID_NDK, ${args[*]##*/}"
    if [ "$(cat "$AND_PREFIX/.dx-sdl3" 2>/dev/null)" = "$recipe" ]; then
        say "SDL3 $ver present: $AND_PREFIX"
        return 0
    fi
    say "building SDL3 $ver by the NDK ..."
    (
        t="$(mktemp -d)"
        trap 'rm -rf "$t"' EXIT
        tar -C "$t" -xzf "$DX_DEPS/cache/src/$file"
        cmake -S "$t/SDL3-$ver" -B "$t/build" "${args[@]}" -DCMAKE_INSTALL_PREFIX="$AND_PREFIX" \
            -DCMAKE_INSTALL_LIBDIR=lib -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TESTS=OFF \
            -DSDL_EXAMPLES=OFF -DSDL_TEST_LIBRARY=OFF >"$t/configure.log" 2>&1 ||
            { tail -30 "$t/configure.log" >&2; die "SDL3 would not configure"; }
        cmake --build "$t/build" -j"$(nproc)" >"$t/build.log" 2>&1 ||
            { tail -30 "$t/build.log" >&2; die "SDL3 would not build"; }
        rm -rf "$AND_PREFIX"
        cmake --install "$t/build" >/dev/null
        mkdir -p "$AND_PREFIX/share/sdl3-java"
        cp -a "$t/SDL3-$ver/android-project/app/src/main/java/." "$AND_PREFIX/share/sdl3-java/"
        cp "$t/SDL3-$ver/LICENSE.txt" "$AND_PREFIX/share/sdl3-java/SDL3-LICENSE.txt"
    ) || exit 1
    printf '%s\n' "$recipe" > "$AND_PREFIX/.dx-sdl3"
    say "SDL3 $ver built: $AND_PREFIX"
}

# The C++ runtime the NDK gives, shared: one copy in the app for every
# library of ours that has C++ (the engine's, OpenAL Soft's if it comes).
and_libcxx() {
    printf '%s\n' "$ANDROID_NDK_DIR/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/lib/aarch64-linux-android/libc++_shared.so"
}

port_deps() {
    # The launcher's vendored sources: SDL3's, which the engine's libSDL3.so
    # and the app's Java are built from, one version for both
    dx_fetch_src "$SRC/cmake/deps.lock" sdl3 freetype sdl3_ttf xmp_lite sqlite dxcontroller lzma_sdk zlib
    and_sdk
    and_sdl3
    [ "${1:-}" != --sdltest ] || and_sdltest_run "${2:-20}"
}

# The APK's version: its code the build's time, minutes since 2026, which
# rises with each build as an update needs, a shallow checkout's too (CI's);
# its name the launcher's own version, which the launcher's build writes
# (port.cmake: the build's date and the launcher's commit, <date>-<sha8>),
# the same made here where there is no launcher build.
and_version_code() { echo $(( ($(date -u +%s) - 1767225600) / 60 )); }
and_version_name() {
    local c d
    if [ -s "$LAUNCHER_BUILD/version.txt" ]; then
        cat "$LAUNCHER_BUILD/version.txt"
        return
    fi
    c="$(git -C "$SRC" rev-parse --short=8 HEAD 2>/dev/null || echo unknown)"
    d="$(date -u +%Y.%m.%d)"
    printf '%s-%s\n' "$d" "$c"
}

# apk <out> <libs dir> [assets dir]: tools/apk.sh with the port's pins.
and_apk() {
    and_env
    ANDROID_SDK="$ANDROID_SDK" ANDROID_BUILD_TOOLS="$ANDROID_BUILD_TOOLS" ANDROID_API="$ANDROID_API" \
    ANDROID_TARGET_API="$ANDROID_TARGET_API" SDL3_JAVA="$AND_PREFIX/share/sdl3-java" \
    APK_ID="${APK_ID:-$ANDROID_APP_ID}" APK_LABEL="${APK_LABEL:-Deus Ex}" \
    APK_VERSION_CODE="${APK_VERSION_CODE:-$(and_version_code)}" APK_VERSION_NAME="${APK_VERSION_NAME:-$(and_version_name)}" \
    APK_KEYSTORE="$DX_DEPS/android-debug.keystore" "$PORT_DIR/tools/apk.sh" "$@"
}

# adb at the device, connected again first: a pairing lasts, a port does not.
and_adb() {
    and_env
    adb connect "$DEVICE" >/dev/null 2>&1 || true
    adb -s "$DEVICE" "$@"
}

# The chain alone, before the engine: tools/sdltest.c as libmain.so, in an
# APK of its own id, built into build/android/sdltest/.
and_sdltest() {
    local d="$BUILD/sdltest" cc
    cc="$ANDROID_NDK_DIR/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android$ANDROID_API-clang"
    rm -rf "$d"; mkdir -p "$d/lib"
    "$cc" -O2 -Wall -Wextra -fPIC -shared -Wl,-z,max-page-size=16384 -I"$AND_PREFIX/include" \
        -o "$d/lib/libmain.so" "$PORT_DIR/tools/sdltest.c" -L"$AND_PREFIX/lib" -lSDL3
    cp "$AND_PREFIX/lib/libSDL3.so" "$(and_libcxx)" "$d/lib/"
    APK_ID="$ANDROID_APP_ID.sdltest" APK_LABEL="DX SDL test" APK_LAUNCHER=0 and_apk "$d/sdltest.apk" "$d/lib"
    say "built $d/sdltest.apk"
}

# The chain's test, run from scripts/dx.sh deps android --sdltest [seconds]:
# no engine build or stage needed. Builds, installs and starts it, and
# prints its log once it has run its seconds (20 if none).
and_sdltest_run() {
    local secs="${1:-20}"
    and_sdltest
    and_adb install -r "$BUILD/sdltest/sdltest.apk"
    and_adb logcat -c
    and_adb shell am start -W -n "$ANDROID_APP_ID.sdltest/io.github.juggymcnutty.dx.DXActivity" \
        --esa args "$secs"
    sleep "$((secs + 3))"
    and_adb logcat -d -s SDL SDL/APP DEBUG AndroidRuntime libc | tail -n 80
}

# The staged app keeps the launcher's install (libdxlauncher.so, libdxlcli.so,
# data/) and the engine's files as stage copies them, which scripts/dx.sh
# check and run look for, and the APK made of them, DeusEx.apk: the
# libraries stripped (the builds keep their debug information, which addr2line
# reads from build/android/engine's and the launcher's build), libSDL3.so and
# libc++_shared.so beside them; the launcher's data/ and DXEngine.pk3
# assets, which the activities copy out; the notices in the assets'
# licenses/. The APK's inputs in build/android/apk.
port_stage() {
    local in="$BUILD/apk" strip f
    strip="$ANDROID_NDK_DIR/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip"
    rm -rf "$in"
    mkdir -p "$in/lib" "$in/assets/licenses"
    for f in libmain.so libdxlauncher.so libdxlcli.so; do
        "$strip" --strip-unneeded -o "$in/lib/$f" "$APP/$f"
    done
    cp "$AND_PREFIX/lib/libSDL3.so" "$(and_libcxx)" "$in/lib/"
    cp "$APP/DXEngine.pk3" "$in/assets/"
    cp -a "$APP/data" "$in/assets/data"
    # The launcher's defaults for a profile's Settings.json, the device's
    # (apk/engine-settings.json) over the branch's own (data/, which its
    # host tests read): a new profile plays Vulkan without multisampling, the
    # scene at the device's render scale
    python3 -I - "$APP/data/engine-settings.json.default" "$PORT_DIR/apk/engine-settings.json" \
        "$in/assets/data/engine-settings.json.default" <<'PY'
import json, sys
base, over, out = sys.argv[1:]
d = json.load(open(base))
for section, keys in json.load(open(over)).items():
    d.setdefault(section, {}).update(keys)
json.dump(d, open(out, 'w'), indent=4)
open(out, 'a').write('\n')
PY
    cp "$APP/THIRD-PARTY.md" "$in/assets/licenses/"
    # The engine's settings at a first start (apk/engine-settings.json, the
    # README's Performance), which DXActivity seeds Settings.json from; the
    # launcher's data/ takes them over with the launcher
    cp "$PORT_DIR/apk/engine-settings.json" "$in/assets/engine-settings.json.default"
    cp "$APP/DXEngine-LICENSE.md" "$AND_PREFIX/share/sdl3-java/SDL3-LICENSE.txt" "$in/assets/licenses/"
    # libc++_shared.so's notice, the NDK toolchain's (LLVM's, Apache 2.0 with
    # LLVM Exceptions)
    cp "$ANDROID_NDK_DIR/NOTICE.toolchain" "$in/assets/licenses/NDK-toolchain-NOTICE.txt"
    # The app's icon, the launcher's own (src/ui/icon.c) at each density
    # Android takes, by the host build's dxl-shots
    local shots="$SRC/build/linux-x86_64/launcher/dxl-shots" d
    [ -x "$shots" ] || (cd "$SRC" && cmake --preset linux-x86_64 >/dev/null &&
        cmake --build --preset linux-x86_64 --target dxl-shots -j"$(nproc)" >/dev/null) ||
        die "no host dxl-shots for the icon"
    mkdir -p "$in/icons"
    for d in mdpi:48 hdpi:72 xhdpi:96 xxhdpi:144 xxxhdpi:192; do
        "$shots" --icon="${d#*:}" "$in/icons/${d%:*}.png" || die "no icon at ${d#*:} px"
    done
    APK_ICONS="$in/icons" APK_LAUNCHER=1 and_apk "$APP/DeusEx.apk" "$in/lib" "$in/assets"
}

# The game's own folders, from the gamefiles/ beside the repositories, as
# the Xbox 360's deploy sends them: not the IDA databases, logs or the
# engine's own inis there.
AND_GAME_FOLDERS="Help Maps Music Sounds System Textures"
AND_GAME_DIR=/sdcard/Games/DeusEx

# deploy [--game] [--run]: the staged APK installed, All-files access given
# to it (appops; a player grants it in Settings); --game pushes the player's
# game too, into AND_GAME_DIR (once, 750 MB); --run starts it after.
port_deploy() {
    local game=0 run=0 a
    for a in "$@"; do
        case "$a" in
            --game) game=1 ;;
            --run)  run=1 ;;
            *) die "deploy takes --game and --run, not '$a'" ;;
        esac
    done
    # The engine-alone app removed, where a device still has it
    and_adb uninstall "$ANDROID_APP_ID.engine" >/dev/null 2>&1 || true
    and_adb install -r "$APP/DeusEx.apk"
    and_adb shell appops set "$ANDROID_APP_ID" MANAGE_EXTERNAL_STORAGE allow
    if [ "$game" = 1 ]; then
        local g="$DX_ROOT/gamefiles" d t
        [ -f "$g/System/DeusEx.exe" ] || die "no Deus Ex in $g (no System/DeusEx.exe)"
        # Hard links, on the game's own file system: the push's tree in build/
        t="$BUILD/game-push"
        rm -rf "$t"
        for d in $AND_GAME_FOLDERS; do
            mkdir -p "$t/$d"
            find "$g/$d" -maxdepth 1 -type f ! -name '*.i64' ! -name '*.id[012]' ! -name '*.nam' \
                ! -name '*.til' ! -name '*.log' ! -name 'DXE-*.ini' ! -name '*.crash-*' \
                -exec cp -l {} "$t/$d/" \;
        done
        and_adb shell mkdir -p "$AND_GAME_DIR"
        and_adb push --sync "$t/." "$AND_GAME_DIR/"
        rm -rf "$t"
    fi
    [ "$run" = 0 ] || port_run
}

# The engine's process, the app's ":game" (DXActivity's, the manifest's).
AND_GAME_PROC="$ANDROID_APP_ID:game"

# run [--launcher | engine words]: the engine started by itself, its words the
# given ones, by default the game in AND_GAME_DIR, its log (logcat's DXEngine
# and SDL lines) printed until it ends; --launcher starts the app as the home
# screen does, DXLauncher first, and prints the launcher's and the game's
# lines until it is stopped (Ctrl-C).
port_run() {
    if [ "${1:-}" = --launcher ]; then
        and_adb shell am force-stop "$ANDROID_APP_ID"
        and_adb logcat -c
        and_adb shell am start -W -n "$ANDROID_APP_ID/io.github.juggymcnutty.dx.DXLauncherActivity"
        exec "$ANDROID_SDK/platform-tools/adb" -s "$DEVICE" logcat -v time -s DXLauncher DXEngine SDL SDL/APP DXActivity DEBUG AndroidRuntime libc
    fi
    local words=("$@") joined w
    [ "${#words[@]}" -gt 0 ] || words=("$AND_GAME_DIR")
    joined=""
    for w in "${words[@]}"; do
        case "$w" in *,*) die "a word with a comma does not pass through am start's --esa: '$w'" ;; esac
        joined="${joined:+$joined,}$w"
    done
    and_adb shell am force-stop "$ANDROID_APP_ID"
    and_adb logcat -c
    and_adb shell am start -W -n "$ANDROID_APP_ID/io.github.juggymcnutty.dx.DXActivity" --esa args "$joined"
    local pid=""
    for w in $(seq 1 20); do
        pid="$(and_adb shell pidof "$AND_GAME_PROC" 2>/dev/null | tr -d '\r' || true)"
        [ -z "$pid" ] || break
        sleep 0.5
    done
    [ -n "$pid" ] || { and_adb logcat -d | tail -n 60; die "the app did not start"; }
    and_adb logcat -v time --pid="$pid" -s DXEngine SDL SDL/APP DXActivity DEBUG AndroidRuntime libc &
    local cat=$!
    # The engine's end is SDL's "Finished main function", or the process gone
    # (a crash): Android keeps a finished app's process cached, and adb's
    # shell may not signal it (kill -0 is refused); stopped after
    while [ "$(and_adb shell pidof "$AND_GAME_PROC" 2>/dev/null | tr -d '\r')" = "$pid" ] &&
        ! and_adb logcat -d --pid="$pid" -s SDL 2>/dev/null | grep -q 'Finished main function'; do
        sleep 2
    done
    sleep 1
    kill "$cat" 2>/dev/null || true
    and_adb shell am force-stop "$ANDROID_APP_ID"
    and_adb logcat -d -s DEBUG AndroidRuntime | tail -n 60
}

# profile [seconds] [label] [map]: the map, Liberty Island by default, played
# from its start by --url, the player taking no damage, with the engine's
# stat fps on from 60 s and its frame shot <seconds> (30) after, then its end;
# as the Xbox 360's profile. Its own folder and the game's inis the app's
# (DXActivity's XDG_CONFIG_HOME), the timeline beside the game, removed after.
# The shot, which the engine writes into the game's System folder (no
# --userdir), its stat line the mean of the 32 frames before it, and the log
# land in build/android/profile/<label>-*. PROFILE_ENV's NAME=VALUE words are
# the engine's --env= words.
port_profile() {
    local secs="${1:-30}" label="${2:-profile}" map="${3:-01_NYC_UNATCOIsland}"
    local out="$BUILD/profile" tl="$AND_GAME_DIR/profile-timeline.txt"
    local shots="$AND_GAME_DIR/System" envwords=() word
    mkdir -p "$out"
    for word in ${PROFILE_ENV:-}; do envwords+=("--env=$word"); done
    printf 'start 5 set DeusExPlayer ReducedDamageType All\nstart 45 set DeusExPlayer ReducedDamageType All\nstart 60 stat fps\nstart %d shot\nstart %d exit\n' \
        $((60 + secs)) $((60 + secs + 3)) > "$out/$label-timeline.txt"
    and_adb push "$out/$label-timeline.txt" "$tl" >/dev/null
    # PROFILE_SETTINGS names a Settings.json for the run, the engine's own
    # put back after; none, the one there stands (the engine's defaults
    # where it has none)
    local cfg="files/config/DXEngine/Settings.json" kept=""
    if [ -n "${PROFILE_SETTINGS:-}" ]; then
        kept="$(and_adb shell run-as "$ANDROID_APP_ID" cat "$cfg" 2>/dev/null || true)"
        and_adb push "$PROFILE_SETTINGS" /data/local/tmp/dx-settings.json >/dev/null
        and_adb shell "cat /data/local/tmp/dx-settings.json | run-as $ANDROID_APP_ID sh -c 'cat > $cfg'"
    fi
    and_adb shell "rm -f $shots/Shot*.bmp"
    port_run "--timeline=$tl" "--url=$map" ${envwords[@]+"${envwords[@]}"} "$AND_GAME_DIR" > "$out/$label-log.txt" 2>&1 || true
    and_adb shell rm -f "$tl"
    if [ -n "${PROFILE_SETTINGS:-}" ]; then
        if [ -n "$kept" ]; then
            printf '%s' "$kept" > "$out/.settings-kept"
            and_adb push "$out/.settings-kept" /data/local/tmp/dx-settings.json >/dev/null
            and_adb shell "cat /data/local/tmp/dx-settings.json | run-as $ANDROID_APP_ID sh -c 'cat > $cfg'"
            rm -f "$out/.settings-kept"
        else
            and_adb shell run-as "$ANDROID_APP_ID" rm -f "$cfg"
        fi
    fi
    local shot
    shot="$(and_adb shell ls "$shots" 2>/dev/null | tr -d '\r' | grep '^Shot.*\.bmp$' | tail -1 || true)"
    [ -n "$shot" ] || die "no shot taken -- the log: $out/$label-log.txt"
    and_adb pull "$shots/$shot" "$out/$label-frame.bmp" >/dev/null
    and_adb shell rm -f "$shots/$shot"
    if command -v magick >/dev/null; then
        magick "$out/$label-frame.bmp" -gravity South -crop 1920x40+0+0 +repage -scale 200% "$out/$label-stat.png" &&
            say "the stat line: $out/$label-stat.png"
    fi
    say "$out/$label-*: the frame with the stat fps line, the log"
}
