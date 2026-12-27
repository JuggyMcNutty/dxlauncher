# DXLauncher for Windows

Deus Ex on Windows 10 and 11, x86_64. DXLauncher finds your copy of the game, keeps each way of
playing in a profile with its own settings, saves and screenshots, and starts
[DXEngine](https://github.com/JuggyMcNutty/DXEngine), the engine made to play the game as the
original does. It comes as one zip and installs nothing.

<p align="center">
  <img src="docs/screenshots/home.png" width="100%"
       alt="Home: the game's logo and buttons, the profile, its latest save">
</p>

**You need your own copy of Deus Ex, version 1112fm**, GOG's or Steam's. None of the game's
files are included. 1002f, the first release, runs with a warning; a 1112fm copy whose
`DeusEx.exe` another launcher or a patch replaced plays too, with a warning
([which copies play](docs/LAUNCHER.md#an-install)).

DXLauncher is part of [Port Ex Machina](https://github.com/JuggyMcNutty/port-ex-machina). Made
with AI assistance.

## Status

The launcher and the engine play the game on Windows and under Wine or Proton.

**On Windows itself** they are run on Windows 11, in a virtual machine with no GPU, so the game
there is drawn by the Software renderer. Checked there:

- the programs start;
- Play starts the game, its sound following Windows' default output;
- GOG's installer listed by the first run and unpacked, the profile made from it;
- a sign-out and a restart during play;
- a launcher run as administrator beside one that is not;
- deleting what the Recycle Bin does not take;
- the window moved between displays at 200% and 100%.

**Under Wine (Proton) on Linux**, on an AMD Radeon 780M, the Vulkan and OpenGL renderers are
run. Checked there:

- the tests, Windows' own among them;
- a first run to Home, and a game on Vulkan to a clean end;
- the engine's pictures on Vulkan and OpenGL, alike with linux-x86_64's.

**Untried on Windows itself**, among others: Vulkan and OpenGL on a GPU's own Windows driver,
SmartScreen and Defender with the unsigned programs, and a real Steam's, GOG's or installer's
registry keys. All of it: [Verified](ports/windows-x86_64/README.md#verified).

Two known defects of this launcher are open, neither met by a player: LCORE.46, in a number no
ini of the game's or of a player's holds, and LPORT.44, in where its tests under Wine draw
([known defects](docs/LAUNCHER.md#known-defects)). Where the engine differs from
the original, on every port:
[`NATIVES.md`](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/NATIVES.md).
[Where to report a bug](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/README.md#reporting-bugs).

## Requirements

What the app needs of the PC:

| What | Needs |
|---|---|
| Windows | 64-bit Windows 10, version 1903 or newer, or Windows 11; 1903 is the first with the UTF-8 code page the programs take their paths in |
| Processor | x86_64 (64-bit) |
| Graphics | a GPU whose driver offers Vulkan, the default, or OpenGL 4.2; with neither, the Software renderer draws the game on the CPU |
| Runtime | nothing to install: Windows' own DLLs and its C runtime, the UCRT, which Windows 10 and 11 have; the C++ runtime and SDL3 are built in, and OpenAL Soft comes beside the engine as `OpenAL32.dll` |
| Controller | optional: Xbox, PlayStation, Switch and other pads; one with no mapping of its own is mapped on Settings' Controller page |
| Disk | about 55 MB for the app, unzipped; a new profile copies the game's saves into it |
| The game | your own Deus Ex, installed anywhere, or GOG's offline installer of it ([below](#first-run-and-playing)) |

## Download

The app, DXLauncher and DXEngine together, is
[`DX-windows-x86_64.zip`](https://github.com/JuggyMcNutty/port-ex-machina/releases/latest/download/DX-windows-x86_64.zip)
in Port Ex Machina's latest release
([every release](https://github.com/JuggyMcNutty/port-ex-machina/releases)).

1. Unzip it anywhere you can write to, such as your user folder or another drive. It holds one
   folder, `DXLauncher`.
2. Run `DXLauncher\deusex-launcher.exe`. The programs are not signed: should Windows stop them,
   see [SmartScreen and Smart App Control](#starting-it).
3. The first run finds the game and makes your profile ([below](#first-run-and-playing)).
4. For the Start menu: About, then **Add it to the Start menu**. That adds DXLauncher and
   DXLauncher (big screen), and makes the launcher the one that opens `deusex://` server links.

What the folder holds:

| In `DXLauncher` | What it is |
|---|---|
| `deusex-launcher.exe` | the launcher: the one to run |
| `dxl-cli.exe` | the launcher with no window, for a command prompt and scripts ([dxl-cli](docs/LAUNCHER.md#dxl-cli)) |
| `DXEngine.exe`, `DXEngine.pk3`, `OpenAL32.dll` | the engine, which the launcher starts |
| `data` | the launcher's fonts, its list of renderers, the engine's default settings and DXController's files |
| `THIRD-PARTY.md`, `DXEngine-LICENSE.md`, `licenses` | the notices |

The launcher alone is `DXLauncher-windows-x86_64.zip` in
[dxlauncher's releases](https://github.com/JuggyMcNutty/dxlauncher/releases), tagged
`windows-x86_64-<date>-<commit>`, and the engine alone `DXEngine-windows-x86_64.zip` in
[DXEngine's](https://github.com/JuggyMcNutty/DXEngine/releases).

## First run and playing

With no profile yet, the launcher opens on three pages:

1. **Welcome.**
2. **The game**: the copies of Deus Ex it finds, each with its build. A copy it does not find
   is shown by **Browse...** or **The system's dialog...**.
3. **Your profile**: its name, its graphics and, with a controller connected, its layout.
   **Make the profile** copies the game's saves and screenshots into it, writing nothing in the
   game's folder.

**Where it looks for the game:**

- Steam's libraries;
- GOG's and GOG Galaxy's games;
- where the original installer put the game (the CD's, Steam's and GOG's);
- Heroic's GOG games;
- on each drive: `DeusEx`, Steam's library, and the folders in `GOG Games`, GOG Galaxy's
  `Games` and `Games`, no deeper.

**GOG's installer instead of running it.** DXLauncher can unpack the game from GOG's offline
installer itself, `setup_deus_ex_*.exe`
([GOG's installer](docs/LAUNCHER.md#the-first-run)):

- The game lists it when it is in your `Downloads` or home folder, and **Browse...** or
  **The system's dialog...** to its folder offers it too.
- Its page checks there is room, then unpacks the game into `Deus Ex` beside it, or
  **Another folder...**, and leaves the installer as it is.

**Then Home**: Continue on the latest save, Play, Multiplayer, Saves, Screenshots, Settings,
Profiles, About, Quit.

**The launcher's controls.** The foot of each page shows them for the device last used
([in full](docs/LAUNCHER.md#the-window)):

| | Keyboard | Controller |
|---|---|---|
| Move | arrows or WASD | d-pad or left stick |
| Choose | Enter or Space | A (Cross) |
| Back | Esc or Backspace | B (Circle) |
| Tabs | Ctrl+Tab, Ctrl+Shift+Tab | shoulder buttons |
| Play | F5 | Start |
| Big screen | F11 | |

The mouse: a click chooses, the wheel scrolls, the back button goes back.

**The game's controls:**

- **Keyboard and mouse**: the game's own, bound on Settings' Keyboard & mouse page.
- **A controller** plays through dsgls's DXController, on for a new profile of the game: a
  weapon and augmentation wheel, the pad in every menu, conversation and device
  ([how it plays](docs/LAUNCHER.md#dxcontroller)). With it off, the Controller page's layouts.
- **A game that joins or hosts a server** plays without DXController, as servers refuse its
  changed `DeusEx.u`. If a server refuses a join made from the game's own menu with it on, the
  game starts again on that server without it.

**The launcher and the game.** The launcher's window closes while the game plays. When the game
ends cleanly the launcher ends too, unless Settings, Launcher, Back here after playing is on;
after a crash it opens on Recovery.

**Where your files are.** `<id>` is a profile's folder, `default` for the first. About lists
the folders and opens the settings one
([in full](docs/LAUNCHER.md#where-everything-lives)):

| What | Where |
|---|---|
| Settings: `launcher.ini`, and each profile's `profile.ini`, `DeusEx.ini`, `User.ini` and the engine's `Settings.json` | `%LOCALAPPDATA%\DXLauncher\config` |
| Saves | `Saved Games\DXLauncher\profiles\<id>\Save` |
| Screenshots | `%LOCALAPPDATA%\DXLauncher\config\profiles\<id>\engine\Screenshots`, or with developer mode `Saved Games\DXLauncher\profiles\<id>\Screenshots` ([below](#your-files)) |
| Logs: `launcher.log`, and each profile's `last-run.log` and `previous-run.log` | `%LOCALAPPDATA%\DXLauncher\state`, a profile's in `profiles\<id>\logs` there |
| The mods folder, the controllers mapped, DXController's `DeusEx.u` | `Saved Games\DXLauncher` |
| A net game's downloads | `%LOCALAPPDATA%\DXLauncher\cache` |

## Platform notes and gotchas

What Windows does that a player may meet, and what to do about it.

### Starting it

- **SmartScreen and Smart App Control.** The programs are not signed. Should SmartScreen stop
  the first start, choose More info, then Run anyway. Windows 11's Smart App Control, where it
  is on, blocks them outright, with no Run anyway: they run only with it turned off (Windows
  Security, App & browser control).
- **Run it as yourself, not as administrator.** It needs no administrator's rights, and its
  manifest asks for none. While a launcher started as administrator runs, a second start that
  is not cannot hand it its command line. The second plays beside it, or, while the first one's
  game plays, says the game is still running and ends. `launcher.log` says why
  ([one start](docs/LAUNCHER.md#one-start)).
- **Start the launcher, not `DXEngine.exe`.** The engine started by itself plays outside any
  profile and without DXController: the copy the registry names, its settings in that copy's
  `System` folder (`DXE-DeusEx.ini`, `DXE-User.ini`).

### Your files

- **Saved Games on a missing drive.** The saves are in Windows' Saved Games folder. Where that
  folder is moved to a drive that is not there, the launcher stops at its start with a message
  that says so, rather than put the saves elsewhere: connect the drive.
- **Deleting goes to the Recycle Bin**: a profile, a save or a screenshot deleted in the
  launcher ([profiles](docs/LAUNCHER.md#profiles)).
  - **A profile it does not take**: where the drive has no Recycle Bin, or it is off (by its
    own setting or by policy), or the profile's folder is bigger than it, the launcher asks
    again, "Delete ... for good?", naming the folder. Only that yes deletes it for good.
  - **A save or a screenshot it does not take** is not deleted, the message saying why.
- **Screenshots and developer mode.** The engine writes its shots in the profile's
  `engine\Screenshots`. For a profile made while Windows' developer mode is on, that folder is
  a link to `Saved Games\DXLauncher\profiles\<id>\Screenshots`, beside the saves; else the
  shots stay in the settings folder. The Screenshots page's Open the folder opens the right one.

### The window, graphics and sound

- **Displays of two scales.** The window is laid out for its display's scale. Moved to a
  display of another scale, it is fitted to it as half of it crosses, about its centre and
  within that display's work area.
- **Text in other scripts.** The launcher's type holds Latin, Cyrillic and Greek: a name in
  another script, Chinese, Japanese, Korean or Arabic among them, shows as boxes in its window.
- **Graphics drivers.** Vulkan and OpenGL come with the GPU's driver. The launcher checks
  which of them run here, and Settings' Graphics page offers those alone; with neither, a new
  profile begins on Software, which draws on the CPU.
- **A renderer that does not start** gives way for that run: Vulkan to OpenGL, and OpenGL to
  Software. Home says when Software drew in another's place.
- **No Direct3D renderer.** The engine's D3D11 device is built but not offered until it draws
  as the Vulkan one does
  ([for advanced users](https://github.com/JuggyMcNutty/DXEngine/blob/main/README.md#for-advanced-users)).
- **Two GPUs.** On a laptop with an integrated and a discrete GPU, Vulkan takes the discrete
  one, whatever Windows' graphics preference says; the GPU row on Settings' Graphics page names
  another
  ([which GPU draws](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/ENGINE.md#rendering)).
  Not yet run on such a machine
  ([REN.79](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/bugs.md#ren-the-renderer)).
- **Sound.** The game plays on Windows' default output, and moves to a new default chosen
  during play. With no output that starts, it plays silent, and Home says so.

### While the game plays

- **Controllers.** The game takes the first controller that has a mapping, in the order
  Windows lists them as the game starts; with several connected, Settings' Controller page says
  which. A pad with none: Map this controller..., on that page. Started by Steam, the launcher
  takes Steam's mappings too. It lets go of the pads as the game starts, so the game has them
  to itself.
- **Signing out during play.** A sign-out, a shutdown or an update's restart stops the game,
  and what is not saved is lost; the next start opens Home, not Recovery.
- **The launcher ended in Task Manager.** The game plays on alone. A new start says the game is
  still running and to quit it first; after it ends, the next start opens Recovery.

## Updating and removing

To update, quit the launcher and the game, then unzip the new `DX-windows-x86_64.zip` over the
old one, replacing its files: the profiles, their settings and saves are not in that folder.

A copy unzipped elsewhere is not the one the Start menu's shortcuts start; its About page then
offers **Update it in the Start menu**.

To remove it:

1. About, **Take it off the Start menu**: the shortcuts, their icon and the handler of
   `deusex://` links go.
2. Delete the `DXLauncher` folder.
3. To remove the profiles and saves too, delete `%LOCALAPPDATA%\DXLauncher` and
   `Saved Games\DXLauncher`.

## Features

What the launcher does:

- **It finds the game** ([where it looks](#first-run-and-playing)), or is shown it. Nothing in
  the game's folder is written but an ini a command line names (`INI=`, `USERINI=`).
- **GOG's installer**: given GOG's offline installer, `setup_deus_ex_*.exe`, it unpacks the game
  itself, without running it.
- **Profiles**: one for each way of playing, with its own settings, keys, controller, saves and
  screenshots; made, copied, renamed, or deleted to the Recycle Bin.
- **Settings** the engine really reads, on eight pages: display, graphics, audio, keyboard and
  mouse, controller, gameplay and HUD, multiplayer, and the launcher's own.
- **Controllers**: Xbox, PlayStation, Switch and other pads; a button bound by pressing it, a
  test, and a wizard that maps a pad SDL does not know; dsgls's
  [DXController](https://github.com/dsgls/DXController) for the pad in every menu, conversation
  and device.
- **Saves and screenshots**: Continue on the latest save, load or delete any, look through the
  game's screenshots.
- **Multiplayer**: the game's servers, from the local network and 333networks' master server;
  favourites, passwords, an address joined, and `deusex://` links when it is in the Start menu.
- **Mods** with no code of their own, each played through a profile of its own, its folders
  first ([which play](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/NATIVES.md#mods)).
- **Recovery**: after a crash, how the run ended, the end of its log, and what to try next:
  another renderer, a window, the defaults.
- **The big screen**: full screen for a television, by F11 or the Start menu's DXLauncher (big
  screen), and on its own under Steam's Big Picture.
- **The game's look and sound**: its art, its menu theme's colours, its title music and menu
  sounds, read from the install as it runs.

## Screenshots

The shots are of this branch's build, under Wine.

<table>
  <tr>
    <td width="50%"><img src="docs/screenshots/first-run.png" width="100%"
        alt="The first run: Deus Ex found in C:/GOG Games"></td>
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

Port Ex Machina fetches this branch beside the engine and cross-builds both on a Linux PC with
llvm-mingw, then tests and runs them under Wine
([the port](ports/windows-x86_64/README.md#build-and-run)):

```sh
scripts/dx.sh deps  windows-x86_64  # llvm-mingw, the sources, the Wine prefix
scripts/dx.sh build windows-x86_64  # the launcher, then the engine
scripts/dx.sh test  windows-x86_64  # the PC's tests, then Windows' under Wine
scripts/dx.sh stage windows-x86_64  # build/windows-x86_64/app, and its zip
scripts/dx.sh run   windows-x86_64  # under Wine, on the gamefiles/ beside it
```

## The branch

`windows-x86_64` is the branch for Windows on x86_64. It holds:

- **DXLauncher's source**, with Windows' calls in `src/platform/win32/` and the finder's
  Windows places in `src/core/finder_places_win32.c`.
- **The port**, `ports/windows-x86_64`, its preset in `CMakePresets.json`. Cross-built it makes
  `deusex-launcher.exe`, `dxl-cli.exe` and `dxl-shots.exe`, and the tests, which run under Wine.
- **Its host build**, `ports/linux-x86_64/port.cmake` and its preset, which makes them for the
  PC and runs the tests there too.

Its launcher is linux-x86_64's, and each launcher commit comes over from there by a deliberate
cherry-pick; nothing merges into it, `main` included
([the branches](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/PORTING.md#the-branches)).

## Documentation

Where the rest is written down:

- [`docs/LAUNCHER.md`](docs/LAUNCHER.md): the launcher, from the files it writes to its known
  defects.
- [`ports/windows-x86_64/README.md`](ports/windows-x86_64/README.md): the port, what differs from
  linux-x86_64 and what is verified.
- The other platforms, each a branch of its own:
  [Port Ex Machina's ports](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/README.md#engine-ports).
- How ports work:
  [`PORTING.md`](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/PORTING.md).

## License

[zlib](LICENSE); what the app carries of others' -- its fonts and libraries, the programs'
runtimes, the engine and its OpenAL Soft, DXController -- under their own terms
([`THIRD-PARTY.md`](THIRD-PARTY.md)). Deus Ex belongs to its owners; this project is not
affiliated with or endorsed by them.
