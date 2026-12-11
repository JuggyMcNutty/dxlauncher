# Android

Deus Ex on Android, arm64-v8a, Android 11 (API 30) or newer, on a handheld with a built-in
pad: DXEngine as an app, DXLauncher to come.

## Status

Begun: the build's tools are fetched; nothing builds for the device yet.

## Build and run

From Port Ex Machina:

```sh
scripts/dx.sh deps android    # the JDK, the SDK's tools, the NDK, into deps/
```

`deps` fetches, each pinned by its SHA256 in `port.sh` and unpacked once into
`deps/toolchains/`: Temurin's JDK 17; the SDK's `platform-tools` (`adb`), `build-tools`
(`aapt2`, `d8`, `zipalign`, `apksigner`), one `platforms;android-NN` (`android.jar`) and the
NDK, each from Google's repository as `sdkmanager` would unpack it, with no `sdkmanager`.
Their licences are the SDK's, accepted by the owner. No Gradle: the APK is made by the SDK's
tools directly.

The device is reached by `adb` over Wi-Fi, `DEVICE` (`address:port`, the port Wireless
debugging shows, which changes whenever it restarts).

## What differs from the branch it started from

Begun from `linux-aarch64`. The port's folder, `ports/android/`: `port.sh`, the SDK's and the
JDK's pins and their fetch.
