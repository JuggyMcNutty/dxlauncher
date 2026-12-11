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
# APK_KEYSTORE (a debug key: made there at first use).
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

# The manifest, the app's id and label in it
sed -e "s/@APK_ID@/$APK_ID/g" -e "s/@APK_LABEL@/$APK_LABEL/g" \
    "$port/apk/AndroidManifest.xml" > "$w/AndroidManifest.xml"
link=(link -o "$w/base.apk" --manifest "$w/AndroidManifest.xml" -I "$jar"
    --min-sdk-version "$ANDROID_API" --target-sdk-version "$ANDROID_TARGET_API"
    --version-code "$APK_VERSION_CODE" --version-name "$APK_VERSION_NAME" --debug-mode)
[ -z "$assets" ] || link+=(-A "$assets")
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

if [ ! -f "$APK_KEYSTORE" ]; then
    mkdir -p "$(dirname "$APK_KEYSTORE")"
    keytool -genkeypair -keystore "$APK_KEYSTORE" -storepass android -keypass android \
        -alias androiddebugkey -keyalg RSA -keysize 2048 -validity 10000 \
        -dname "CN=Android Debug,O=Android,C=US" >/dev/null 2>&1 || die "no debug key made"
fi
"$bt/apksigner" sign --ks "$APK_KEYSTORE" --ks-pass pass:android --key-pass pass:android \
    --out "$out" "$w/aligned.apk"
"$bt/apksigner" verify "$out" || die "$out does not verify"
