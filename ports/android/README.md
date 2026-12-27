# Android

Deus Ex on Android, arm64-v8a, Android 11 (API 30) or newer: DXLauncher and DXEngine, one app,
for a handheld with a built-in pad, or a phone by touch.

This is the port's own doc, for building and changing it. A player's guide is
[the branch's README](../../README.md).

## Status

What plays, on the two devices the port is tested on ([the devices](#the-devices-as-measured),
[each check](#verified)).

The port is one app, `io.github.juggymcnutty.dx`. DXLauncher is its first activity, and starts
the engine in a second process of the app, `:game`. The app is `DX-android.apk` in the
workspace's releases. The workspace's CI builds and checks it, and signs it with the owner's
release key, or with a debug key where it has none.

On the device:

- The launcher asks for All-files access, finds the game on the shared storage, makes the
  profile and plays it, DXController always on.
- The game's end brings the launcher back. A game killed leaves it standing on Recovery.
- With no pad attached, the launcher takes touch and the game an on-screen pad.
- The engine draws by Vulkan and plays a new game through the intro to Liberty Island and
  UNATCO HQ.
- Its saves cross to and from the PC.
- The shots of DXCapture's rendering consoles are the desktop's.

Known defects: [the launcher's list](../../docs/LAUNCHER.md#known-defects).

## Build and run

The workspace's scripts fetch the toolchain, build the app, put it on a device and run it
there. From Port Ex Machina:

```sh
scripts/dx.sh deps android    # the JDK, the SDK's tools, the NDK, into deps/; SDL3 by the NDK
scripts/dx.sh deps android --sdltest 20   # and the chain's test on the device, 20 s, its log
scripts/dx.sh build android   # the launcher's libraries and the engine's, libmain.so
scripts/dx.sh stage android   # build/android/app: the libraries, data/ and DeusEx.apk
scripts/dx.sh deploy android --game   # the APK installed, the game pushed (once, 750 MB)
scripts/dx.sh run android --launcher  # the app as the home screen starts it, its log
scripts/dx.sh run android [words]     # the engine alone, its words, its log until it ends
scripts/dx.sh profile android [seconds] [label] [map]   # a map's frame time (below)
```

`deploy`, `run`, `profile` and `--sdltest` need a device
([reaching the device](#reaching-the-device)); the rest need none.

### The toolchain

`deps` fetches these, each pinned by its SHA256 in `port.sh` and unpacked once into
`deps/toolchains/`:

- Temurin's JDK 17;
- of the SDK, `platform-tools` (`adb`), `build-tools` (`aapt2`, `d8`, `zipalign`,
  `apksigner`), one `platforms;android-NN` (`android.jar`) and the NDK. Each comes from
  Google's repository as `sdkmanager` would unpack it, with no `sdkmanager`. Their licences
  are the SDK's, accepted by the owner.

Then it builds SDL3, the one in `cmake/deps.lock`, by the NDK into `deps/prefix/android`:

- shared, `libSDL3.so`, as SDL means it on Android, with `libc++_shared.so`, the NDK's C++
  runtime, beside it in the app;
- its Java, from the same tarball, in its `share` folder (`sdl3-java`), so the two are one
  version.

### The build

`build` builds two things:

- the launcher, by the `android` preset (`toolchain-c.cmake`, `port.cmake`): the launcher and
  `dxl-cli` as libraries, `libdxlauncher.so` and `libdxlcli.so`, against the port's
  `libSDL3.so`, the engine's own;
- the engine, `libmain.so`, from DXEngine's `android` branch (`engine.cmake`,
  `toolchain-cxx.cmake`).

### The APK

`stage` makes `DeusEx.apk` from the launcher's install and the engine's files. No Gradle:
`tools/apk.sh` makes an APK by the SDK's tools directly.

1. `aapt2 link` makes the manifest (`apk/AndroidManifest.xml`).
2. `javac` and `d8` build SDL3's Java and the port's (`apk/java/`).
3. The libraries are stored uncompressed.
4. `zipalign -P 16` aligns it for pages of 16 KiB.
5. `apksigner` signs it.

In it:

- the libraries, stripped (the builds' own keep the debug information), with `libSDL3.so` and
  `libc++_shared.so` beside them;
- the launcher's `data/` and `DXEngine.pk3`, as assets;
- the app's icon, the launcher's own (`src/ui/icon.c`), drawn at each density by the host
  build's `dxl-shots --icon=<px>` as `stage` makes the APK (`tools/apk.sh`'s `APK_ICONS`);
- a manifest with `DXLauncherActivity` first and `DXActivity` in `:game` (`tools/apk.sh`'s
  `APK_LAUNCHER=1`). An APK of the engine alone has `DXActivity` first, exported.

**The key.** `apksigner` signs with one of two:

| Key | Where it is | Its APK |
|---|---|---|
| A debug key | made at first use in `deps/android-debug.keystore` | debuggable (`aapt2 link --debug-mode`) |
| The owner's release key | the keystore `ANDROID_KEYSTORE` names, with `ANDROID_KEYSTORE_PASSWORD`, `ANDROID_KEY_ALIAS` and `ANDROID_KEY_PASSWORD`: CI's, from the workspace's secrets | not debuggable |

`apksigner` reads the passwords from the environment, never from its command line.

Three things need a debug build:

- `run-as`, which `tools/readme-shots.sh` and the settings of `profile` use;
- `DXActivity` started from outside the app (`run`, `profile`, `tools/devicecap.sh`): it is
  exported in a debug build alone;
- the `env` extra of `DXLauncherActivity`, honoured where the app is debuggable alone
  (`ApplicationInfo.FLAG_DEBUGGABLE`).

So a release's activities take no other app's files or environment. An APK signed by one key
installs over another's only once the first is removed, its saves and profiles with it.

**The version.**

- The version code is the minutes since 2026-01-01 UTC, so each build installs over the last.
- The version name is the launcher's version: the build's date and the launcher's commit,
  `<date>-<sha8>` (`-dirty` from a tree with changes), made by `port.cmake` and read by
  `port.sh`. About and `--version` show it, and the launcher's footer before there is a
  profile.
- `git describe`, the version of the branches with tags of their own, would name
  linux-aarch64's last tag here: no Android launcher is tagged, its release the workspace's
  one APK.

**The device's defaults** are in `apk/engine-settings.json` ([Performance](#performance)):
Vulkan, no multisampling, vsync, the scene at a render scale of 0.67.

- `port.sh stage` lays them over the launcher's `data/engine-settings.json.default` in the
  APK, so a profile the launcher makes plays them.
- `DXActivity` writes them as the engine's own `Settings.json` where it has none: the one a
  run of the engine alone reads (`run`, `profile`).

### The activities

Both are SDL3's activity, with the port's Java over it (`apk/java/`).

`DXActivity` is the engine's:

- the native program's words are the intent's `args` extra
  (`adb shell am start ... --esa args a,b`);
- at a start it sets `HOME` to the app's files folder, and `XDG_CONFIG_HOME` and
  `XDG_DATA_HOME` to its `config` and `share` folders, where the engine keeps its own as on
  the desktop;
- it copies `DXEngine.pk3` there at the first start of each install;
- it keeps the screen on.

`DXLauncherActivity` is the launcher's:

- it copies the launcher's `data/` into the app's storage at each install (`DXL_APP_DATA`);
- it names the folder of the app's libraries (`DXL_APP_LIBS`);
- it keeps the launcher's thread running while it is paused under the game.

The launcher reaches it by JNI (`src/platform/android/jni.c`) to start the game, stop it, name
the app's folders and ask for All-files access. The hand-over is in the branch's
`docs/LAUNCHER.md`:
[the game and the launcher](../../docs/LAUNCHER.md#the-game-and-the-launcher).

### Reaching the device

The device is reached by `adb` over Wi-Fi. `DEVICE` names it:

- its mDNS name, the default in `port.sh`; or
- an `address:port`, the port Wireless debugging shows, which changes whenever it restarts.

Pairing is once, by hand:

1. On the device: Developer options, Wireless debugging, "Pair device with pairing code".
2. On the PC: `adb pair <address>:<pairing port> <code>`.

A paired device announces itself over mDNS (`adb mdns services`, `_adb-tls-connect._tcp`) at
its current port, which `adb` connects to on its own.

### Deploying and running

What puts the app on the device and starts it there:

- `deploy` installs the APK and gives it All-files access (`appops`), which a player grants in
  Settings. `--game` pushes the game folders of `gamefiles/` to `/sdcard/Games/DeusEx`;
  `--run` runs it after.
- `run --launcher` starts the app as the home screen starts it, and prints the launcher's and
  the game's logcat lines until it is stopped.
- `run` starts the engine alone with its words, the game's folder if none, and prints its
  logcat lines, `DXEngine` its log, until it ends. No word may hold a comma, which
  `am start --esa` splits on.

The launcher's own files are in the app's storage
([where everything lives](../../docs/LAUNCHER.md#where-everything-lives)).

### Profiling

`profile` plays a map from its start, Liberty Island by default, the player taking no damage:

1. the engine's `stat fps` comes on at 60 s;
2. a shot is taken `seconds` (30) after;
3. the engine ends.

The shot, its stat line and the log land in `build/android/profile/<label>-*`.
`PROFILE_SETTINGS` names a `Settings.json` for the run, the app's own put back after. The
words of `PROFILE_ENV` are the engine's `--env=` words.

### Scripted runs

[`tools/devicecap.sh`](tools/devicecap.sh) `<console> <map> [<secs>]` runs the engine on the
device as DXEngine's `tools/dxcap.sh dxe` runs it on the desktop
([scripted runs of both engines](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/DEVELOPMENT.md#scripted-runs-of-both-engines))
and the Xbox 360's `consolecap.sh` on the console. A console class of the DXCapture package,
built by `dxcap.sh compile`, drives the game.

- The run's ini is the game's, as `dxcap.sh` makes a dxe run's.
- Its `Settings.json` is dxcap's Vulkan one, without multisampling.
- Its files go to the game's `dxcap` folder on the device, taken away after.
- Its log, shots and saves land in `build/dxcap/runs/android-<console>-<time>`.

It takes these from the environment:

| Variable | What it gives |
|---|---|
| `DXCAP_CONFIG`, `DXCAP_INI`, `DXCAP_USERINI`, `DXCAP_SETTINGS`, `DXCAP_TIMELINE`, `DXCAP_FLAGS`, `DXCAP_ENV` | what they give `dxcap.sh` |
| `DXCAP_SAVES=1` | the run's saves in a folder of its own, brought back |
| `DXCAP_PUT` | a file put in the run's folder first, a save among them |

### The README's screenshots

`tools/readme-shots.sh` runs `tools/readme-shots.script` on the device's launcher and brings
the shots to `docs/screenshots/`. The script is a UI script (`DXL_UI_SCRIPT`, given by the
activity's `env` extra, a debug build's) of Home, Saves, Settings' Graphics and Controller,
and Multiplayer. The profile and the game are the device's own.

### The chain's test

`deps --sdltest` builds `tools/sdltest.c` as `libmain.so` in an APK of its own id,
`io.github.juggymcnutty.dx.sdltest`, and runs it on the device: SDL3's window full screen, the
pad's events logged (logcat's tag SDL/APP). It proves the chain, SDL3's activity loading a
native library and calling its `SDL_main`, before the engine enters it.

## What differs from the branch it started from

The branch began from `linux-aarch64`. Over it are the Xbox 360's tailoring for a pad-only
device, cherry-picked, and Android's own changes, each a commit of its own.

**The tailoring:**

- the big screen alone, the pad's hints from the first frame;
- no desktop: no app menu, folder dialog or file manager;
- deleting for good;
- `dxl-shots` at the panel's 1920x1080;
- the game full screen alone, with no `-defaultres`;
- no switch for the big screen, no sizing of the window, no `dxl_icon_save`.

**Android's own.** Each change is listed with the shared files it touches: there a cherry-pick
from its base may meet it
([the branches](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/PORTING.md#the-branches)).

| Change | Files of the port's | Shared files it touches |
|---|---|---|
| The platform's files by `port.cmake`'s `DXL_OS`, POSIX's where it names none; the finder's places by `DXL_PLACES`; the `android` preset | `port.cmake` | `CMakeLists.txt`, `CMakePresets.json` |
| The port's own SDL3 (`DXL_PORT_SDL3_PREFIX`, `DXL_PORT_SDL3_LIB`), the system's libraries (`DXL_PORT_SYSTEM_LIBS`) | `port.cmake` | `cmake/deps.cmake` |
| The launcher and `dxl-cli` built as libraries SDL3's activity loads, their mains `SDL_main`; the output and code of a run of `dxl-cli` to the files the launcher names | `apk/java` | `CMakeLists.txt`, `src/main.c`, `src/cli_main.c` |
| The game in `:game` by an intent, its line an abstract local socket, its end an end file; the short runs the same, one run there at a time; the app's folders; the JNI | `apk/java` | `src/platform/android/` (new), `src/app/session.c` (the app's folders, the engine `libmain.so`), `src/app/run.c` (`libmain.so`), `tests/test_android_process.c` (new), `tests/CMakeLists.txt` |
| The GPU probe in `:game`'s own process, no fork | | `src/platform/android/gpu_probe.c` (new), `src/platform/posix/gpu_probe.c` (`DXL_GPU_PROBE_IN_PROCESS`) |
| The finder's places: Games/DeusEx on the shared storage, then each storage volume | `port.cmake` | `src/core/finder_places_android.c` (new) |
| All-files access asked from Welcome; Welcome, The game and About in the device's words | | `src/screens/firstrun.c`, `src/screens/about.c` |
| GOG's installer looked for in the shared storage's `Download`, the game unpacked into Games/DeusEx | | `src/screens/firstrun.c` |
| Home again after a clean game by default | | `src/core/settings_table.c`, `src/app/run.c`, `docs/LAUNCHER.md` |
| DXController always on (`DXL_DXC_ALWAYS`), its row held on, the test and the wizard kept | `port.cmake` | `src/core/dxcontroller.c`, `src/screens/controller.c`, `docs/LAUNCHER.md` |
| A finger dragged scrolls the page under it, its lift no click | | `src/ui/kit.c`, `src/ui/kit.h` |
| The on-screen pad's settings on the Controller page, beside DXController's: On-screen controls, Looking by touch (`Settings.json`'s `Touch`) | | `src/core/engine_settings.c`, `src/core/engine_settings.h`, `src/core/settings_table.c`, `src/screens/controller.c`, `tests/test_engine_settings.c`, `docs/LAUNCHER.md` |
| No GPU row in the settings, the device having one GPU, and no row for the launcher's renderer, SDL's OpenGL ES the one every device has; the renderer row offers what the probe finds (Vulkan, OpenGL ES, Software) | | `src/core/settings_table.c`, `docs/LAUNCHER.md` |
| The launcher's icon drawn into a PNG for the app | `port.sh`, `tools/apk.sh` | `tools/shots.c` (`--icon`) |
| The launcher's version the APK's name, the build's date and its commit, not the nearest tag of `git describe` | `port.cmake`, `port.sh` | `CMakeLists.txt` |

**The port's folder**, `ports/android/`:

| File | What it holds |
|---|---|
| `port.sh` | the SDK's and the JDK's pins and their fetch, SDL3's build, the APK's staging, the device's deploy and run |
| `toolchain-c.cmake`, `toolchain-cxx.cmake` | the NDK's |
| `engine.cmake` | SDL3 alone and its sound |
| `port.cmake` | the launcher's |
| `apk/` | the manifest, the activities and the device's default settings |
| `tools/` | `apk.sh`, `sdltest.c`, `devicecap.sh`, `readme-shots.sh` and its script |

**The engine** is DXEngine's `android` branch: `libmain.so`, its run on a thread of 16 MB, its
log to logcat
([running on our devices](https://github.com/JuggyMcNutty/DXEngine/blob/android/docs/ENGINE.md#running-on-our-devices)
in its `docs/ENGINE.md`).

## The devices, as measured

What each device is, probed and not assumed.

### The Mangmi Air X

A handheld with a built-in pad. Measured by `adb shell` (`getprop`, `dumpsys`,
`cmd gpu vkjson`) and the workspace's probes
([device probes](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/PORTING.md#device-probes)),
built by the NDK and run from `/data/local/tmp`.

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

### The Pixel 6 Pro

A phone, touch and no pad, paired the same way, its own name given as `DEVICE`. Measured by
`adb shell`.

| What | Measured |
|---|---|
| System | Android 16, API 36 (`BP4A.251205.006`) |
| SoC | Google Tensor |
| ABIs | `arm64-v8a`, `armeabi-v7a`, `armeabi` |
| Page size | 4 KiB |
| RAM | 11.3 GiB |
| Screen | 1440x3120 at 60 or 120 Hz, run at 1080x2340, portrait as mounted (`installOrientation 0`) |
| GPU | Mali-G78, its Vulkan and OpenGL ES 3.2 (`r54p1`); the launcher's probe names both |
| Input | the touch screen alone (`sec_touchscreen`); no pad |

## Verified

What is checked on the Mangmi Air X (the Pixel 6 Pro where a row says so), by
`scripts/dx.sh run android` and `tools/devicecap.sh`.

### The engine

| What | Result |
|---|---|
| The main menu | drawn full screen by Vulkan, the right way up on the panel turned by the system |
| Sound | the menu's music heard, through SDL3's AAudio |
| The pad | the menus driven by the engine's own pad; no system keyboard on the screen |
| Saves (`devicecap.sh`'s `SaveConsole` and `LoadConsole`, `DXCAP_SAVES`, `DXCAP_PUT`) | a save made on the device loads there and on linux-x86_64, and linux-x86_64's loads on the device: the player, his goals, notes (16-bit characters among them), key and logs as saved, every line the desktop's |
| A session (`PlayMemConsole`, `Session`): a new game from the menu by `ShowIntro`, the intro, Liberty Island toured, a quick save and its load, the island toured again, UNATCO HQ held 30 s | played through to its exit, no error |
| DXCapture's rendering consoles at 1920x1080 against linux-x86_64's, both with gamma-corrected shots (`tools/dxcap/shots.py`) | `TileConsole`, `LightConsole`, `FaceConsole` and `MirrorConsole` alike, their logged lines too, each block within the desktop's (RMSE 0.1 to 2.8 grey levels, correlation 0.993 or more); `MeshConsole` alike but for the crates and the barrel caught a fraction of a unit higher as they settle |
| Home and back, the screen off and on | the picture and the music stop and come back: SDL3 holds the engine's thread at its next event pump while the app is paused (`SDL_HINT_ANDROID_BLOCK_ON_PAUSE`, on by default) and pauses its sound; the engine makes its Vulkan swapchain again on the new surface |

### DXLauncher

| What | Result |
|---|---|
| The first run | All-files access is asked for where it is missing; the finder finds Games/DeusEx; the profile is made, and DXController's `DeusEx.u` from the game's own |
| GOG's offline installer in `Download`, no game in Games/DeusEx (UI scripts by the launcher's `env` extra) | The game lists it, focused; Unpack the game puts its 290 files in Games/DeusEx in some 18 s, each the same bytes as linux-x86_64's unpack of it |
| The game unpacked from it | the profile is made from its files, the engine comes up in `:game` and its end is clean; a fresh first run then lists Games/DeusEx first, the installer after it |
| The hand-over | Play starts the engine in `:game`, the launcher's log naming it up; quitting the game brings Home back, its end clean |
| A game that dies | a kill of `:game` leaves the launcher on Recovery, "killed by SIGKILL"; an engine that refuses its words before it connects (`DXL_ENGINE_ARGS=--userdir=`) leaves it on Recovery within a second of the engine's end |
| The GPU probe and `--version` through `:game` | the Graphics page offers Vulkan, GL ES and Software, the probe naming the Adreno 610 and GL ES 3.2; the engine's version and features are read |
| `:game` one at a time (UI scripts by the launcher's `env` extra, as `tools/readme-shots.sh` gives them; logcat's process lines) | a mod's audit, the GPU probe, `--version` and the game each start after the `:game` of the run before has gone, Play's `--version` waiting for a running audit |
| A run given up as the window goes, its `:game` still coming (the probe on Graphics and on Recovery, a mod's audit) | stopped and never started again |

### DXController and touch

| What | Result |
|---|---|
| DXController | the game's menus and play by its pad, the look the right way, the shoulders and triggers bound |
| DXController's multiplayer screens (its fork's v1.6.1-pem.1) | the main menu's Multiplayer, Join Internet (the server list, a row's address taken), Host and Player Setup by the pad, the on-screen keyboard on the address and the name |
| A public server joined from the game's own Multiplayer, Join Internet (DXEngine-android `081a1afa`, dxlauncher `e05ec11`) | the join refused for DXController's `DeusEx.u`, handed back, and joined without the mod ([ENG.74](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/bugs.md#eng-the-engine-its-input-and-its-config)); its pad layout there (ENG.75) run on the Xbox 360 alone |
| Touch, on the Pixel 6 Pro | DXLauncher's pages by taps and a finger's drag; the game by its on-screen pad, the look a drag on the right half, the layout and the look's speed good; the overlay hidden on the Air X, its pad attached |

## Performance

Frame times on the Mangmi Air X, and how they are taken.

The run is Liberty Island's level start (`01_NYC_UNATCOIsland`) at 1920x1080, by
`scripts/dx.sh profile android 30 <label>` with each run's `Settings.json`
(`PROFILE_SETTINGS`). FPS is frames a second and Frame milliseconds a frame, by the engine's
`stat fps`: its line read from the shot, the mean of the 32 frames before it. Render is the
frame's drawing on the CPU, in milliseconds.

| DXEngine-android | Renderer | Antialias | Vsync | Render scale | FPS | Frame | Render |
|---|---|---|---|---|---|---|---|
| `33e8bed2` | Vulkan | MSAA4x (the engine's default) | on | 1 | 23.9 | 41.8 | 34.0 |
| `33e8bed2` | Vulkan | Off | on | 1 | 30.1 | 33.3 | 26.4 |
| `33e8bed2` | Vulkan | Off | off | 1 | 29.3 | 34.1 | 27.5 |
| `33e8bed2` | Vulkan | Off | off | 0.67 | 41.6 | 24.0 | 16.8 |
| `33e8bed2` | GL ES 3.2 | Off | off | 1 | 16.7 | 60.0 | 50.3 |

What the rows show:

- The render scale moves the frame most, and Render with it (the third row against the
  fourth).
- Where the drawing's time goes on this device, the CPU's work or its wait for the GPU, is not
  measured.
- The defaults are the fourth row's with vsync.
- GL ES has no S3TC on the Adreno: its BC1 textures are decoded on the CPU.

## Gotchas

What bit on these devices:

- **The engine alone plays the game's own bindings**: run by itself
  (`scripts/dx.sh run android`), the engine takes `User.ini` as the game ships it, its pad
  keys bound to nothing but the sticks (`JoyV` looking inverted, `speed=-3`). DXLauncher's
  profile has its layouts and DXController's bindings.
- **No fork in a process that loads a driver**: a child forked from a process with Android's
  binder up aborts when it loads the GPU's driver ("libbinder ProcessState can not be used
  after fork"). The GPU probe runs in a process of its own instead, `:game`, with no fork.
- **A screenshot is not the panel**: `adb exec-out screencap` gives the frame before the
  system turns it onto the portrait panel. A picture squeezed on the panel looks right in the
  screenshot.
