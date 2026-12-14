#!/usr/bin/env bash
# An APK by the SDK's own tools, no Gradle: the manifest by aapt2, SDL3's
# Java and the port's by javac and d8, the native libraries stored
# uncompressed, aligned for pages of 16 KiB, signed.
#
#   apk.sh <out.apk> <libs dir> [<assets dir>]
#
# From the environment, which port.sh sets (and_apk): ANDROID_SDK,
# ANDROID_BUILD_TOOLS, ANDROID_TARGET_API, ANDROID_API, JAVA_HOME, SDL3_JAVA
# (SDL3's android-project java/ folder, of the one version libSDL3.so is
# built from), APK_ID, APK_LABEL, APK_VERSION_CODE, APK_VERSION_NAME,
# APK_KEYSTORE (a debug key: made there at first use), or ANDROID_KEYSTORE
# and its passwords (the release key, below); APK_ICONS, a folder
# of the icon's PNGs by density (none: Android's default icon).
set -euo pipefail
here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
port="$(dirname "$here")"
out="$1" libs="$2" assets="${3:-}"
die() { printf 'error: %s\n' "$*" >&2; exit 1; }

bt="$ANDROID_SDK/build-tools/$ANDROID_BUILD_TOOLS"
jar="$ANDROID_SDK/platforms/android-$ANDROID_TARGET_API/android.jar"
[ -f "$jar" ] || die "no $jar -- scripts/dx.sh deps android"
[ -d "$SDL3_JAVA/org/libsdl/app" ] || die "no SDL3 Java in $SDL3_JAVA"
ls "$libs"/*.so >/dev/null 2>&1 || die "no libraries in $libs"
export PATH="$JAVA_HOME/bin:$PATH"

w="$(mktemp -d)"
trap 'rm -rf "$w"' EXIT

# A debug-key build (no ANDROID_KEYSTORE) is debuggable, for the port's
# tools on the device (port.sh's run-as, readme-shots.sh's launcher env
# extra); the release key's is not
debug=1
[ -z "${ANDROID_KEYSTORE:-}" ] || debug=0

# The manifest, the app's id and label in it; with the launcher
# (APK_LAUNCHER=1) its activity the first, the engine's in ":game", exported
# in a debug build alone (port.sh's run and profile, devicecap.sh start it
# by am start -n), the launcher starting it by an explicit intent of its own;
# else the engine's the first, in the app's own process
filter='<intent-filter><action android:name="android.intent.action.MAIN" /><category android:name="android.intent.category.LAUNCHER" /></intent-filter>'
if [ "${APK_LAUNCHER:-0}" = 1 ]; then
    launcher="<activity android:name=\"io.github.juggymcnutty.dx.DXLauncherActivity\" android:label=\"$APK_LABEL\" android:launchMode=\"singleTask\" android:screenOrientation=\"sensorLandscape\" android:configChanges=\"layoutDirection|locale|grammaticalGender|fontScale|fontWeightAdjustment|orientation|uiMode|screenLayout|screenSize|smallestScreenSize|keyboard|keyboardHidden|navigation\" android:exported=\"true\">$filter</activity>"
    process='android:process=":game"'
    game_filter=''
    game_exported=$([ "$debug" = 1 ] && echo true || echo false)
else
    launcher=''
    process=''
    game_filter="$filter"
    game_exported=true
fi
python3 -I - "$port/apk/AndroidManifest.xml" "$w/AndroidManifest.xml" "$APK_ID" "$APK_LABEL" \
    "$launcher" "$process" "$game_filter" "$game_exported" <<'PY'
import sys
src, out, app, label, launcher, process, game_filter, game_exported = sys.argv[1:]
s = open(src).read()
for k, v in (('@APK_ID@', app), ('@APK_LABEL@', label), ('@APK_LAUNCHER_ACTIVITY@', launcher),
             ('@APK_GAME_PROCESS@', process), ('@APK_GAME_FILTER@', game_filter), ('@APK_GAME_EXPORTED@', game_exported),
             ('@APK_LAUNCHER@', '')):
    s = s.replace(k, v)
open(out, 'w').write(s)
PY
link=(link -o "$w/base.apk" --manifest "$w/AndroidManifest.xml" -I "$jar"
    --min-sdk-version "$ANDROID_API" --target-sdk-version "$ANDROID_TARGET_API"
    --version-code "$APK_VERSION_CODE" --version-name "$APK_VERSION_NAME")
[ "$debug" = 0 ] || link+=(--debug-mode)
[ -z "$assets" ] || link+=(-A "$assets")
# The app's icon, APK_ICONS a folder of PNGs by density (mdpi.png ... the
# launcher's, dxl-shots --icon): each a mipmap resource, compiled
if [ -n "${APK_ICONS:-}" ]; then
    mkdir -p "$w/res" "$w/compiled"
    for f in "$APK_ICONS"/*.png; do
        d="$(basename "$f" .png)"
        mkdir -p "$w/res/mipmap-$d"
        cp "$f" "$w/res/mipmap-$d/ic_launcher.png"
        "$bt/aapt2" compile -o "$w/compiled" "$w/res/mipmap-$d/ic_launcher.png"
    done
    link+=("$w"/compiled/*.flat)
    sed -i 's#<application #<application android:icon="@mipmap/ic_launcher" #' "$w/AndroidManifest.xml"
fi
"$bt/aapt2" "${link[@]}"

# SDL3's Java and the port's, for Java 8 as d8 takes it, against android.jar
mkdir -p "$w/classes" "$w/dex"
find "$SDL3_JAVA" "$port/apk/java" -name '*.java' > "$w/sources.txt"
javac -source 8 -target 8 -bootclasspath "$jar" -Xlint:-options -nowarn -encoding UTF-8 \
    -d "$w/classes" @"$w/sources.txt"
find "$w/classes" -name '*.class' > "$w/classes.txt"
"$bt/d8" --release --min-api "$ANDROID_API" --lib "$jar" --output "$w/dex" @"$w/classes.txt"

# classes.dex, then the libraries stored, never compressed: Android maps
# them from the APK in place (extractNativeLibs false, its default)
(cd "$w/dex" && zip -q -X "$w/base.apk" classes.dex)
mkdir -p "$w/lib/lib/arm64-v8a"
cp "$libs"/*.so "$w/lib/lib/arm64-v8a/"
(cd "$w/lib" && zip -q -X -0 -r "$w/base.apk" lib)

"$bt/zipalign" -f -P 16 4 "$w/base.apk" "$w/aligned.apk"

# The release key where ANDROID_KEYSTORE names one (CI's, from the owner's
# secrets: ANDROID_KEYSTORE_PASSWORD, ANDROID_KEY_ALIAS, ANDROID_KEY_PASSWORD,
# each passed to apksigner by the environment, never a command line); else
# the debug key, made at its first use
if [ -n "${ANDROID_KEYSTORE:-}" ]; then
    [ -f "$ANDROID_KEYSTORE" ] || die "no keystore $ANDROID_KEYSTORE"
    [ -n "${ANDROID_KEYSTORE_PASSWORD:-}" ] && [ -n "${ANDROID_KEY_ALIAS:-}" ] ||
        die "ANDROID_KEYSTORE_PASSWORD and ANDROID_KEY_ALIAS are needed with ANDROID_KEYSTORE"
    export ANDROID_KEY_PASSWORD="${ANDROID_KEY_PASSWORD:-$ANDROID_KEYSTORE_PASSWORD}"
    "$bt/apksigner" sign --ks "$ANDROID_KEYSTORE" --ks-key-alias "$ANDROID_KEY_ALIAS" \
        --ks-pass env:ANDROID_KEYSTORE_PASSWORD --key-pass env:ANDROID_KEY_PASSWORD \
        --out "$out" "$w/aligned.apk"
    echo "signed with the release key ($ANDROID_KEY_ALIAS)" >&2
else
    if [ ! -f "$APK_KEYSTORE" ]; then
        mkdir -p "$(dirname "$APK_KEYSTORE")"
        keytool -genkeypair -keystore "$APK_KEYSTORE" -storepass android -keypass android \
            -alias androiddebugkey -keyalg RSA -keysize 2048 -validity 10000 \
            -dname "CN=Android Debug,O=Android,C=US" >/dev/null 2>&1 || die "no debug key made"
    fi
    "$bt/apksigner" sign --ks "$APK_KEYSTORE" --ks-pass pass:android --key-pass pass:android \
        --out "$out" "$w/aligned.apk"
    echo "signed with the debug key" >&2
fi
"$bt/apksigner" verify "$out" || die "$out does not verify"
