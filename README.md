# The original launcher, recreated

Deus Ex's original launcher, `System/DeusEx.exe`, recreated almost 1:1 as a Linux program: the
branch `main` of DXLauncher's repository, part of
[Port Ex Machina](https://github.com/JuggyMcNutty/port-ex-machina), and the reference every port
branch starts from. Made with AI assistance.

**You need your own copy of Deus Ex, version 1112fm**; none of the game's files are included.
The recreation is in no release: you build it ([getting it](#getting-it)).

**To play the game, take DXLauncher instead**, with DXEngine, from
[Port Ex Machina's releases](https://github.com/JuggyMcNutty/port-ex-machina/releases). It is on
the repository's default branch,
[`linux-x86_64`](https://github.com/JuggyMcNutty/dxlauncher/blob/linux-x86_64/README.md), and on
a branch for each other platform ([the port branches](#the-port-branches)).

<p align="center">
  <img src="docs/screenshots/dxlauncher.png" width="100%"
       alt="DXLauncher's Home: the game's logo and buttons, the profile">
  <br><sub>DXLauncher, on the linux-x86_64 branch</sub>
</p>

## What it is and is not

It is the original's launcher on Linux, with no Wine:

- **The original's screens**, drawn with SDL2 and the same to the pixel for most of them
  ([the look](#the-look)).
- **The original's behaviour**: the splash, the first-time wizard, safe mode, recovery after a
  crash, the CD check, the command line, one game at a time ([using it](#using-it)).
- **DXEngine where the original starts its own engine**:
  [DXEngine](https://github.com/JuggyMcNutty/DXEngine), Port Ex Machina's, in the build made
  for linux-x86_64. The launcher starts it through `System/run-game.sh` and stays with it until
  the game ends ([the game and the launcher](#the-game-and-the-launcher)).

It changes only to fix a defect, a missing feature counting as one.

It is not:

- **DXLauncher**: no profiles, no game finder, no settings beyond the wizard's, no pad on its
  screens, no DXController.
- **A way to run the original's engine**: it runs no Windows code, so its detection finds no 3D
  device ([where it differs](#where-it-differs-from-the-original)).
- **An app of its own**: it lives in the game's `System/` folder and plays that install.

It is for:

- Port Ex Machina itself;
- anyone who wants the original's launcher, as the game ships it, on Linux with DXEngine;
- anyone reading how `DeusEx.exe` behaves beside its reverse-engineering record,
  [dx-reverse-info](https://github.com/JuggyMcNutty/dx-reverse-info).

## Status

The recreation is whole:

- **The launch sequence**, down every road it can end by (`src/launch/`), and the core it
  decides with (`src/core/`): the command line's three parsers, the first-run gates and the
  entry tree, the crash sentinel, the single-instance handoff, the CD check, the game's strings,
  the save migration, safe mode's flags, the Renderer list and the Detail settings.
- **The screens** (`src/gui/`, `src/wizard/`): the splash, the wizard's six pages and the two
  message boxes.

It is verified three ways:

- by unit tests of each part, which need no display and which CI runs on pull requests
  ([building by hand](#building-by-hand));
- by a live check of every road a player can take ([checking it live](#checking-it-live));
- by its screens laid beside the original's under Wine ([the look](#the-look)).

<table>
  <tr>
    <td width="33%"><img src="docs/screenshots/renderer.png" width="100%"
        alt="The first-time wizard's page of 3D devices"></td>
    <td width="33%"><img src="docs/screenshots/safe-mode.png" width="100%"
        alt="Safe mode's options for diagnosing problems"></td>
    <td width="33%"><img src="docs/screenshots/recovery.png" width="100%"
        alt="Recovery: the last run did not shut down properly"></td>
  </tr>
  <tr>
    <td align="center">The wizard's renderer page</td>
    <td align="center">Safe mode's options</td>
    <td align="center">Recovery, after a crash</td>
  </tr>
</table>

Each is the recreation's own drawing, the same to the pixel as the original's under Wine on an
install without `Help/LogoSmall.bmp`; where it is there, the logo band both draw is the same to
the pixel too ([the look](#the-look)).

### Known defects

None open in Port Ex Machina's
[`bugs.md`](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/bugs.md#main-the-recreation-dxlaunchers-main).
A bug:
[where to report it](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/README.md#reporting-bugs).

## Requirements

What it needs, to run, to be built and to be checked:

| What | For |
|---|---|
| Linux on x86_64, glibc 2.28 or newer | the engine `scripts/recreation.sh` installs, linux-x86_64's build |
| your Deus Ex install, its `System/DeusEx.exe` in place | the recreation lives in it; `install` refuses a folder without `DeusEx.exe`, and the wizard takes its window's icon from it |
| SDL2 and SDL2_ttf | the screens |
| a font: Wine's or Proton's, else Liberation Sans, DejaVu Sans or Noto Sans | the screens' text ([the look](#the-look)) |
| `xdg-open` | the two web links: Safe Mode's web button and the Driver page's link |
| OpenAL Soft (`libopenal.so.1`), the system's | the engine ([why the system's](#notes-and-gotchas)) |
| a GPU driver with Vulkan, or with OpenGL 4.2 | the engine drawing on the GPU; with neither it draws on the CPU |
| CMake 3.16 or newer, a C11 compiler, pkg-config, SDL2's and SDL2_ttf's development files | building it: on Ubuntu `libsdl2-dev` and `libsdl2-ttf-dev`, with `fonts-wine` for the original's font, as CI installs them; on Arch `sdl2-compat` and `sdl2_ttf` |
| what `scripts/dx.sh deps linux-x86_64` fetches | building the engine, through Port Ex Machina |
| Xvfb, xdotool, ImageMagick's `import`, libX11, `pgrep` and Python 3 | the live check |

## Getting it

The recreation is built from source, then installed in the game's `System/` folder.

### With Port Ex Machina

Port Ex Machina's workspace fetches this branch beside the engine, builds both and installs
them in the game
([its quick start](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/README.md#quick-start)):

```sh
mkdir deusex && cd deusex            # the parent folder: a name without a space
git clone https://github.com/JuggyMcNutty/port-ex-machina.git && cd port-ex-machina
scripts/dx.sh fetch                  # the engine and the launcher's branches, main among them
scripts/dx.sh deps linux-x86_64      # the SDK and the sysroot the engine is built with
scripts/recreation.sh build          # main into build/main/launcher, and the engine
scripts/recreation.sh test           # main's unit tests
scripts/recreation.sh install [<GameDir>]   # both into the game's System/ folder
```

What `install` puts where: [installing](#installing). The other commands:

| Command | What it does |
|---|---|
| `scripts/recreation.sh run [<args>]` | starts the `DeusEx` installed in `gamefiles/`, with those arguments, as a player starts it |
| `scripts/recreation.sh check [<GameDir>]` | the live check, its screens and logs in `build/main/livecheck` |
| `scripts/recreation.sh uninstall [<GameDir>]` | takes out what `install` put there |

`<GameDir>` is the game's own folder, the one that holds `System/`. Left out, it is the
`gamefiles/` folder beside the repositories, where the workspace keeps your install.

### Building by hand

With CMake alone, in this branch's folder:

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build      # CMake 3.20 or later; else cd build && ctest
```

- **What it builds**: `DeusEx`, `pageshots` and the tests. `-DDXL_SCREENS=OFF` builds the core
  and its tests alone, without SDL2.
- **The tests** need no display. Two are skipped where what they need is missing:
  - `test_gamefiles` checks a real install where `gamefiles/System` holds one (a link to it, as
    the workspace makes);
  - `test_wizard` clicks through the pages drawn into memory where a font is found.
- **`build/pageshots <System dir> <out dir>`** draws every screen as a `.bmp`, with no display,
  from an install's strings and configuration, writing nothing in the install.

To install by hand:

1. `cmake --install build --prefix <GameDir>/System` puts `DeusEx` and `run-game.sh` in the
   game.
2. Copy the engine's `DXEngine` and `DXEngine.pk3` beside them, and its `libopenal.so.1` too
   where the system has no OpenAL Soft.

### Installing

`DeusEx` goes in the game's `System/` folder, beside the original's `DeusEx.exe`, with
`run-game.sh` and the engine's `DXEngine` and `DXEngine.pk3`. `scripts/recreation.sh install`
puts these four there and touches none of the game's files. Then start `System/DeusEx` from
any folder ([using it](#using-it)).

**While `DeusEx` is there, the original game does not start under Wine or Proton**: it takes
that file for its `DeusEx` package and stops at its start ("ReadFile beyond EOF")
([a package's file](https://github.com/JuggyMcNutty/dx-reverse-info/blob/main/core-dll.md#packages-and-linkers)).
`scripts/recreation.sh uninstall` takes the four files out again; what the runs wrote stays
([what it writes](#what-it-writes)).

### Checking it live

`tools/livecheck.py <GameDir> <out dir>`, or `scripts/recreation.sh check`, runs every scenario
its header lists, end to end, with `DeusEx` installed:

- the first run's wizard, and a second start handed to the game;
- `-changevideo`'s Renderer page;
- safe mode;
- a crash and recovery;
- the CD prompt;
- an `INI=` with a space in its name;
- `-server`, `-make`, `-consolecommand=` and `-testrendev=`.

It runs on a copy of the install (the files a run writes copied, the rest linked) and on a
private X display where `xdotool` clicks, so neither the install nor the desktop is touched. Its
screens and logs go in the out dir; its exit code is the number of checks that failed.

## Using it

Start `System/DeusEx` from any folder, with the original's command line. Like the original, it
knows the game by its own folder and its package by its own name.

- **The first time** (while the ini's `FirstRun` is under 400, as in a fresh install), it shows
  the first-time wizard: the Renderer page, the Driver page after Direct3D, the Detail page,
  then Run!.
- **Every time after**, the splash, then the game. The splash stays until the engine is up.
- **After a crash**, Recovery Mode: run the game, run it in safe mode, change the 3D device, or
  open the game's web page.

The options it acts on itself, as the original does:

| Option | What it does |
|---|---|
| `-firstrun` | the first-time wizard, whatever `FirstRun` says |
| `-changevideo` | the wizard's Renderer page first |
| `-safe`, or `readini` anywhere in the line | the Safe Mode page |
| `-nodetect` | the Renderer page without its detection run |
| `-log` | no splash; there is no log window ([where it differs](#where-it-differs-from-the-original)) |
| `LOG=<file>`, `ABSLOG=<file>` | the log in that file, `LOG=`'s from `System/`; found empty, no log |
| `INI=<file>`, `USERINI=<file>` | other ini files, from `System/` (each part found in any case) or absolute |
| `-server` | a dedicated server: no splash and no wizard, so no display is needed; it neither hands its line to a running game nor takes one |
| `-consolecommand=<cmd>` | ends at once, with no game |
| `-testrendev=<device>` | marks that device incompatible in the ini, writes an empty `Detected.ini` and ends: the Renderer page's detection run |
| `-make` | the original's critical error, then exit 1 |
| `Server`, `NewWindow`, `changevideo` or `TestRenDev`, anywhere | the start is not handed to a running game |

The whole line goes on to the engine, which reads the rest: the map or address to start on,
`EXEC=`, `-server`, safe mode's flags
([what DXEngine reads](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/NATIVES.md#the-command-line)).
How each flag is matched:
[the parsers](https://github.com/JuggyMcNutty/dx-reverse-info/blob/main/cli-flags.md).

### Environment

The variables a run takes from its environment:

| Variable | What it does |
|---|---|
| `DXL_FONT`, `DXL_FONT_URL`, `DXL_FONT_MSG` | a `.ttf` or `.fon` file for the pages, the Driver page's link and the message boxes, tried before the fonts it looks for ([the look](#the-look)) |
| `DXL_ENGINE_ARGS` | more of the engine's own options, for a scripted run (`--timeline=<file>`) |
| `DXE_DISPLAY_BACKEND` | the engine's window: `run-game.sh` asks for `SDL3`, the one with the pad, unless this names another |

## Notes and gotchas

What a player may meet, and what to do about it:

- **Installing it stops the original from starting** under Wine or Proton, until you uninstall
  it ([installing](#installing)).
- **The first run chooses the software renderer.** Detection finds no 3D device here
  ([why](#where-it-differs-from-the-original)), so the Renderer page lists the software
  renderer alone and DXEngine draws on the CPU.
  - For the GPU, pick **Show all devices** and choose any other device, Direct3D or OpenGL:
    DXEngine then draws with its Vulkan device.
  - Where Vulkan does not start, its OpenGL device draws for that run; where neither starts,
    it draws on the CPU
    ([which device draws](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/ENGINE.md#rendering)).
  - `-changevideo` opens the page again.
- **A `Settings.json` comes before that choice.** DXEngine reads
  `~/.config/DXEngine/Settings.json` where there is one, and its `Type` decides the device
  before the ini's `GameRenderDevice` does. The recreation never writes it.
- **The engine needs the system's OpenAL Soft.** `install` copies `DXEngine` and `DXEngine.pk3`,
  not the `libopenal.so.1` built beside them. On a system with none the engine cannot start:
  the launcher's box says "no engine at …", and `DeusEx.log` names the missing library.
- **One game at a time, for each user.** A second start hands its command line to the running
  game and exits ([how](#the-game-and-the-launcher)); so does a start from another install, a
  copy or a mod's folder.
- **A crash leaves `Running.ini`.** It is made before the game starts and deleted when the game
  ends cleanly. Left behind (a crash, a game killed, the CD prompt cancelled), it makes the next
  start open Recovery Mode, whose Cancel deletes it.
- **Steam's install needs its `GOTY_1` folder.** The CD check looks for `Textures/Palettes.utx`
  under the ini's `CdPath`: GOG's points at the game's own folder, Steam's at `GOTY_1`. A copy
  without that folder asks for the CD at every start.
- **Safe mode keeps the original's dead boxes.**
  - "Disable 3D sound hardware" also decides the flags of the three boxes below it ("Disable 3D
    video hardware", "Run the game in a window (rather than fullscreen)", "Run in standard
    640x480 resolution"), which do nothing themselves, as in the shipped game
    ([the shipped bug](https://github.com/JuggyMcNutty/dx-reverse-info/blob/main/wizard.md#-shipped-bug-three-safe-mode-checkboxes-are-dead)).
    With the boxes as the page opens them, the flags come out as meant.
  - "Reset all configuration options to defaults" deletes `DeusEx.ini`: the run that follows
    makes it again from `Default.ini` and opens the first-time wizard.
- **Its screens take a mouse and a keyboard**, as the original's do: Tab, Enter, Escape, the
  arrows, and Alt with an underlined letter. A pad does nothing there.
- **With no display or no font, it shows nothing.** Where SDL finds no display, or none of the
  fonts it looks for is there and `DXL_FONT` names none, a run that needs a screen ends as
  though it were cancelled, the first run among them, with the reason in the log and on stderr.
- **It goes by its real file.** A symbolic link to `DeusEx` starts the file it points at, in
  that file's folder. A copy under another name takes that name for its package: it reads and
  writes `<Name>.ini`, logs to `<Name>.log` and shows `Help/<Name>Logo.bmp` as its splash.

### What it writes

In the game's `System/` folder:

| File | What |
|---|---|
| `DeusEx.ini` | the game's ini, made from `Default.ini` where there is none; it takes the wizard's choices (`FirstRun`, `GameRenderDevice`, the Detail page's settings) and detection's `DescFlags`, and the engine adds sections of its own |
| `User.ini` | the player's ini, made from `DefUser.ini` where there is none |
| `DeusEx.log` | each run's log, written afresh, the engine's output in it |
| `Running.ini` | there while the game runs ([a crash](#notes-and-gotchas)) |
| `Detected.ini`, `Detected.log` | the Renderer page's detection run |
| `ShotNNNN.bmp` | the game's screenshots |

Outside it:

- `deusex-launcher.lock`, and a socket for each client launcher running, in `$XDG_RUNTIME_DIR`
  (else `/tmp/deusex-launcher-<uid>`);
- the engine's own folder, `~/.config/DXEngine`, with its last run's log,
  `DXE-Log-LastRun.txt`.

## Where it differs from the original

Each adapts the original to desktop Linux, by the owner's choice:

- **The game is a program of its own**, started and waited for
  ([the game and the launcher](#the-game-and-the-launcher)); the original's process becomes the
  game.
- **Detection finds no 3D device.** No Windows driver starts here, so the Renderer page leaves
  every device incompatible and picks the software renderer, unless the configuration says
  otherwise ([`renderdev.h`](src/core/renderdev.h); [what to do](#notes-and-gotchas)).
- **Safe mode and the game's `RELAUNCH` relaunch after the run has ended**, this process
  becoming the launcher again; the original starts a second process while it is still ending.
- **A missing splash bitmap is not fatal**: no splash shows. The original asserts and dies.
- **Web pages open with the desktop's handler** (`xdg-open`).
- **No log window.** The original opens one every run, shown with `-log`; here `-log` only
  keeps the splash away, and the log is the file, `<Package>.log`, as the original's is too.
- **The window frames are the desktop's.** The wizard's carries the game's icon from the
  install's `DeusEx.exe` ([`peicon.h`](src/core/peicon.h)); the message boxes and the splash
  have none, as in the original.
- **A flag's name ends at a space, a `?` or the line's end** (`ParseParam`,
  `src/core/cmdline.c`). The original's (`Core.dll` `0x10146d00`) checks nothing after it, so
  there `-safemode` counts as `-safe` and `-log` is found in `-LOG=<file>`
  ([the parsers](https://github.com/JuggyMcNutty/dx-reverse-info/blob/main/cli-flags.md)).
  - Both take `/` as a switch, and a Linux path is full of them: the original's rule would find
    `-server` in `INI=/srv/server/x.ini`. A path that ends in a flag's name still counts.
  - The `?` is for a URL's options: the game's dedicated-server `RELAUNCH` puts `-server` among
    them.
  - `tests/test_cmdline.c` asserts the launcher's way.
- **A second start forwards its line without the program's path**
  ([`launch.c`](src/launch/launch.c)): the original sends the raw line cut at its first space,
  so a path with one (Steam's `Deus Ex`, GOG's `GOG Games`) is cut inside itself and the
  running game opens a piece of it
  ([the forward](https://github.com/JuggyMcNutty/dx-reverse-info/blob/main/launch-flow.md#1-single-instance-forwarding-0x10908a300x10908cd1)).
- **A second start forwards to the newest running client**, where the original asks the newest
  copy's log window alone and, when that is a server's, finds no browser and starts a second
  game
  ([the forward](https://github.com/JuggyMcNutty/dx-reverse-info/blob/main/launch-flow.md#1-single-instance-forwarding-0x10908a300x10908cd1)).
- **An empty `INI=` or `USERINI=` is none**, the game's own file, as DXEngine takes it: the
  original's empty name ends in a critical error at start, and an empty `USERINI=` plays with no
  key bindings and saves nothing.
- **A CPU that is not x86 has no MMX** to the Detail page
  ([`machine.c`](src/platform/posix/machine.c)), which takes its low sound settings then, 11025
  Hz among them, as the original's does on a CPU without it.
- **Environment variables of its own** ([environment](#environment)).

## The game and the launcher

How the launcher stays with the game it starts, and what the two say to each other.

**In the original** the process becomes the game, so its launcher code stays for the whole run.
It:

- keeps the mark of a game running that a later start finds;
- closes the splash when the engine is up;
- hands on what a second start forwards;
- deletes `Running.ini` when the game ends cleanly.

**Here** the engine is a program of its own. The launcher starts `run-game.sh` beside it with
the command line as given, stays as its parent and does the same, the engine's output going
into its log. For the game's `RELAUNCH` it also starts `DeusEx` again, which the original's
engine does itself.

The two talk over a socket whose descriptor the engine finds in `DXL_LAUNCHER_FD`, one text
line a message:

| From | Line | Meaning |
|---|---|---|
| the engine | `hello` | it speaks this line; an engine silent for 2 s is taken not to, and the splash closes |
| the engine | `ready` | it is up, its first map in: the splash closes, as the original's does when the engine exists |
| the launcher | `TakeFocus` | a second start forwarded its command line: the game's window to the front |
| the launcher | `Open <url>` | then the command line's first word, unless it starts with `-`: travel there |
| the engine | `relaunch <line>` | the game's `RELAUNCH`: when the game has ended cleanly, the launcher starts again with that command line alone, as the original's starts `DeusEx.exe` with it ([`RELAUNCH`](https://github.com/JuggyMcNutty/dx-reverse-info/blob/main/core-dll.md#relaunch)); after a crash, not |

A forwarded command line that arrives before `ready` is dropped, as the original's log window
drops one before its main loop runs.

`run-game.sh` starts the engine from `System/` with:

- the ini of the launcher's package (`DeusEx.ini`, or the ini of the package the launcher is
  renamed to: `DXL_PACKAGE`) and `User.ini`, the files the launcher opened, in whatever case
  the install has them (`DXL_INI`, `DXL_USERINI`);
- `--verbose`, so that its log streams into the launcher's and a critical error opens the
  engine's own window, as the original's box;
- the options in `DXL_ENGINE_ARGS` ([environment](#environment));
- the command line as one string, `--cmdline=`
  ([what the engine reads of it](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/NATIVES.md#the-command-line)).

Asked to stop (SIGINT, SIGTERM, SIGHUP), the launcher sends the game SIGTERM, and SIGKILL if it
still runs 5 s later
([how the engine takes them](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/ENGINE.md#running-it)).
DXEngine quits on SIGTERM as a closed window does, a `-server` run's too, so the game ends
cleanly; a game killed ends as a crash does ([`Running.ini`](#notes-and-gotchas)).

## The look

The screens are the original's, drawn with SDL2: each control where `Window.dll`'s and
`DeusEx.exe`'s dialog templates put it
([page layouts](https://github.com/JuggyMcNutty/dx-reverse-info/blob/main/wizard.md#page-layouts)),
in the colours, fonts and details the original shows under Wine.

Every word on the pages is the game's own, from its `.int` files, in its language. Text is
unsmoothed and unkerned, as Windows draws it.

**The fonts** come from a Wine or Proton install:

| Font | For |
|---|---|
| MS Sans Serif (`sserife.fon`) | the pages |
| Arial at 12 pixels | the Driver page's link |
| Tahoma 8 pt | the message boxes |

Without them, Liberation Sans, DejaVu Sans or Noto Sans stand in, or the fonts the
[environment](#environment) names.

**The error box's icon** is Wine's `user32.dll` `IDI_HAND`, read from the same install
([`peicon.h`](src/core/peicon.h)) and blended as Wine blends it
([`dialog.c`](src/gui/dialog.c)); without Wine, one is drawn.

**Beside the original.** `tools/pageshots.c` draws each screen with no display. Laid beside
captures of the original under Wine on GOG's install, which has `Help/LogoSmall.bmp` as Steam's
does, 12 of the 15 screens are the same to the pixel, the logo band too: the logo static's
window takes the bitmap's size, its 3-pixel frame inside, and the bitmap is shrunk into what is
left as Wine's `StretchBlt` shrinks it ([`gui.c`](src/gui/gui.c), `dxl_bitmap_framed`).

The other three:

- **The splash** differs only in its picture, which Wine shows colour-reduced.
- **The Renderer page**, captured after its detection ends, and **the page after it**, Detail
  for the capture's one device, the software renderer, show other moments of the same pages.

The Renderer list's scroll bar, shown past 8 devices, is drawn in the classic look, with no
capture to compare it with.

## The port branches

DXLauncher began from this launcher, and every port branch keeps its entry decision, command
line, crash sentinel and config
([the layers](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/PORTING.md#the-layers)).

- Each port branch's DXLauncher is released for its platform with the engine in
  [Port Ex Machina's releases](https://github.com/JuggyMcNutty/port-ex-machina/releases).
- Nothing merges between the branches, `main` included: a change crosses only by a deliberate
  cherry-pick
  ([the branches](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/PORTING.md#the-branches)).

| Branch | Platform | Its launcher |
|---|---|---|
| `main` | desktop Linux | the original, recreated almost 1:1: no additions but [its adaptations to Linux](#where-it-differs-from-the-original), no port |
| `linux-x86_64` | desktop Linux on x86_64: the repository's default branch, where the project is developed | DXLauncher, the desktop's own launcher ([its `LAUNCHER.md`](https://github.com/JuggyMcNutty/dxlauncher/blob/linux-x86_64/docs/LAUNCHER.md)) |
| `linux-aarch64` | Linux on aarch64 with an ordinary distribution, cross-built or native | DXLauncher, as linux-x86_64 has it ([its `LAUNCHER.md`](https://github.com/JuggyMcNutty/dxlauncher/blob/linux-aarch64/docs/LAUNCHER.md)) |
| `windows-x86_64` | Windows 10 (1903) or newer on x86_64, cross-built by llvm-mingw | DXLauncher, as linux-x86_64 has it, on Windows' own calls ([its `LAUNCHER.md`](https://github.com/JuggyMcNutty/dxlauncher/blob/windows-x86_64/docs/LAUNCHER.md)) |
| `portmaster` | PortMaster's aarch64 handhelds, as one package | DXLauncher, linux-aarch64's, tailored to a handheld's screen and pad ([its `LAUNCHER.md`](https://github.com/JuggyMcNutty/dxlauncher/blob/portmaster/docs/LAUNCHER.md)) |
| `xbox360` | the Xbox 360, an RGH or JTAG console | DXLauncher, linux-x86_64's, a title of its own tailored to the console ([its `LAUNCHER.md`](https://github.com/JuggyMcNutty/dxlauncher/blob/xbox360/docs/LAUNCHER.md)) |
| `android` | Android 11 or newer on arm64, a handheld with a pad or a phone by touch | DXLauncher, linux-aarch64's, tailored to the app ([its `LAUNCHER.md`](https://github.com/JuggyMcNutty/dxlauncher/blob/android/docs/LAUNCHER.md)) |

## Documentation

Where the rest is written down:

- [dx-reverse-info](https://github.com/JuggyMcNutty/dx-reverse-info), the original binaries
  read; for this launcher,
  [`launch-flow.md`](https://github.com/JuggyMcNutty/dx-reverse-info/blob/main/launch-flow.md),
  [`wizard.md`](https://github.com/JuggyMcNutty/dx-reverse-info/blob/main/wizard.md) and
  [`cli-flags.md`](https://github.com/JuggyMcNutty/dx-reverse-info/blob/main/cli-flags.md).
- DXEngine's
  [`ENGINE.md`](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/ENGINE.md#running-it):
  running the engine, its line to a launcher, its settings; and its
  [`NATIVES.md`](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/NATIVES.md): where the
  engine differs from the original.
- Port Ex Machina's
  [`scripts/recreation.sh`](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/scripts/recreation.sh),
  whose header has the recreation's commands, and
  [`PORTING.md`](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/PORTING.md):
  how the port branches are kept.
- [`tests/fixtures/README.md`](tests/fixtures/README.md): the stand-ins for the game's files
  that the tests read.

## License

[zlib](LICENSE). Deus Ex belongs to its owners; this project is not affiliated with or endorsed
by them.
