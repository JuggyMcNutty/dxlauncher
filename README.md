# DXLauncher for Android

Deus Ex on Android, as one app: DXLauncher, the launcher, tailored to a
handheld with a pad or a phone by touch, and
[DXEngine](https://github.com/JuggyMcNutty/DXEngine), started by it in a
process of its own. The launcher finds the game on the device's storage,
keeps each way of playing in a profile, with its own settings, saves and
screenshots, plays it, and is there again when the game ends. It wears the
game's look and sound.

<p align="center">
  <img src="docs/screenshots/home.png" width="100%"
       alt="Home: the game's logo and buttons, the profile, its latest save">
</p>

**You need your own copy of Deus Ex, version 1112fm**, GOG's or Steam's
(1002f, the first release, runs with a warning; a 1112fm copy whose
`DeusEx.exe` another launcher or a patch replaced plays too, with a warning).
None of the game's files are included: you copy your game's folder to the
device. DXLauncher is part of
[Port Ex Machina](https://github.com/JuggyMcNutty/port-ex-machina). Made with
AI assistance.

**Status**: the app plays the game on a handheld with a pad (a Mangmi Air X,
Snapdragon's Adreno 610) and on a phone by touch (a Pixel 6 Pro, Mali-G78),
on Vulkan at 1920x1080, the scene at two-thirds of it, some 40 frames a
second on Liberty Island on the handheld
([performance](ports/android/README.md#performance)); a new game plays from
the menu through Liberty Island and UNATCO HQ, and saves cross to and from a
PC; the game has not been played through
([the port](ports/android/README.md#status)).
[Where to report a bug](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/README.md#reporting-bugs).

## Features

- **Made for a pad, or touch**: full screen, the big screen alone, driven by
  a pad from the first frame; with none, the launcher by taps and drags, and
  the game by an on-screen pad -- a move stick, a drag to look, the buttons
  as a phone shooter lays them out
  ([the port](ports/android/README.md#status)).
- **It finds the game**: on the device's storage and its cards, Games/DeusEx
  first, once you allow it to read your files; or it is shown the folder.
  The first run makes a profile from it, the game's settings and keys
  imported. Nothing in the game's folder is written.
- **DXController**: dsgls's [DXController](https://github.com/dsgls/DXController),
  always on for the game: a weapon and augmentation wheel, the pad in every
  menu, conversation and device
  ([how it plays](docs/LAUNCHER.md#dxcontroller)).
- **Profiles**: one for each way of playing, with its own settings, keys,
  controller, saves and screenshots.
- **Settings**: those the engine really reads that the device can use, on
  its pages: display, graphics, audio, controller, gameplay and HUD,
  multiplayer, and the launcher's own.
- **Saves and screenshots**: Continue on the latest save, load or delete
  any, look through the game's screenshots. A delete is for good, after the
  page asks. A save made on the device loads on a PC, and a PC's on the
  device.
- **Multiplayer**: the game's servers, from the local network and
  333networks' master server; favourites, passwords, an address joined.
- **A crash leaves it standing**: the game runs in a process of its own;
  after a crash, Recovery says how the run ended, shows the end of its log,
  and what to try next.

## Screenshots

<table>
  <tr>
    <td width="50%"><img src="docs/screenshots/saves.png" width="100%"
        alt="Saves, each with its place, date and snapshot"></td>
    <td width="50%"><img src="docs/screenshots/graphics.png" width="100%"
        alt="Settings, Graphics: Vulkan the renderer"></td>
  </tr>
  <tr>
    <td align="center">Saves, each with its snapshot</td>
    <td align="center">Graphics: Vulkan, anti-aliasing off</td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/screenshots/controller.png" width="100%"
        alt="Settings, Controller: the handheld's pad, DXController on"></td>
    <td width="50%"><img src="docs/screenshots/multiplayer.png" width="100%"
        alt="Multiplayer: the servers 333networks lists"></td>
  </tr>
  <tr>
    <td align="center">The handheld's pad, DXController on</td>
    <td align="center">The game's servers</td>
  </tr>
</table>

The shots are the handheld's own, of this branch's app on it, driven by a UI
script (`ports/android/tools/readme-shots.sh`).

## Download

The app is
[`DX-android.apk`](https://github.com/JuggyMcNutty/port-ex-machina/releases/latest/download/DX-android.apk)
in Port Ex Machina's latest release
([every release](https://github.com/JuggyMcNutty/port-ex-machina/releases)). It needs Android
11 or newer on an arm64 device, and a GPU with Vulkan or OpenGL ES 3.1.

1. Copy your game's folder to the device, as Games/DeusEx on its storage:
   what a GOG or Steam install's folder holds, its `System`, `Maps`,
   `Textures` and the rest, so that its `System` folder holds `DeusEx.exe`
   (over USB, or from a card). Another folder, or a card, does too: the
   launcher looks there first and finds the others.
2. Install `DX-android.apk` (open it on the device, allowing installs from
   where it came from).
3. Start Deus Ex. Its first page asks you to allow it to read your files --
   Android's own page for it, All files access -- which it needs to see the
   game. Then Find the game, make the profile, and Play.

To update, install the new APK over the old: the profiles, their settings
and saves are kept in the app's own storage
([where everything lives](docs/LAUNCHER.md#where-everything-lives)).
Uninstalling the app deletes them.

## Building

Port Ex Machina fetches this branch beside the engine, then builds, installs
and runs it
([its quick start](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/README.md#quick-start)):

```sh
scripts/dx.sh deps    android          # the JDK, the SDK's tools, the NDK; SDL3 by the NDK
scripts/dx.sh test    android          # the launcher's unit tests, on the PC's build
scripts/dx.sh deploy  android --game   # build, stage the APK, install it over adb, the game once
scripts/dx.sh run     android --launcher   # start the app, its log here
scripts/dx.sh profile android          # Liberty Island's frame rate on the device
```

What the build needs and makes, and how the device is reached:
[the port](ports/android/README.md#build-and-run).

## The branch

`android` is linux-aarch64's launcher with Android's port (`ports/android`,
its preset in `CMakePresets.json`) and its tailoring, each a commit of its
own on top of linux-aarch64's
([what differs](ports/android/README.md#what-differs-from-the-branch-it-started-from)):
the Xbox 360's tailoring for a pad-only device -- the big screen alone, no
desktop, deleting for good, the game full screen alone -- then Android's
own: the app's activities, the game started in a process of its own, the
finder's places, All-files access, touch, DXController always on.
Cross-built by the NDK it makes `libdxlauncher.so` and `libdxlcli.so`,
beside the engine's `libmain.so`, which DXEngine's `android` branch builds,
in one APK; its host build, `ports/linux-x86_64/port.cmake` and its preset,
makes `deusex-launcher`, `dxl-cli` and `dxl-shots` for the PC and runs the
tests. Nothing merges into it, `main` included: a change from linux-aarch64
comes over by a deliberate cherry-pick
([the branches](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/PORTING.md#the-branches)).

## Documentation

- [`docs/LAUNCHER.md`](docs/LAUNCHER.md): the launcher, from the files it
  writes to its known defects.
- [`ports/android/README.md`](ports/android/README.md): the port, how it is
  built and installed, the devices as measured, what is verified, its
  performance.
- The other platforms, each a branch of its own:
  [Port Ex Machina's ports](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/README.md#engine-ports).
- How ports work:
  [`PORTING.md`](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/PORTING.md).

## License

[zlib](LICENSE); what the app carries of others', its fonts, libraries,
engine and DXController, under their own terms
([`THIRD-PARTY.md`](THIRD-PARTY.md)). Deus Ex belongs to its owners; this
project is not affiliated with or endorsed by them. Android is a trademark of
Google LLC; this project is not affiliated with or endorsed by it.
