# Android

Deus Ex on Android, arm64-v8a, Android 11 (API 30) or newer, on a handheld with a built-in
pad: DXEngine as an app, DXLauncher to come.

## Status

The engine alone, as an app of its own id, `io.github.juggymcnutty.dx.engine`: built from
DXEngine's `android` branch without a warning in our own code, it starts on the device from
`scripts/dx.sh run android`, finds the game on the shared storage and draws the main menu full
screen by Vulkan, its music heard, the pad driving the menus; a new game plays from the menu
through the intro to Liberty Island and UNATCO HQ, its saves crossing to and from the PC, and
DXCapture's rendering consoles' shots are the desktop's. The pad plays with the game's stock
bindings, DXController with the launcher. No launcher.

## Build and run

From Port Ex Machina:

```sh
scripts/dx.sh deps android    # the JDK, the SDK's tools, the NDK, into deps/; SDL3 by the NDK
scripts/dx.sh deps android --sdltest 20   # and the chain's test on the device, 20 s, its log
scripts/dx.sh build android   # the engine, libmain.so, from DXEngine-android/
scripts/dx.sh stage android   # build/android/app: the engine's files and DXEngine.apk
scripts/dx.sh deploy android --game   # the APK installed, the game pushed (once, 750 MB)
scripts/dx.sh run android [words]     # started, its log (logcat) until it ends
scripts/dx.sh profile android [seconds] [label] [map]   # a map's frame time (below)
```

`deps` fetches, each pinned by its SHA256 in `port.sh` and unpacked once into
`deps/toolchains/`: Temurin's JDK 17; the SDK's `platform-tools` (`adb`), `build-tools`
(`aapt2`, `d8`, `zipalign`, `apksigner`), one `platforms;android-NN` (`android.jar`) and the
NDK, each from Google's repository as `sdkmanager` would unpack it, with no `sdkmanager`.
Their licences are the SDK's, accepted by the owner. Then SDL3, `cmake/deps.lock`'s, built by
the NDK into `deps/prefix/android`: shared, `libSDL3.so`, as SDL means it on Android, with
`libc++_shared.so`, the NDK's C++ runtime, beside it in the app; its Java, from the same
tarball, in its `share` folder (`sdl3-java`), so the two are one version.

No Gradle: `tools/apk.sh` makes an APK by the SDK's tools directly -- the manifest
(`apk/AndroidManifest.xml`) by `aapt2 link`, SDL3's Java and the port's (`apk/java/`) by
`javac` and `d8`, the libraries stored uncompressed, `zipalign -P 16` for pages of 16 KiB,
`apksigner` with a debug key it makes at first use in `deps/android-debug.keystore`. The
activity, `DXActivity`, is SDL3's, the native program's words the intent's `args` extra
(`adb shell am start ... --esa args a,b`).

`stage` makes `DXEngine.apk` from the engine's files: `libmain.so` stripped (the build's own
keeps the debug information), `libSDL3.so` and `libc++_shared.so` beside it, `DXEngine.pk3` an
asset. At a start `DXActivity` sets `HOME`, `XDG_CONFIG_HOME` and `XDG_DATA_HOME` to the app's
files folder, where the engine keeps its own as on the desktop, copies `DXEngine.pk3` there at
the first start of each install, and keeps the screen on.

At a first start `DXActivity` writes the engine's `Settings.json` from
`apk/engine-settings.json`, the device's defaults ([Performance](#performance)): Vulkan, no
multisampling, vsync, the scene at a render scale of 0.67.

`deploy` installs the APK and gives it All-files access (`appops`), which a player grants in
Settings; `--game` pushes `gamefiles/`'s game folders to `/sdcard/Games/DeusEx`, `--run` runs
it after. `run` starts the engine with its words (the game's folder if none; no word with a
comma, which `am start --esa` splits on) and prints its logcat lines, `DXEngine` its log,
until it ends.

`profile` plays a map from its start, Liberty Island by default, the player taking no damage,
with the engine's `stat fps` from 60 s, a shot `seconds` (30) after and its end: the shot, its
stat line, and the log land in `build/android/profile/<label>-*`. `PROFILE_SETTINGS` names a
`Settings.json` for the run, the app's own put back after; `PROFILE_ENV`'s words are the
engine's `--env=` words.

**Scripted runs.** [`tools/devicecap.sh`](tools/devicecap.sh) `<console> <map> [<secs>]` runs
the engine on the device as DXEngine's `tools/dxcap.sh dxe` runs it on the desktop
([scripted runs of both engines](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/DEVELOPMENT.md#scripted-runs-of-both-engines))
and the Xbox 360's `consolecap.sh` on the console: a console class of the DXCapture package,
built by `dxcap.sh compile`, drives the game, its ini the game's as `dxcap.sh` makes a dxe
run's, its Settings.json `tools/devicecap-settings.json`, dxcap's Vulkan one without
multisampling, its shots gamma-corrected (bugs.md REN.104). It takes `dxcap.sh`'s
`DXCAP_CONFIG`, `DXCAP_INI`, `DXCAP_USERINI`, `DXCAP_SETTINGS`, `DXCAP_TIMELINE`,
`DXCAP_FLAGS` and `DXCAP_ENV`, and `DXCAP_SAVES=1` (the run's saves in a folder of its own,
brought back) and `DXCAP_PUT` (a file put in the run's folder first, a save among them). The
run's files go to the game's `dxcap` folder on the device, taken away after; its log, shots and
saves land in `build/dxcap/runs/android-<console>-<time>`.

`--sdltest` builds `tools/sdltest.c` as `libmain.so` in an APK of its own id,
`io.github.juggymcnutty.dx.engine.sdltest`: SDL3's window full screen, the pad's events
logged (logcat's tag SDL/APP), the chain proven before the engine enters it.

The device is reached by `adb` over Wi-Fi, `DEVICE`: its mDNS name, `port.sh`'s default, or an
`address:port`, the port Wireless debugging shows, which changes whenever it restarts. Pairing is once, by hand: on the device,
Developer options, Wireless debugging, "Pair device with pairing code", then
`adb pair <address>:<pairing port> <code>`. A paired device announces itself over mDNS
(`adb mdns services`, `_adb-tls-connect._tcp`) at its current port, which `adb` connects to
on its own.

## What differs from the branch it started from

Begun from `linux-aarch64`. The port's folder, `ports/android/`: `port.sh`, the SDK's and the
JDK's pins and their fetch, SDL3's build, the APK's staging, the device's deploy and run;
`toolchain-cxx.cmake`, the NDK's; `engine.cmake`, SDL3 alone and its sound; `port.cmake`, a
stub until the launcher builds; `apk/`, the manifest, the activity and the engine's default
settings; `tools/`, `apk.sh`, `sdltest.c`, `devicecap.sh` and its settings file. The engine is DXEngine's `android` branch: `libmain.so`, its run on a thread of
16 MB, its log to logcat (its `docs/ENGINE.md`, running on our devices).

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
| The pad | the built-in pad is an evdev device named `Xbox Wireless Controller` (`045e:02fd`, bus 5), `Generic.kl`; beside it the vendor's `GammaPad Virtual Mouse`. SDL3 sees an `Xbox One Wireless Controller`, type `xboxone`, with a full mapping from its own database |
| The window | SDL3's `android` video driver, its renderer `opengles2`; 1920x1080 once the system bars are gone (1920x963 for its first frame) |

## Verified

On the Mangmi Air X, by `scripts/dx.sh run android` and `tools/devicecap.sh`:

| What | How it went |
|---|---|
| The main menu | drawn full screen by Vulkan, the right way up on the panel turned by the system |
| Sound | the menu's music heard, through SDL3's AAudio |
| The pad | the menus driven by the engine's own pad; no system keyboard on the screen |
| Saves (`devicecap.sh`'s `SaveConsole` and `LoadConsole`, `DXCAP_SAVES`, `DXCAP_PUT`) | a save made on the device loaded there and on linux-x86_64, and linux-x86_64's loaded on the device: the player, his goals, notes (16-bit characters among them), key and logs as saved, every line the desktop's |
| A session (`PlayMemConsole`, `Session`): a new game from the menu by `ShowIntro`, the intro, Liberty Island toured, a quick save and its load, the island toured again, UNATCO HQ held 30 s | played through to its exit, no error |
| DXCapture's rendering consoles at 1920x1080 against linux-x86_64's, both with gamma-corrected shots (`tools/dxcap/shots.py`) | `TileConsole`, `LightConsole`, `FaceConsole` and `MirrorConsole` alike, their logged lines too, each block within the desktop's (RMSE 0.1 to 2.8 grey levels, correlation 0.993 or more); `MeshConsole` alike but for the crates and the barrel caught a fraction of a unit higher as they settle |
| Home and back, the screen off and on | the picture and the music stop and come back: SDL3 holds the engine's thread at its next event pump while the app is paused (`SDL_HINT_ANDROID_BLOCK_ON_PAUSE`, on by default) and pauses its sound; the engine makes its Vulkan swapchain again on the new surface |

## Performance

Liberty Island's level start (`01_NYC_UNATCOIsland`) at 1920x1080, by `scripts/dx.sh profile
android 30 <label>` with each run's `Settings.json` (`PROFILE_SETTINGS`): frames a second and
milliseconds a frame by the engine's `stat fps`, its line read from the shot, the mean of the
32 frames before it, at DXEngine-android `33e8bed2`. Render is the frame's drawing on the CPU.

| Device | Antialias | Vsync | Render scale | FPS | Frame | Render |
|---|---|---|---|---|---|---|
| Vulkan | MSAA4x (the engine's default) | on | 1 | 23.9 | 41.8 | 34.0 |
| Vulkan | Off | on | 1 | 30.1 | 33.3 | 26.4 |
| Vulkan | Off | off | 1 | 29.3 | 34.1 | 27.5 |
| Vulkan | Off | off | 0.67 | 41.6 | 24.0 | 16.8 |
| GL ES 3.2 | Off | off | 1 | 16.7 | 60.0 | 50.3 |

The render scale moves the frame most, Render with it (27.5 ms to 16.8): where the drawing's
time goes on this device, the CPU's work or its wait for the GPU, is not measured. The defaults are the fourth row's
with vsync. GL ES has no S3TC on the Adreno: its BC1 textures are decoded on the CPU.

## Gotchas

- **The game's own bindings**: the engine alone plays with `User.ini` as the game ships it, its
  pad keys bound to nothing but the sticks (`JoyV` looking inverted, `speed=-3`; the shoulders
  and triggers, `Joy5`, `Joy6`, `Joy11`, `Joy12`, `JoyZ` and `JoyR`, nothing). DXLauncher's
  layouts and DXController's bindings come with the launcher.
- **A shot without the gamma is patterned** (bugs.md REN.104): with `GammaCorrectScreenshots`
  off, as the harness's own settings files have it, a shot carries a 16x4 pattern the panel
  does not show; `devicecap.sh`'s runs take a settings file with it on.
- **A screenshot is not the panel**: `adb exec-out screencap` gives the frame before the
  system turns it onto the portrait panel; a picture squeezed on the panel looks right there.

