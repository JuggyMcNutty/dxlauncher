# DXLauncher for Linux on x86_64

Play Deus Ex on a desktop Linux PC, a handheld PC among them. DXLauncher finds your copy of the
game, keeps each way of playing in a profile with its own settings, saves and screenshots, and
starts [DXEngine](https://github.com/JuggyMcNutty/DXEngine), an engine made to play the game as
the original does.

<p align="center">
  <img src="docs/screenshots/home.png" width="100%"
       alt="Home: the game's logo and buttons, the profile, its latest save">
</p>

**You need your own copy of Deus Ex, version 1112fm**, GOG's or Steam's (1002f, the first
release, runs with a warning; a 1112fm copy whose `DeusEx.exe` another launcher or a patch
replaced plays too, with a warning). None of the game's files are included
([which copies play](docs/LAUNCHER.md#an-install)).

DXLauncher is part of [Port Ex Machina](https://github.com/JuggyMcNutty/port-ex-machina).
This is its branch for desktop Linux on x86_64, the repository's default. Windows, Android,
PortMaster's handhelds (the TrimUI Smart Pro among them), the Xbox 360 and Linux on aarch64 each
have a branch of their own
([the ports](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/README.md#engine-ports)).

Made with AI assistance.

## Status

The launcher is complete, and DXEngine plays the whole game: it is played through end to end by
hand on this platform, one playthrough. This is the platform the project is developed and tested
on. Verified:

| System | Desktop and GPU | Checked |
|---|---|---|
| Arch Linux | KDE Plasma on Wayland; AMD, Mesa's RADV and radeonsi | the first run, play, Recovery, Settings, Continue, Multiplayer, a mod, in scripted runs |
| Bazzite 44 (glibc 2.43) | KDE Plasma on Wayland; AMD Radeon 780M | by hand, keyboard and mouse: the first run, a new game to Liberty Island, saves made and loaded |
| AlmaLinux 8.10 (glibc 2.28), in a container | no desktop | the programs start on the distribution's own libraries |

Details: [the port's README](ports/linux-x86_64/README.md#verified). NVIDIA and Intel GPUs,
GNOME, an X11 session and the Steam Deck are not on that list: a report from one helps.

- Known defects: one open in the launcher, LCORE.46, which no ini of the game's or a player's
  meets ([its list](docs/LAUNCHER.md#known-defects)).
- Where the engine differs from the original:
  [`NATIVES.md`](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/NATIVES.md).
- [Where to report a bug](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/README.md#reporting-bugs).

## Requirements

| What | You need |
|---|---|
| Computer | a 64-bit x86 PC running Linux with glibc 2.28 or newer: RHEL 8 and Debian 10 have 2.28, and `ldd --version` prints yours |
| Display | an X11 or a Wayland session |
| Libraries | the engine's, below, which a desktop install usually has; OpenAL Soft, for sound, comes with the app |
| Graphics | a GPU driver with Vulkan, the main renderer, or OpenGL 4.2 or OpenGL ES 3.1; with none, the CPU draws (Software) |
| Sound | PipeWire or PulseAudio, or ALSA alone ([no sound?](#sound)) |
| Controls | a keyboard and mouse, or a pad: Xbox, PlayStation, Switch or another SDL knows; the launcher maps one it does not |
| Disk | well under 100 MB for the app; the game stays where it is, and each profile copies the saves it is made from |

The engine links X11 (with Xi and Xext), D-Bus, GLib, fontconfig, FreeType and glvnd's OpenGL and
EGL: a minimal install or a container may lack one
([where it runs](ports/linux-x86_64/README.md#where-it-runs)).

## Download

1. Download
   [`DX-linux-x86_64.tar.gz`](https://github.com/JuggyMcNutty/port-ex-machina/releases/latest/download/DX-linux-x86_64.tar.gz),
   the latest release: DXLauncher, DXEngine and DXController's files together
   ([every release](https://github.com/JuggyMcNutty/port-ex-machina/releases)).
2. Unpack it where the app is to stay, in your home for one. It makes a folder, `DXLauncher`:

   ```sh
   tar -xzf DX-linux-x86_64.tar.gz
   ```

3. Start `deusex-launcher` in that folder, from a terminal or by a double click in the file
   manager:

   ```sh
   cd DXLauncher && ./deusex-launcher
   ```

4. The first run finds the game and makes your profile ([below](#first-run-and-playing)).
5. To start it from the app menu, press **Add it to the app menu** on About, or run
   `./deusex-launcher --install-desktop`. The entry has a **Big screen** action, and it opens
   `deusex://` links to a server.

This repository's [releases](https://github.com/JuggyMcNutty/dxlauncher/releases), tagged
`linux-x86_64-<date>-<commit>`, hold the launcher alone, `DXLauncher-linux-x86_64.tar.gz`;
[DXEngine's](https://github.com/JuggyMcNutty/DXEngine/releases) hold the engine alone.

## First run and playing

The first run has three pages: **Welcome**; **The game**, the copies of Deus Ex it found, to
pick one; **Your profile**, its name, graphics and controller layout, shown before anything is
made. It copies the game's saves and screenshots into the profile, and writes nothing in the
game's folder ([the first run](docs/LAUNCHER.md#the-first-run)). It looks in:

- Steam's libraries, whether Steam is the distribution's package, a Flatpak or a Snap, and a
  Windows Steam's in a Wine prefix;
- Heroic's, Lutris' and Bottles' games, native or Flatpak;
- `~/GOG Games`, `~/Games` and `~/Games/Heroic`; the Wine prefixes (`$WINEPREFIX`, `~/.wine`);
- the drives mounted in `/run/media`, `/media` and `/mnt`, two folders down, but not network
  shares.

For a copy it misses, press **Browse...** or **The system's dialog...** on The game; its
`System` folder will do too. Home then has **Continue**, on the latest save, and **Play**, the
game's own start.

**GOG's installer instead of the game.** With no Windows to run it on, give DXLauncher GOG's
offline installer itself, `setup_deus_ex_*.exe`
([GOG's installer](docs/LAUNCHER.md#gogs-installer)):

- The game lists it when it is in `~/Downloads`, `~/Download` or your home folder. **Browse...**
  or **The system's dialog...** to its folder offers it too.
- Its page unpacks the game into `Deus Ex` beside it, or **Another folder...**, once it has
  checked there is room. It leaves the installer as it is.
- No Wine or innoextract is needed.

**Controls in the launcher** ([the window](docs/LAUNCHER.md#the-window)):

- Keyboard: the arrows or WASD move, Enter chooses, Esc goes back, Ctrl+Tab changes tabs, F5
  plays, F11 switches the big screen.
- Mouse: point and click; the wheel scrolls.
- Pad: the d-pad or the left stick moves, A or Cross chooses, B or Circle goes back, the
  shoulders change tabs, Start plays.

**Controls in the game**:

- Keyboard and mouse: the game's own keys, imported from your copy; Settings, Keyboard & mouse
  changes them. Alt+Enter, or the window's Maximize, switches full screen.
- Pad: DXController, on unless switched off ([how it plays](docs/LAUNCHER.md#dxcontroller));
  with it off, DXEngine's own pad, its layout chosen on Settings, Controller.

**Where your files are.** Each profile has a folder in each of these: the first run's is
`default`, whatever its name, and a later one's is named after its name (`Deus Ex 2`,
`deus-ex-2`).

| What | Where |
|---|---|
| Settings: `launcher.ini`; each profile's `DeusEx.ini`, `User.ini` and engine folder | `~/.config/dxlauncher/` |
| Saves (`Save`) and screenshots (`Screenshots`) | `~/.local/share/dxlauncher/profiles/<profile>/` |
| Logs: `launcher.log`; each profile's `last-run.log` and `previous-run.log` | `~/.local/state/dxlauncher/` |
| What a server sends, its maps | `~/.cache/dxlauncher/` |

A profile's engine folder holds the engine's `Settings.json` and its own log,
`DXE-Log-LastRun.txt`. The XDG variables (`$XDG_CONFIG_HOME` and the rest) move these folders,
and `DXL_HOME=<folder>` puts all four in one. About lists them and opens the first; Recovery's
log page shows the logs ([everything in them](docs/LAUNCHER.md#where-everything-lives)).

## Platform notes and gotchas

### Starting

- **Nothing starts, and the system says a `GLIBC_` version is not found.** Its glibc is older
  than 2.28, which the app needs.
- **Home says the engine cannot start.** It quotes the system's loader: install the library it
  names, one of those [the engine links](#requirements).
- **The launcher closes when you quit the game.** That is the default: Settings, Launcher,
  **Back here after playing** brings Home back instead.
- **Quit from the game's menu.** Ctrl+C in the terminal that started the launcher, or closing
  that terminal, stops the game with it; so do a Force Quit and the out-of-memory killer. Such a
  run may lose its settings and the play after its last save; Recovery then says how it ended.
- **The app's folder moved, or unpacked again elsewhere**: the app menu's entry still names the
  old place until About's **Update it in the app menu**.

### Display and graphics

- **No title bar on GNOME (Wayland).** GNOME draws no window frames, and SDL3 draws them with
  libdecor. Where `libdecor-0.so.0` is missing and XWayland is at hand, the launcher and the
  game run on XWayland instead, with their title bars. Install libdecor for native Wayland
  windows; `SDL_VIDEO_DRIVER=wayland` or `x11` chooses for both, and the launcher keeps your
  choice.
- **The pointer is not held in the game (Wayland).** SDL3 needs the compositor's
  relative-pointer and pointer-constraints protocols to hold and hide it. Without them the view
  still turns, the pointer free, and the engine's log says
  `Window: SDL refused relative mouse mode`.
- **Full screen at another size than the desktop's**: on Wayland, where no program may change
  the display's mode, the compositor scales the game's picture; on X11 the display takes the
  nearest mode. A new profile plays at the desktop's own size.
- **Two GPUs, as many laptops have**: Vulkan takes the discrete GPU before the integrated one;
  Settings, Graphics, **GPU** names another. A machine with two GPUs is not tried yet
  ([bugs.md REN.79](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/bugs.md#ren-the-renderer)).
- **No GPU driver, or a virtual machine**: a new profile draws with Software, on the CPU.
  Mesa's lavapipe and llvmpipe, where installed, are renderers of their own, slower than
  Software.
- **A renderer that does not start**: where Vulkan does not, the engine draws with OpenGL in
  its place; where no GPU renderer does, with Software, and Home says so after the game.
  `./deusex-launcher -safe` opens Recovery, whose fix picks another renderer; Settings,
  Launcher, the **Next run** rows try one run with no sound, in a window, at 640 x 480 or with
  no pad.
- **The launcher's own window draws wrong**: Settings, Launcher, **The launcher's renderer**
  picks OpenGL, Vulkan, OpenGL ES or Software, from its next opening.
- **A Steam Deck, Steam's Big Picture or gamescope**: the launcher opens on its big screen, full
  screen with a pad's hints, by itself. F11 switches it; Settings, Launcher, **Big screen** sets
  Automatic, Always or Never.

### Sound

- **The game is silent.** OpenAL Soft, which comes with the app, plays through PipeWire or
  PulseAudio by their client libraries, `libpipewire` and `libpulse`. With neither installed it
  falls back to ALSA, which usually cannot open the device a sound server holds: the game plays
  silent, its log says `Audio initialization failed.`, and Home says so. Install either library
  ([audio](ports/linux-x86_64/README.md#audio)).
- **Another OpenAL Soft**: an `LD_LIBRARY_PATH` you set is searched before the app's folder, so
  a `libopenal.so.1` in it is the one the engine loads.

### Controllers

- **A pad SDL does not know**: Settings, Controller, **Map this controller...** learns it, and
  the mapping goes to the game too (`~/.local/share/dxlauncher/gamecontrollerdb.txt`).
  **Test the controller...** shows each control as it is pressed. Of several pads, the game takes
  the first that SDL has a mapping for, as the Controller page says.
- **DXController stays off** in a mod's profile, and with a `DeusEx.u` that is not GOG's or
  Steam's stock one (a translation's, another mod's): the Controller page says why. Saves load
  with it on or off.
- **In distrobox or toolbox**, a pad plugged in after the start is found too: SDL watches
  `/dev/input` itself there.

### Multiplayer

- **A game on a server runs without DXController**: a server refuses a client whose `DeusEx.u`
  is not the stock one. The launcher starts such a game without the mod, and one joined from the
  game's own menu is started again without it, by itself.
- **Hosting**: the game listens on UDP 7790, unless its URL names another port, and answers
  status queries on the next port, 7791; on a local network its beacon answers on a port from
  8777. A firewall on the host must let them in.
- **The game's own server list works**: the profile names 333networks' master server in place
  of GameSpy's, which is closed.

### Files and text

- **The game's folder is only read**, never written, but for an ini a command line's `INI=` or
  `USERINI=` names. The finder does not search network shares (NFS, SMB, SSHFS): show it the
  folder with **Browse...**.
- **Other scripts**: the launcher's fonts hold Latin, Cyrillic and Greek. Chinese, Japanese,
  Korean, Arabic and emoji show as boxes, in a profile's name or a folder's.
- **Copy to clipboard** in the engine's error window: on X11 and Wayland the text lasts only
  while that window is open, unless a clipboard manager keeps it. The same text is in the last
  run's log.

## Updating and removing

**To update**, unpack the new `DX-linux-x86_64.tar.gz` over the old one, in the folder that
holds `DXLauncher`. Your profiles, settings and saves are not in the app's folder, so they stay
as they are.

**To remove it**:

1. On About, press **Take it off the app menu**, or run `./deusex-launcher --remove-desktop`.
2. Delete the `DXLauncher` folder.
3. To remove your profiles, settings and saves too, delete the four `dxlauncher` folders About
   lists: `~/.config/dxlauncher`, `~/.local/share/dxlauncher` (your saves: copy them out first
   to keep them), `~/.local/state/dxlauncher` and `~/.cache/dxlauncher`.

The game's folder needs nothing: the launcher writes nothing there.

## Features

- **It finds the game** in Steam's, Heroic's, Lutris' and Bottles' folders, the Wine prefixes
  and the mounted drives, or is shown its folder. The first run imports the game's settings and
  keys.
- **GOG's installer**: given GOG's offline installer, `setup_deus_ex_*.exe`, it unpacks the game
  itself, with no Windows, Wine or innoextract.
- **Profiles**: one for each way of playing, with its own settings, keys, controller, saves and
  screenshots; made, copied, renamed, or deleted to the desktop's trash.
- **Settings** the engine really reads, on eight pages: display, graphics, audio, keyboard and
  mouse, controller, gameplay and HUD, multiplayer, and the launcher's own. Graphics has three
  presets (As in 2000, Enhanced, Performance), the renderer and the GPU.
- **Controllers**: Xbox, PlayStation, Switch and other pads; a button bound by pressing it, a
  test, and a wizard that maps a pad SDL does not know. With them dsgls's
  [DXController](https://github.com/dsgls/DXController), on unless switched off: a weapon and
  augmentation wheel, the pad in every menu, conversation and device, an on-screen keyboard.
- **Saves and screenshots**: Continue on the latest save, load or delete any, look through the
  game's screenshots.
- **Multiplayer**: the game's servers, from the local network and 333networks' master server;
  favourites, passwords, an address joined, a `deusex://` link opened.
- **Mods** with no code of their own, each played through a profile of its own, its folders
  first ([which play](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/NATIVES.md#mods)).
- **Recovery**: after a crash, how the run ended, the end of its log, and what to try next:
  another renderer, a window, the defaults.
- **The big screen**: full screen with a pad's hints, for a television or a handheld PC.
- **The game's look and sound**: its art, its menu theme's colours, its title music and menu
  sounds, read from your copy as the launcher runs.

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

## Building

Port Ex Machina fetches this branch beside the engine, then builds, tests and runs both
([its quick start](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/README.md#quick-start)):

```sh
scripts/dx.sh fetch                # once: the engine, the launcher's branches, the RE
scripts/dx.sh deps  linux-x86_64   # the SDK, the sysroot, the sources
scripts/dx.sh build linux-x86_64   # the launcher, then the engine
scripts/dx.sh test  linux-x86_64   # the unit tests
scripts/dx.sh stage linux-x86_64   # build/linux-x86_64/app: what ships
scripts/dx.sh run   linux-x86_64   # on the gamefiles/ beside the repositories
```

What the build needs and makes, and how it runs on glibc 2.28 whatever the build machine's:
[the port](ports/linux-x86_64/README.md#build-and-run).

## The branch

`linux-x86_64` is the repository's default branch, the one for desktop Linux on x86_64, where
the project is developed. It holds:

- DXLauncher's source (`src/`);
- the port: `ports/linux-x86_64`, its preset in `CMakePresets.json`, its block in
  `CMakeLists.txt`.

It builds `deusex-launcher`, `dxl-cli`, `dxl-shots` and the tests.

Each platform is a branch of its own; `main`, the original `DeusEx.exe` recreated, is the branch
DXLauncher began from. None merges another: a change crosses by a deliberate cherry-pick
([the branches](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/PORTING.md#the-branches)).

## Documentation

- [`docs/LAUNCHER.md`](docs/LAUNCHER.md): the launcher in depth, from the files it writes to its
  known defects.
- [`ports/linux-x86_64/README.md`](ports/linux-x86_64/README.md): the port, what it is made of
  and what is verified.
- [`NATIVES.md`](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/NATIVES.md): where the
  engine differs from the original.
- The other platforms, each a branch of its own:
  [Port Ex Machina's ports](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/README.md#engine-ports).
- How ports work:
  [`PORTING.md`](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/PORTING.md).

## License

[zlib](LICENSE); what the app carries of others', its fonts, libraries, engine and DXController,
under their own terms ([`THIRD-PARTY.md`](THIRD-PARTY.md)). Deus Ex belongs to its owners; this
project is not affiliated with or endorsed by them.
