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
debugging shows, which changes whenever it restarts). Pairing is once, by hand: on the device,
Developer options, Wireless debugging, "Pair device with pairing code", then
`adb pair <address>:<pairing port> <code>`. A paired device announces itself over mDNS
(`adb mdns services`, `_adb-tls-connect._tcp`) at its current port, which `adb` connects to
on its own.

## What differs from the branch it started from

Begun from `linux-aarch64`. The port's folder, `ports/android/`: `port.sh`, the SDK's and the
JDK's pins and their fetch.

## The device, as measured

The Mangmi Air X, by `adb shell` (`getprop`, `dumpsys`, `cmd gpu vkjson`) and the workspace's
probes built by the NDK and run from `/data/local/tmp`.

| What | Measured |
|---|---|
| Model | Mangmi `AIR X` (`ro.product.vendor.*`) |
| System | GammaOS Next v1.2, LineageOS on Android 14, API 34 (the vendor's API 33); a `userdebug` build |
| Kernel | Linux 5.15, Android 13's GKI |
| SoC | Qualcomm SM6115 (`bengal`): four Cortex-A73, four Cortex-A53 |
| ABIs | `arm64-v8a`, `armeabi-v7a`, `armeabi` |
| Page size | 4 KiB |
| RAM | 3.6 GiB, about 2 GiB free with the system up |
| Storage | 50 GB inside (`/storage/emulated/0`), a 477 GB card (`/storage/<uuid>`) |
| Screen | 1920x1080 at 60 Hz, 300 dpi, landscape |
| GPU | Adreno 610, the Qualcomm driver of April 2024 (`V@0615.86`) |
| Vulkan | 1.1.128; `probe-vulkan-caps`: meets the engine's requirements, bindless textures too |
| Texture formats | `probe-texture-formats`: BC1 to BC7 sampled and filtered; `R8G8B8_UNORM` not; `R32G32B32A32_SFLOAT` and `R32_SFLOAT` sampled, not filtered |
| OpenGL ES | 3.2, EGL 1.5; `probe-gles-sampler`: no S3TC, no mirror-clamp, no `TEXTURE_LOD_BIAS` on a sampler; float filtering, anisotropy, `glBufferStorage`; `probe-gles-scene`: clip distances, RGB10_A2 scene buffers at 1, 2 and 4 samples, ten bits kept |
| The pad | the built-in pad is an evdev device named `Xbox Wireless Controller` (`045e:02fd`, bus 5), `Generic.kl`; beside it the vendor's `GammaPad Virtual Mouse`. What SDL sees: not yet measured |
