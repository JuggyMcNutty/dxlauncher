# DXLauncher for Android

Deus Ex (2000) on Android, as one app for phones and handhelds, played with a pad or by touch.
DXLauncher, its launcher, finds your copy of the game on the device and starts the engine,
[DXEngine](https://github.com/JuggyMcNutty/DXEngine), made to play it as the original does.

<p align="center">
  <img src="docs/screenshots/home.png" width="100%"
       alt="Home: the game's logo and buttons, the profile, its game and engine">
</p>

**You need your own copy of Deus Ex, version 1112fm**, GOG's or Steam's. 1002f, the first
release, runs with a warning; a 1112fm copy whose `DeusEx.exe` another launcher or a patch
replaced plays too, with a warning ([which copies play](docs/LAUNCHER.md#an-install)).

None of the game's files are included: you copy your game's folder to the device, or GOG's
offline installer of the game ([download](#download)). DXLauncher is part of
[Port Ex Machina](https://github.com/JuggyMcNutty/port-ex-machina). Made with AI assistance.

## Status

The app plays on the two devices it is tested on
([the port's status](ports/android/README.md#status)):

| Device | System | GPU | Played with |
|---|---|---|---|
| Mangmi Air X, a handheld | GammaOS Next 1.2 (Android 14) | Adreno 610 | its built-in pad |
| Pixel 6 Pro, a phone | Android 16 | Mali-G78 | touch |

On the Air X ([each check](ports/android/README.md#verified)):

- A new game from the menu, by a scripted session: the intro, Liberty Island, a quick save and
  its load, UNATCO HQ.
- Some 40 frames a second on Liberty Island, on Vulkan at 1920x1080 with the scene drawn at
  two-thirds of that resolution ([performance](ports/android/README.md#performance)).
- DXController's pad in the menus, in play and on the multiplayer screens; a public server
  joined from the game's own Multiplayer menu.
- A save made on the device loads on a PC, and a PC's on the device.
- Sound, and leaving the app and coming back: the home screen, the screen off and on.

On the Pixel 6 Pro: the launcher by taps and drags, the game by its on-screen pad.

Known defects, each by its ID in Port Ex Machina's
[`bugs.md`](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/bugs.md):

- the launcher's are listed in [`docs/LAUNCHER.md`](docs/LAUNCHER.md#known-defects);
- those a player meets on Android are among the [gotchas](#platform-notes-and-gotchas).

[Where to report a bug](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/README.md#reporting-bugs).

## Requirements

What the device needs:

| What | Needs |
|---|---|
| Android | 11 or newer |
| Processor | 64-bit ARM (arm64-v8a) |
| Graphics | Vulkan, or OpenGL ES 3.1 |
| Storage | the game's folder, some 750 MB, on the device or a card; and room for the app |
| Controls | a pad, or a touch screen |
| The game | your own copy, as above |

## Download

The app is
[`DX-android.apk`](https://github.com/JuggyMcNutty/port-ex-machina/releases/latest/download/DX-android.apk)
in Port Ex Machina's latest release
([every release](https://github.com/JuggyMcNutty/port-ex-machina/releases)). To install it:

1. **Put the game on the device**, one of two ways:
   - **Your game's folder**, copied over USB or from a card: everything a GOG or Steam install
     holds, its `System`, `Maps`, `Textures`, `Sounds`, `Music` and the rest, as the folder
     Games/DeusEx at the top of the device's storage, so that
     `/storage/emulated/0/Games/DeusEx/System/DeusEx.exe` is there.
   - **GOG's offline installer** of the game, `setup_deus_ex_*.exe`, in the device's `Download`
     folder, where its browser saves it. The game, a page of the first run, lists it, and the
     installer's own page unpacks the game into Games/DeusEx, or **Another folder...**, once it
     has checked there is room.

   The launcher looks in Games/DeusEx first, then at the top of each storage and card and up to
   three folders down; anywhere else, show it the folder with **Browse...**.
2. **Install the APK**: open `DX-android.apk` on the device. Android asks you to allow installs
   from the app you opened it with, your browser or file manager: allow it, then install.
3. **Start Deus Ex** and press **Allow reading the game**. Android's *All files access* page
   opens for the app: turn it on, and come back. The launcher needs it to read the game's
   folder, and writes nothing there.
4. **Find the game**, choose it, **Make the profile**, and **Play**.

## First run and playing

The first run makes your profile from the game's folder, writing nothing there. It imports the
game's settings and keys, and copies in the saves of its `Save` folder, where the original game
keeps them on a PC ([the first run](docs/LAUNCHER.md#the-first-run)).

A new profile plays on Vulkan, with no anti-aliasing, vsync on and the scene drawn at two-thirds
of the screen's resolution. These are this port's defaults, which Your profile can swap for one
of Graphics' presets.

### Controls

**With a pad.** In the launcher the d-pad or the left stick moves, A chooses, B goes back, the
shoulders change tabs and Start plays. In the game the pad plays through DXController
([its buttons](docs/LAUNCHER.md#dxcontroller)). Its settings, the sticks' dead zone among them,
are in the game's own Settings, Controller.

**By touch.** In the launcher a tap chooses and a drag scrolls. With no pad attached, the game
draws an on-screen pad:

- a move stick where your thumb lands on the lower left;
- a drag on the right half to look;
- A, B, X, Y, the triggers, the shoulders, Back, Start and the left stick's click where a phone
  shooter puts them, each doing what DXController gives that button.

A finger anywhere else is the mouse: a tap clicks in the game's menus. A pad attached hides the
on-screen pad. The launcher's Settings, Controller has **On-screen controls**, to hide it, and
**Looking by touch**, the look's speed from 0.25x to 3x
([the engine's side](https://github.com/JuggyMcNutty/DXEngine/blob/android/docs/ENGINE.md#running-on-our-devices)).

### Where your files are

Everything the launcher keeps is in the app's own storage,
`/data/user/0/io.github.juggymcnutty.dx/files` (`~` below, as About shows it), which no other
app can read ([every file](docs/LAUNCHER.md#where-everything-lives)):

| What | Where |
|---|---|
| Each profile's settings | `~/.config/dxlauncher/profiles/<id>/` |
| Each profile's saves and screenshots | `~/.local/share/dxlauncher/profiles/<id>/` |
| The logs | `~/.local/state/dxlauncher/` |

A profile's settings are its `DeusEx.ini` and `User.ini` and the engine's `Settings.json`. The
logs are the launcher's `launcher.log` and, in each profile's `logs` folder, its runs'
`last-run.log`, which Recovery's **The log** shows on the device.

## Platform notes and gotchas

What is particular to Android, and what to do about it:

- **All files access is asked for once**, on the first run's Welcome page. Turned off in
  Android's settings, it leaves the launcher unable to see the game's folder: turn it on again
  there, for Deus Ex.
- **Landscape only.** The launcher and the game turn with the device but stay landscape: hold a
  phone sideways.
- **The screen stays on** while the app is in front, the launcher's pages too: turn it off
  yourself when you put the device down. With the screen off, or the home screen up, the game
  pauses, picture and sound, and goes on where it was when you come back.
- **Quit from the game's menu.** The game runs in a second process of the app, the launcher
  waiting under it: a crash takes the game alone, and the launcher shows Recovery. When Android
  ends the game instead (Force stop, or the system freeing memory), the settings changed in that
  run and the game since your last save are lost. Recovery opens then, or at the next start
  where Android ended the launcher too.
- **A crash as the game starts** keeps the launcher waiting up to a minute before Recovery
  (bugs.md LPORT.34).
- **Your saves stay in the app.** A profile's saves and screenshots are in the app's own
  storage, which no file manager or PC can reach; the app opts out of Android's backup, and the
  launcher has no way to copy them out. Uninstalling the app deletes them.
- **DXController is always on**, with no switch, but a mod's profile plays without it. Android's
  own keyboard never comes up in the game: text is typed on DXController's.
- **Online, the game plays without DXController**: a stock server refuses its changed
  `DeusEx.u`. A server joined from the launcher starts without it; one joined from the game's
  own menu hands the join back, and the launcher starts the game again there without it. The pad
  keeps the mod's layout there, the stock game's commands in place of its wheels and menu.
- **A mouse on the Air X** holds DXController's cursor only a moment once the left stick has
  moved: the stick rests past the mod's dead zone (bugs.md ENG.77).
- **Keep Vulkan.** On the Air X OpenGL ES plays far slower, the game's compressed textures
  decoded on the CPU. The render scale moves the frame rate most, and 4x anti-aliasing, which
  Graphics' Enhanced preset turns on, slows it
  ([the numbers](ports/android/README.md#performance)). On a PowerVR GPU anti-aliasing stays
  off: its multisampling speckles.
- **Mods go in the game's folder**, where Mods finds them, or anywhere you show it by
  **Browse...**: the launcher's own mods folder is in the app's storage, out of your reach.
- **One signing key.** Every release is signed with the same key, so each installs over the
  last. An APK you build yourself is signed with a debug key, and Android takes it over a
  release, or a release over it, only once the app is removed, its saves with it.

## Updating and removing

**To update**, install the new `DX-android.apk` over the old one: your profiles, their settings
and saves are kept. About shows the launcher's version, the build's date and commit.

**To remove** the app, uninstall it: that deletes everything in its storage, every profile with
its settings, saves and screenshots. The game's folder is yours, and stays where you copied it.

## Features

What the app does:

- **A pad or touch**: full screen, a pad's hints from the first frame; with no pad, the launcher
  by taps and drags and the game by an on-screen pad.
- **It finds the game** on the device's storage and its cards, Games/DeusEx first, or is shown
  the folder, and makes your profile from it.
- **GOG's installer**: given GOG's offline installer, `setup_deus_ex_*.exe`, in the device's
  `Download` folder, it unpacks the game itself into Games/DeusEx, with no PC.
- **DXController**, dsgls's [mod](https://github.com/dsgls/DXController) for the pad: a weapon
  and augmentation wheel, the pad in every menu, conversation and device, an on-screen keyboard
  ([how it plays](docs/LAUNCHER.md#dxcontroller)).
- **Profiles**: one for each way of playing, with its own settings, keys, saves and screenshots.
- **Settings** that the engine really reads and the device can use, on their pages: display,
  graphics, audio, keyboard and mouse, controller and touch, gameplay and HUD, multiplayer, and
  the launcher's own.
- **Saves and screenshots**: Continue on the latest save, load or delete any, look through the
  game's screenshots. A delete is for good, after the page asks.
- **Multiplayer**: the game's servers, from the local network and 333networks' master server;
  favourites, passwords, an address joined.
- **Mods** with no native code of their own, each in a profile of its own
  ([which play](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/NATIVES.md#mods)).
- **Recovery**: after a crash, how the run ended, the end of its log, and what to try next.
- **The game's look and sound**: its logo, buttons, menu colours, title music and menu sounds,
  read from your copy.

## Screenshots

<table>
  <tr>
    <td width="50%"><img src="docs/screenshots/saves.png" width="100%"
        alt="Saves, none yet: the game's saves land there as it makes them"></td>
    <td width="50%"><img src="docs/screenshots/graphics.png" width="100%"
        alt="Settings, Graphics: Vulkan the renderer"></td>
  </tr>
  <tr>
    <td align="center">Saves, before the first</td>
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

The shots are the handheld's own, of this branch's app on it, driven by a UI script
(`ports/android/tools/readme-shots.sh`).

## Building

Port Ex Machina fetches this branch beside the engine, then builds, installs and runs it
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

`android` is a branch of [dxlauncher](https://github.com/JuggyMcNutty/dxlauncher), in three
layers, each change a commit of its own
([what differs](ports/android/README.md#what-differs-from-the-branch-it-started-from)):

1. linux-aarch64's launcher;
2. the Xbox 360's tailoring for a pad-only device, cherry-picked;
3. Android's own on top.

Two builds come from it:

- The NDK cross-builds the launcher as `libdxlauncher.so` and `libdxlcli.so`, in one APK with
  the engine's `libmain.so` from DXEngine's `android` branch.
- The host build (`ports/linux-x86_64/port.cmake`) makes `deusex-launcher`, `dxl-cli` and
  `dxl-shots` for the PC and runs the tests.

Nothing merges into it, `main` included: a change comes over by a deliberate cherry-pick
([the branches](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/PORTING.md#the-branches)).
`ports/linux-aarch64/` is left over from the branch it began from and is not built (bugs.md
LPORT.35).

## Documentation

Where to read more:

- [`docs/LAUNCHER.md`](docs/LAUNCHER.md): the launcher, from the files it writes to its known
  defects.
- [`ports/android/README.md`](ports/android/README.md): the port, how it is built and installed,
  the devices as measured, what is verified, its performance.
- [DXEngine on our devices](https://github.com/JuggyMcNutty/DXEngine/blob/android/docs/ENGINE.md#running-on-our-devices):
  the engine's Android side, its on-screen pad among it.
- The other platforms, each a branch of its own:
  [Port Ex Machina's ports](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/README.md#engine-ports).
- How ports work:
  [`PORTING.md`](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/PORTING.md).

## License

[zlib](LICENSE); what the app carries of others', its fonts, libraries, engine and DXController,
under their own terms ([`THIRD-PARTY.md`](THIRD-PARTY.md)). Deus Ex belongs to its owners; this
project is not affiliated with or endorsed by them. Android is a trademark of Google LLC; this
project is not affiliated with or endorsed by it.
