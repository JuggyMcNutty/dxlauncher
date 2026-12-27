# DXLauncher for Linux on aarch64

Deus Ex for 64-bit ARM computers running an ordinary Linux distribution with a desktop, such
as Raspberry Pi OS, Debian or Ubuntu: DXLauncher, the game's launcher, with
[DXEngine](https://github.com/JuggyMcNutty/DXEngine), the engine that plays it. The launcher
finds your copy of the game, keeps each way of playing in a profile with its own settings,
saves and screenshots, and starts the engine.

<p align="center">
  <img src="docs/screenshots/home.png" width="100%"
       alt="Home: the game's logo and buttons, the profile, its latest save">
</p>

**You need your own copy of Deus Ex, version 1112fm**, GOG's or Steam's (1002f, the first
release, runs with a warning; a 1112fm copy whose `DeusEx.exe` another launcher or a patch
replaced plays too, with a warning). None of the game's files are included
([which copies play](docs/LAUNCHER.md#an-install)).

DXLauncher is part of [Port Ex Machina](https://github.com/JuggyMcNutty/port-ex-machina). Made
with AI assistance.

**On a handheld?** One whose firmware runs PortMaster takes the PortMaster package,
`DX-portmaster.zip`, not this build:
[the `portmaster` branch](https://github.com/JuggyMcNutty/dxlauncher/blob/portmaster/README.md).
The other platforms:
[Port Ex Machina's ports](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/README.md#engine-ports).

## Status

**Builds; untried on an aarch64 device.** Port Ex Machina's CI cross-builds each release from
a PC: the same launcher and engine as linux-x86_64's, built for aarch64. Each program is checked
as it is built against glibc 2.28 and the page sizes of aarch64 kernels
(`scripts/check-abi.sh`; [the port](ports/linux-aarch64/README.md)).

- The engine plays the whole game: it is played through end to end by hand on linux-x86_64, one
  playthrough.
- Reports from a device are wanted:
  [where to report a bug](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/README.md#reporting-bugs).
- Known defects: one open in the launcher, LCORE.46, which no ini of the game's or a player's
  meets ([its list](docs/LAUNCHER.md#known-defects)).
- Where the engine differs from the original:
  [`NATIVES.md`](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/NATIVES.md).

## Requirements

| What | Needs |
|---|---|
| System | Linux on aarch64 (arm64), a 64-bit system with glibc 2.28 or newer (Debian 10 and RHEL 8 have 2.28) |
| CPU | any 64-bit ARM CPU: the build is for generic aarch64 |
| Display | a desktop session, X11 or Wayland |
| GPU | a driver with Vulkan, OpenGL ES 3.1 or desktop OpenGL 4.2; with none, the Software renderer draws on the CPU |
| Libraries | a desktop's usual ones, for the engine ([which](#platform-notes-and-gotchas)) |
| Sound | PipeWire, PulseAudio or ALSA; the engine's sound library, OpenAL Soft, comes with it |
| Controller | optional: an Xbox, PlayStation, Switch or other pad SDL knows, or one the launcher maps |
| Disk | some 16 MB to download and 55 MB unpacked, plus your Deus Ex folder and the saves |

## Download

1. Take `DX-linux-aarch64.tar.gz`, DXLauncher with DXEngine, from
   [the latest release](https://github.com/JuggyMcNutty/port-ex-machina/releases/latest/download/DX-linux-aarch64.tar.gz)
   ([all of Port Ex Machina's releases](https://github.com/JuggyMcNutty/port-ex-machina/releases)).
2. Unpack it anywhere you can write: `tar -xzf DX-linux-aarch64.tar.gz -C ~` makes
   `~/DXLauncher`.
3. Put your Deus Ex folder, an installed copy with `System/DeusEx.exe` in it, as GOG or
   Steam installed it, in `~/Games` or `~/GOG Games` (as `~/Games/Deus Ex`), or on a drive
   mounted under `/media`, `/run/media` or `/mnt`, two folders down at most: the first run
   finds it there. Anywhere else, the first run's Browse... shows it.
4. Run `~/DXLauncher/deusex-launcher`. About's **Add it to the app menu** puts it in the
   desktop's app menu, with a Big screen action.

The launcher alone is in
[dxlauncher's releases](https://github.com/JuggyMcNutty/dxlauncher/releases), tagged
`linux-aarch64-<date>-<commit>`, and the engine alone in
[DXEngine's](https://github.com/JuggyMcNutty/DXEngine/releases).

## First run and playing

The first run makes your profile in three pages: Welcome; The game, each copy found, with its
build; Your profile, its name, its graphics (the engine's defaults or a preset) and, with a pad
connected, its layout. The game's settings, keys and saves are copied into the profile. Then
Home: Continue on the latest save, Play, Multiplayer, Saves, Screenshots, Settings, Profiles,
About and Quit.

**GOG's installer instead of the game.** With no Windows to run it on, give DXLauncher GOG's
offline installer itself, `setup_deus_ex_*.exe`
([GOG's installer](docs/LAUNCHER.md#gogs-installer)):

- The game lists it when it is in `~/Downloads`, `~/Download` or your home folder. **Browse...**
  or **The system's dialog...** to its folder offers it too.
- Its page unpacks the game into `Deus Ex` beside it, or **Another folder...**, once it has
  checked there is room. It leaves the installer as it is.
- No Wine or innoextract is needed.

**In the launcher:**

| | Keyboard | Pad |
|---|---|---|
| Move | the arrows or WASD; Tab | the d-pad or the left stick |
| Choose | Enter or Space | A (Cross) |
| Back | Esc or Backspace | B (Circle) |
| Change tabs | Ctrl-Tab, Ctrl-Shift-Tab | the shoulders |
| Play | F5 | Start |
| The big screen | F11 | |

The mouse clicks, scrolls and goes back by its back button. On a text field the pad's A opens
an on-screen keyboard.

**In the game:**

- The keyboard and the mouse play by the game's own keys, which Settings' Keyboard & mouse
  page changes.
- A pad plays through dsgls's [DXController](https://github.com/dsgls/DXController), on for a
  new profile of the game itself (not a mod's): a weapon and augmentation wheel, the pad in
  every menu, conversation and device, an on-screen keyboard, its settings in the game's own
  Settings, Controller ([how it plays](docs/LAUNCHER.md#dxcontroller)). Switched off on
  Settings' Controller page, the pad plays the layout chosen there.
- A multiplayer game runs without DXController, as a stock server refuses the changed
  `DeusEx.u` it plays with.
- After a clean end the launcher exits, or goes back to Home with Settings' Launcher page's
  Back here after playing; after a crash, Recovery opens.

**Where your files are**, in your home's XDG folders, which About lists
([in depth](docs/LAUNCHER.md#where-everything-lives)):

| What | Where |
|---|---|
| The launcher's settings, `launcher.ini` | `~/.config/dxlauncher/` |
| A profile's game settings: `DeusEx.ini`, `User.ini`, the engine's `Settings.json` | `~/.config/dxlauncher/profiles/<id>/` |
| A profile's saves and screenshots, its `Save` and `Screenshots` | `~/.local/share/dxlauncher/profiles/<id>/` |
| The mods folder, the pads you mapped, DXController's changed `DeusEx.u` | `~/.local/share/dxlauncher/` |
| The launcher's log, `launcher.log` | `~/.local/state/dxlauncher/` |
| The last run's output, `last-run.log` (Recovery's The log shows it) | `~/.local/state/dxlauncher/profiles/<id>/logs/` |
| A net game's downloads | `~/.cache/dxlauncher/profiles/<id>/Cache/` |

`$XDG_CONFIG_HOME` and its kin move them; `DXL_HOME=<dir>` puts all four in one folder.

## Platform notes and gotchas

### Starting

- **A 64-bit system.** The programs are arm64 ones, started by `/lib/ld-linux-aarch64.so.1`: a
  32-bit (armhf) system cannot run them, whatever the board. `getconf LONG_BIT` must say 64, and
  `ldd --version` 2.28 or more.
- **Any page size.** Every program is linked for pages of 64 KiB, the largest an aarch64 kernel
  uses (RHEL's and its kin's), so kernels of 4, 16 and 64 KiB pages all load it.
- **The engine's libraries.** The launcher needs nothing but the C library. The engine also
  loads, whatever it draws with, `libX11.so.6`, `libXi.so.6`, `libXext.so.6`, `libEGL.so.1`,
  `libOpenGL.so.0`, `libdbus-1.so.3`, `libglib-2.0.so.0`, `libgio-2.0.so.0`,
  `libfontconfig.so.1` and `libfreetype.so.6`. A desktop install has them.
- **Home says the engine cannot start.** Where one of those is missing, it says so in the
  loader's words, which name the library: install your distribution's package that holds it.
- **Keep the folder whole.** The engine finds `libopenal.so.1` beside it, and the launcher runs
  `dxl-cli` beside it to probe the GPU: move the `DXLauncher` folder as one. Moved or unpacked
  elsewhere, About's **Update it in the app menu** points the menu at the new copy.

### Display and graphics

- **Choose the renderer your GPU has.** A new profile begins on Vulkan, the engine's default, or
  on Software where the probe finds no GPU driver at all. Settings' Graphics page lists only the
  renderers your drivers can run, and `~/DXLauncher/dxl-cli --probe` prints what they offer.
- **A GPU whose driver has OpenGL ES 3.1 but no Vulkan**: the engine draws with OpenGL ES in
  Vulkan's place. Choosing OpenGL ES on the Graphics page spares each start the attempt. Where
  neither starts the game falls back to the slower Software renderer, and Home says so.
- **Mesa's lavapipe and llvmpipe**, listed where they are installed, are slower than Software.
- **A small GPU.** The engine's defaults draw with 4x multisampling and vertical sync. On a
  board's GPU take the Performance preset, on Your profile or on Graphics: no anti-aliasing,
  bloom, detail textures, volumetric fog or vertical sync, the scene at three quarters of the
  window's size. Display's Render scale goes down to a quarter. No aarch64 device is measured
  yet.
- **PowerVR GPUs** keep anti-aliasing off: their multisampling turns edges into speckle, so
  Graphics offers Off alone and the launcher writes Off before each game.
- **Wayland.** The game's window is SDL2's, which takes X11 first: on a Wayland desktop it opens
  through XWayland where that runs. The launcher's own window needs libdecor (`libdecor-0.so.0`)
  for its title bar on a compositor that draws none (GNOME's); without it, it opens through
  XWayland too. The launcher keeps an `SDL_VIDEO_DRIVER` you set.

### Sound

OpenAL Soft plays through PipeWire or PulseAudio, else ALSA, which a sound server may hold. With
no sound device the game plays on silent and Home says so; Recovery's fix is a run without
sound.

### Controllers

- **Pads.** The game takes the first pad SDL has a mapping for. A pad SDL does not know is
  mapped by Settings' Controller page's Map this controller..., and the game is given the
  mapping too.
- **In a rootless container** (distrobox, toolbox) the launcher and the engine read `/dev/input`
  themselves, so a pad plugged in there is seen.

### Files

- **A game on a network share** is not looked for: the finder passes over NFS, SMB, SSHFS and
  automount points, which a walk would wake or wait on. Browse... shows it.

## Updating and removing

**To update**, unpack the new release over the old `DXLauncher` folder: your profiles, their
settings and saves are not in it.

**To remove it**:

1. Take it off the app menu with About's **Take it off the app menu**, or run
   `~/DXLauncher/deusex-launcher --remove-desktop`.
2. Delete the `DXLauncher` folder.
3. Delete the four `dxlauncher` folders About names, which hold your profiles and saves: by
   default `~/.config/dxlauncher`, `~/.local/share/dxlauncher`, `~/.local/state/dxlauncher` and
   `~/.cache/dxlauncher`.

## Features

- **It finds the game** in `~/Games`, `~/GOG Games` and on mounted drives, and in Steam's,
  Heroic's, Lutris' and Bottles' folders and the Wine prefixes where there are any; or it is
  shown the folder. Nothing in the game's folder is written but an ini a command line names
  (`INI=`, `USERINI=`).
- **GOG's installer**: given GOG's offline installer, `setup_deus_ex_*.exe`, it unpacks the game
  itself, with no Windows, Wine or innoextract.
- **Profiles**: one for each way of playing, with its own settings, keys, controller, saves and
  screenshots; made, copied, renamed, or deleted to the trash (for good, if you say so, where
  no trash can be made).
- **Settings**: those the engine really reads, on eight pages: display, graphics, audio,
  keyboard and mouse, controller, gameplay and HUD, multiplayer, and the launcher's own.
- **Controllers**: Xbox, PlayStation, Switch and other pads; a button bound by pressing it, a
  test, and a wizard that maps a pad SDL does not know; DXController with them.
- **Saves and screenshots**: Continue on the latest save, load or delete any, look through the
  game's screenshots.
- **Multiplayer**: the game's servers, from the local network and 333networks' master server;
  favourites, passwords, an address joined.
- **Mods**: those with no code of their own, each played through a profile of its own, its
  folders first
  ([which play](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/NATIVES.md#mods)).
- **Recovery**: after a crash, how the run ended, the end of its log, and what to try next:
  another renderer, a window, the defaults.
- **The big screen**: full screen with a pad's hints, for a board on a television; on by
  itself under gamescope or Steam's Big Picture.
- **The game's look and sound**: its art, its menu theme's colours, its title music and menu
  sounds, read from the install as it runs.

## Screenshots

<table>
  <tr>
    <td width="50%"><img src="docs/screenshots/first-run.png" width="100%"
        alt="The first run: Deus Ex found in GOG Games"></td>
    <td width="50%"><img src="docs/screenshots/saves.png" width="100%"
        alt="Saves, each with its place, date and snapshot"></td>
  </tr>
  <tr>
    <td align="center">The first run finds the game</td>
    <td align="center">Saves, each with its snapshot</td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/screenshots/graphics.png" width="100%"
        alt="Settings, Graphics: renderer, anti-aliasing"></td>
    <td width="50%"><img src="docs/screenshots/controller.png" width="100%"
        alt="Settings, Controller: an Xbox pad's bindings"></td>
  </tr>
  <tr>
    <td align="center">Settings: the engine's graphics</td>
    <td align="center">A controller, as the game binds it</td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/screenshots/multiplayer.png" width="100%"
        alt="Multiplayer: the servers 333networks lists"></td>
    <td width="50%"><img src="docs/screenshots/big-screen.png" width="100%"
        alt="The big screen: Home full screen, a pad's hints"></td>
  </tr>
  <tr>
    <td align="center">The game's servers</td>
    <td align="center">The big screen, with a pad</td>
  </tr>
</table>

The shots are of linux-x86_64's build, the same launcher.

## Building

Port Ex Machina fetches this branch beside the engine and cross-builds both from a PC, as
GitHub's CI does
([its quick start](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/README.md#quick-start)):

```sh
scripts/dx.sh deps  linux-aarch64   # the SDK, the sysroot, the sources, SDL2
scripts/dx.sh build linux-aarch64   # the launcher, then the engine
scripts/dx.sh test  linux-aarch64   # the unit tests, on the PC's build
scripts/dx.sh stage linux-aarch64   # build/linux-aarch64/app: what ships
```

Building on the device itself, and what each way needs:
[the port](ports/linux-aarch64/README.md).

## The branch

`linux-aarch64` is the branch for Linux on aarch64 with an ordinary distro. It holds
DXLauncher's source and the port (`ports/linux-aarch64`, its preset in `CMakePresets.json`).

- Cross-built, it makes `deusex-launcher`, `dxl-cli` and `dxl-shots`.
- Its host build, `ports/linux-x86_64/port.cmake` and its preset, makes them for the PC and
  runs the tests.
- Its launcher is linux-x86_64's: each launcher commit comes over from one to the other by a
  deliberate cherry-pick, and nothing merges into it, `main` included
  ([the branches](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/PORTING.md#the-branches)).
- The `portmaster` and `android` branches began from its launcher, each tailored to its
  devices.

## Documentation

- [`docs/LAUNCHER.md`](docs/LAUNCHER.md): the launcher, from the files it writes to its known
  defects.
- [`ports/linux-aarch64/README.md`](ports/linux-aarch64/README.md): the port, how it is built
  and what differs from linux-x86_64.
- The other platforms, each a branch of its own:
  [Port Ex Machina's ports](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/README.md#engine-ports).
- How ports work:
  [`PORTING.md`](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/PORTING.md).

## License

[zlib](LICENSE); what the app carries of others', its fonts, libraries, engine and DXController,
under their own terms ([`THIRD-PARTY.md`](THIRD-PARTY.md)). Deus Ex belongs to its owners; this
project is not affiliated with or endorsed by them.
