# Port: Xbox 360 (xsdk)

The Xbox 360 on its retail kernel and dashboard: an RGH or JTAG console running DashLaunch with
xbdm, the debug monitor. The port is two titles, cross-built from a PC by the toolchain of
[xsdk](https://github.com/xenosworks/xsdk), a homebrew SDK built from public reverse engineering:

- `DXEngine.xex`, the engine, a title of its own;
- `DXLauncher.xex`, DXLauncher, a title of its own beside it.

This doc is a developer's. A player's guide is [the branch's README](../../README.md).

## Status

What runs on the console, and what is open.

**The engine**, DXEngine's `xbox360` branch, runs on the console:

- **As a dedicated server**, Liberty Island loads and its scripts run as on the desktop, the
  server's screen on the TV.
- **As the game**, the intro and Liberty Island play on the TV at 720p, drawn by the Vulkan device
  on vulkan4xenon as on the desktop, its HUD too, or by the software device.
- **The sound** plays, and its mix recorded on the console is the desktop's. No sound has been
  listened to on the TV.
- **DXCapture's scripted runs** show the game as the desktop's runs of the same consoles do, but for
  the differences [Verified](#verified) names, each in
  [bugs.md](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/bugs.md).
- **The engine's thread is the limit** of the frame rate ([Performance](#performance)): its meshes
  and some of its passes over the actors are worked out on the CPU's other five hardware threads,
  the Vulkan device on one of them.
- **Saves cross**: a save made there loads on the PC, and the PC's there.
- **A new game** started from the game's menu plays the intro and Liberty Island within the title's
  memory by scripted runs, and a long session into UNATCO HQ too.
- **A public server** joins from the game's own Multiplayer menu and plays.

**DXLauncher's title** plays the game there:

- It starts with no first run's pages: the game's profile is made from `game:/Game` at its first
  start. With GOG's offline installer there in place of the game, the one page left offers to unpack
  the game from it.
- It hands the game over to the engine's title, which hands back as it ends. The launcher's next
  start records the game's end as its wait on the game does on a desktop.
- Its pages are the console's: the big screen alone, the pad's hints from the first frame, no
  desktop, deleting for good, the game full screen, the settings cut to what the console can use,
  the mods dropped in `game:/Mods` each a switch on Home's Mods, and DXController always on.

**Open**, each by its ID in bugs.md
([the engine's](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/bugs.md#eng-the-engine-its-input-and-its-config)):

- A frame is held at a conversation's camera cut, the first sight of a room, an InfoLink, a bark or
  a fight's start (ENG.68, ENG.70).
- A client stalls about once a minute on one public server's map (ENG.76).
- Fixed, the owner's play on the console due: the title's memory through Liberty Island and UNATCO
  HQ (ENG.62, ENG.69), a line of speech's start (ENG.67), the keyboard at a field DXController's own
  keyboard types into (ENG.71), DXController's focus frame and the pad on a screen opened in play
  (ENG.72).
- The console's own defects are in [Gotchas](#gotchas).

## Build and run

From Port Ex Machina, the port is fetched, built, sent to the console over xbdm and started there:

```sh
# from Port Ex Machina
scripts/dx.sh deps   xbox360          # xsdk, its toolchain, SDL-xenon and vulkan4xenon
scripts/dx.sh build  xbox360          # DXEngine.xex, and DXLauncher.xex by the xbox360 preset
scripts/dx.sh deploy xbox360 --game   # build, stage, send the app, and the game once
scripts/dx.sh run    xbox360          # start the engine there, its log here until it ends
```

### What `deps` fetches

Each at the commit `port.sh` pins:

- **[xsdk](https://github.com/xenosworks/xsdk)**, into `deps/toolchains/xsdk-<commit>`.
- **Its toolchain**, which its
  [build script](https://github.com/xenosworks/xsdk/blob/9e6de98f6b5d737bce0fecd2864edae94bdd2637/tools/toolchain/build.sh)
  builds: GCC 15.3, binutils 2.47 and newlib 4.6 for `powerpc-xsdk-elf`.
  - It goes into `deps/toolchains/xsdk-gcc-<hash>`, the hash of
    [that folder](https://github.com/xenosworks/xsdk/tree/9e6de98f6b5d737bce0fecd2864edae94bdd2637/tools/toolchain).
  - It takes 10 GB while it builds and 1.5 GB after.
  - That script's packages are `bison`, `flex`, `texinfo`, `gmp`, `mpfr` and `libmpc`.
- **[SDL-xenon](https://github.com/xenosworks/SDL-xenon)**, SDL 3.4.10 for xsdk, built static into
  `deps/prefix/xbox360` with the port's own driver, renderer and patches ([below](#the-ports-sdl3)).
- **[vulkan4xenon](https://github.com/xenosworks/vulkan4xenon)**, a Vulkan 1.0 subset on xsdk's GPU
  layer, built static into `deps/prefix/xbox360` from a copy of its checkout. The commit pinned
  copies a swapchain's image out to a buffer, as `SDL_RenderReadPixels` asks for a UI script's
  `shot` ([vulkan4xenon#1](https://github.com/xenosworks/vulkan4xenon/issues/1)).

### The port's SDL3

SDL-xenon is built with three things of the port's own:

- **A video driver**, [`sdl3/SDL_xenonvideo.c`](sdl3/SDL_xenonvideo.c), as SDL-xenon has none. It is
  built in as SDL's private driver: one window, the console's 1280x720 screen, SDL's framebuffer
  shown through xsdk's present and Vulkan's surface made by vulkan4xenon's `VK_KHR_display`.
- **SDL's Vulkan renderer**, on vulkan4xenon, which DXLauncher draws its pages with. SDL's options
  offer Vulkan to the desktops alone, so `port.sh` gives its build config Vulkan and the renderer
  ([`sdl3/sdl3.cmake`](sdl3/sdl3.cmake)). The renderer's shaders are the port's, GLSL that xost
  takes ([`sdl3/vulkan/`](sdl3/vulkan), made again by
  [`tools/sdl_vulkan_shaders.sh`](tools/sdl_vulkan_shaders.sh)), as xost refuses SDL's own.
- **Two patches**, [`sdl3/patches/`](sdl3/patches), applied to a copy of SDL-xenon's checkout. One
  asks the surface for no usage it does not offer. The other destroys the old swapchain before one
  is made again, as vulkan4xenon takes one at a time.

### The toolchain file

[`toolchain.cmake`](toolchain.cmake) is
[xsdk's own toolchain file](https://github.com/xenosworks/xsdk/blob/9e6de98f6b5d737bce0fecd2864edae94bdd2637/cmake/xsdk.cmake),
given those folders through the `paths.cmake` that `deps` writes. The engine builds with it from
[`engine.cmake`](engine.cmake).

xsdk, SDL-xenon and vulkan4xenon are pinned together and move together: a change of
[xsdk's toolchain](https://github.com/xenosworks/xsdk/tree/9e6de98f6b5d737bce0fecd2864edae94bdd2637/tools/toolchain)
changes the ABI everything is built for.

### Sending and starting

**`deploy`** sends the staged app into `DEVICE_APPDIR` (`Hdd:\Apps\DeusEx`), which is `game:\` to a
title started from there:

- It sends only the files whose MD5 differs from what the last deploy sent, each in place of the
  console's copy, which is kept nowhere, and read back.
- Nothing else there is deleted: a file the build no longer holds stays.
- It makes the `Mods` folder there, where the launcher takes the player's mods from.
- `--game` sends the game into its `Game` folder, from the `gamefiles/` beside the repositories. It
  sends the game's own folders alone, `Help`, `Maps`, `Music`, `Sounds`, `System` and `Textures`,
  without the IDA databases, crash dumps, logs and engine inis there.
- `--run` runs `run` after.

**`run`** starts `DXEngine.xex` as the dashboard would, and prints the title's log (`DXEngine.log`,
beside it) as it comes, until the title ends. Where no title starts within 90 s it gives up, saying
so.

**The engine's words.** A title starts with no command line: the engine takes its words from
[`packaging/DXEngine.args`](packaging/DXEngine.args) beside it, one a line. The app ships it with
`--no-launcher` and the game's folder, `game:\Game`.

**A dedicated server.** Its words there (`--server`, `--url=<map>`) put the server's screen on the
TV: the map, the console's address and port, the players, the ticks, the memory and the log's last
lines. A pad's Back stops it.

### Reaching the console

The console is reached over xbdm on TCP 730 at `DEVICE` (`192.168.1.118`), with no password.
Override with `DEVICE` and `DEVICE_APPDIR`.

- [`tools/xbdm.py`](tools/xbdm.py) is the client every step goes through, and a tool of its own:
  `info`, `ls`, `stat`, `get`, `put`, `mkdir`, `rm`, `mv`, `sync`, `launch`, `running`, `wait`,
  `tail` and `shot` (its header says how). Its `rm -r` refuses a drive's root and a path of fewer
  than two folders, and a file's send or fetch is given time by its size.
- [`tools/netlog.py`](tools/netlog.py) is the PC's end of the title's log over UDP and of the
  engine's heartbeat, where `net_log.txt` beside the title names the PC ([Gotchas](#gotchas)).

### Scripted runs

[`tools/consolecap.sh`](tools/consolecap.sh) runs the engine on the console as DXEngine's
`tools/dxcap.sh dxe` runs it on the desktop, or as a dedicated server as `dxcap.sh dedicated dxe`
runs one
([scripted runs of both engines](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/DEVELOPMENT.md#scripted-runs-of-both-engines)):

```sh
ports/xbox360/tools/consolecap.sh <console> <map> [<secs>]
ports/xbox360/tools/consolecap.sh dedicated <actor> <map> [<secs>]
ports/xbox360/tools/consolecap.sh clean
```

How a run is set up:

- A console class of the DXCapture package, built by `dxcap.sh compile`, drives the game; a server's
  actor drives a dedicated server.
- Its ini is the game's as `dxcap.sh` makes a dxe run's: no uplink, full screen.
- Its Settings.json is dxcap's Vulkan one, without multisampling.

It takes `dxcap.sh`'s `DXCAP_CONFIG`, `DXCAP_INI`, `DXCAP_USERINI`, `DXCAP_SETTINGS`,
`DXCAP_TIMELINE`, `DXCAP_FLAGS` and `DXCAP_PORT`, and the console's own (its header says how):

| Variable | What it does |
|---|---|
| `DXCAP_ENV` | `--env=` words: the engine's development switches and SDL's hints |
| `DXCAP_SOUND=1` | the engine's sound written on the console by SDL's disk driver, in place of the TV's, and brought back as the run's `audio.wav`, 16-bit at the ini's rate, as `dxcap.sh`'s `DXCAP_RECORD=1` records the desktop's: the music off, but with `DXCAP_MUSIC=1` |
| `DXCAP_SAVES=1` | the run on an empty `game:\Game\Save`, the console's own set aside and put back after, the run's brought back |
| `DXCAP_PUT`, `DXCAP_TAKE` | files put on the console for the run and taken away after; files the run makes there brought back and taken away |
| `DXCAP_PATHS` | `Paths=` values before the game's own, in order, as DXLauncher puts DXController's folders or a mod's first |

Two of them need a note:

- **A recording comes slow.** SDL's disk driver waits a buffer's time after each write, so its own
  work adds to each: the file comes 10 to 25% slower than real time, more as the engine's load
  grows, its sounds closer together than the log's clock has them, each as the mix made it. A step
  is read where its own onsets fall, not at the log's time.
- **A game as DXLauncher hands it over.** With `DXCAP_PATHS`, `DXCAP_INI`'s `Engine.Engine:Root=`
  and a Settings.json whose pad is in DXController's mode, a console's run has DXController's
  packages and root window as a game DXLauncher hands over has them.

What a run does on the console:

1. The engine's own `DXEngine.args` is the run's while it runs and put back after.
2. The engine is launched once, after the dashboard has run some 45 s. A title not running 90 s
   after stops the run ([why](#gotchas)).
3. The console is asked little while its dashboard comes back, every 5 s, and a run's results are
   fetched once it has settled again.
4. Each launch's outcome, and a dashboard that never settles, is a line of
   `build/dxcap/runs/x360-launches.txt`.
5. The log, the shots, the inis as the run left them and its engine folder land in
   `build/dxcap/runs/x360-<console>-<time>`, beside the desktop's `dxe-` runs.

The two sides are compared by the logged lines' words, the shots side by side, and a recording by
`tools/dxcap/sound.py`. A desktop's run held to the console's frame rate (`dxcap.sh`'s `DXCAP_FPS`)
sets the physics' steps apart from what the engine does.

`clean` puts back what a run that never finished left -- the console's saves, what it put there, the
engine's words -- and takes the runs' folder away.

## What differs from linux-x86_64

The branch is linux-x86_64's launcher with this port in place of linux-x86_64's and the console's
tailoring on top, each edit a commit of its own. The shared files an edit touches are where a
cherry-pick from linux-x86_64 may meet it.

- **The port**: xsdk's toolchain, the engine's build, its window by an SDL3 video driver of the
  port's own, its words in `packaging/DXEngine.args`, the console reached over xbdm.
  - *Its own files*: `ports/xbox360/*`.
  - *Shared*: `CMakePresets.json` (the host preset native); `ports/linux-x86_64/` down to its
    `port.cmake`, the host build.
- **DXLauncher a title of its own**: the console's platform code where POSIX's will not do.
  - A drive is a path's root, there are no links, and its files are in `game:/DXLauncher`.
  - One title runs at a time: no second launcher, no child program. The game is handed over by
    `xsdk_launch`, and the engine's `--version` is its `DXEngine.version`.
  - The GPU is named, and there is no trash and no app menu.
  - The finder's places are the console's drives, SQLite has no operating-system layer, and
    SDL-xenon is prebuilt.
  - *Its own files*: `src/platform/xbox360/*`, `src/core/finder_places_xbox360.c`,
    `cmake/sqlite_no_os.c`.
  - *Shared*: `CMakeLists.txt` (a port's `DXL_OS`, a platform file it has none of POSIX's; a
    console's title packed by `elf2xex`); `CMakePresets.json` (`xbox360`); `cmake/deps.cmake` (a
    port's prebuilt SDL3 and system libraries); `cmake/sqlite.cmake` (no operating-system layer);
    `src/platform/fs.h` (a port's program suffix, `.xex`); `THIRD-PARTY.md` (SDL-xenon and the
    port's driver, the titles' runtimes, vulkan4xenon).
- **The game's end the next start's** (`DXL_HANDBACK`):
  - A note of the profile, the game's log and its start is written as the game is handed over.
  - The hand-back is what the engine's title gives the launcher's as its launch data: its kept lines
    and `status <code>`.
  - The run's end is recorded from both and taken as a game's end, Home again after a clean one.
  - The engine's own log (`DXL_GAME_LOG`) is kept as the game's at the next start, a hand-back or
    none, for Recovery.
  - The title's words come from `DXLauncher.args` beside it, `--env=` among them (`DXL_ARGS_FILE`).
  - *Shared*: `src/app/run.c` (the note, the hand-back, the end recorded apart from the play; Home
    after a clean end by default); `src/platform/process.h` (`dxl_game_handback`); `src/main.c` (the
    words file).
- **The big screen alone**, the pad's hints from the first frame: no switch, offer, F11, launcher's
  size or window sizing.
  - *Shared*: `src/screens/window.c` (no launcher size or `[Window]` read, no fit to a desktop's
    work area), `src/app/session.h`, `src/ui/kit.{c,h}` (no F11, no fit scale),
    `src/screens/{shell,settings}.c` and `shell.h` (no offer, no `dxl_shell_big`),
    `src/core/settings_table.c` (Big screen and the launcher's size gone), `tools/shots.c` (no
    offer's scene), `CMakeLists.txt`, `tests/CMakeLists.txt`, `tests/test_ui_{scripts,text}.c`.
  - *Shared, for what is gone*: `--big-screen` (`src/main.c`, `src/app/run.{c,h}`,
    `tests/test_play.c`) and the UI scripts' `big` (`src/screens/uiscript.{c,h}`).
  - *Gone*: `src/core/bigscreen.{c,h}`, `test_bigscreen` and the `big_screen*` UI scripts.
- **No desktop**: no app menu, `xdg-open` or folder dialog. Home's The mod's folder... opens the
  launcher's browser at once.
  - *Shared*: `src/main.c`, `src/screens/{window,about,log,shots,mods,firstrun,home,shell}.c`,
    `shell.h`, `window.h`, `src/platform/process.h`, `src/platform/posix/process.c`,
    `src/ui/icon.{c,h}` (no `dxl_icon_save`), `CMakeLists.txt`;
    `tests/test_{process,shell_choose}.c`.
  - *Gone*: `src/platform/desktop.h`, `src/platform/posix/desktop.c`, `test_desktop` and the
    `.desktop.in`.
- **Deleting for good**, after the page's confirm, a profile's settings last: there is no trash to
  put back from.
  - *Its own files*: `src/platform/delete.h`, `src/platform/posix/delete.c`,
    `src/platform/xbox360/delete.c`, `tests/test_delete.c`.
  - *Shared*: `src/app/session.{c,h}`, `src/screens/{shots,saves,profiles}.c`, `shell.h`,
    `CMakeLists.txt`; the `profiles`, `saves_delete` and `shots` UI scripts and their checks in
    `tests/test_ui_scripts.c`, `tests/test_shell_profiles.c`.
  - *Gone*: `src/platform/trash.h`, `src/platform/posix/trash.c` and `test_trash`.
- **The game full screen alone**: no Full screen, Full screen size, window size or `-defaultres`
  row. Every run is full screen whatever the profile's ini says, and the next run on the software
  renderer is by `-nohard` alone.
  - *Shared*: `src/core/settings_table.c`, `src/core/settings.h`, `src/screens/recovery.c`,
    `src/app/run.c` (`commit`), `docs/LAUNCHER.md`; `tests/test_settings.c`,
    `tests/test_ui_scripts.c`, the `recovery` and `settings_roundtrip` UI scripts.
- **`dxl-shots` at the console's one size**, 1280x720 on the big screen.
  - *Shared*: `tools/shots.c`, `tests/CMakeLists.txt`.
- **The settings cut to what the console can use**:
  - No Keyboard & mouse page, vertical sync, HDR, GPU, pad switch, next run without the pad,
    launcher's renderer or render scale.
  - Vulkan and Software are the renderers, and the probe is answered in-process.
  - Anti-aliasing is Off alone (`DXL_NO_MSAA`), vulkan4xenon drawing one sample a pixel.
  - The menu art is drawn by its nearest texel (`DXL_ART_NEAREST`), the port's shaders having no
    pixel-art mode.
  - *Its own files*: `src/platform/xbox360/process.c` (`--probe --ini`).
  - *Shared*: `src/core/settings_table.c` (the rows, the presets),
    `src/screens/{settings,recovery}.c`, `shell.h` (the key rows' capture gone),
    `data/renderers.ini`, `data/engine-settings.json.default`, `tools/shots.c` (no keys scene),
    `docs/LAUNCHER.md`; `tests/test_{settings,renderers,ui_scripts}.c`, the `settings_roundtrip` UI
    script.
- **The console's words**: Welcome, the finder's places and About.
  - *Shared*: `src/screens/{firstrun,about}.c`, `docs/LAUNCHER.md` (the opening, the folders, the
    finder's places, the game handed over).
- **DXLauncher's pages drawn on the GPU**, by SDL's Vulkan renderer on vulkan4xenon
  ([its frame](#dxlaunchers-title)):
  - The GPU is let go as the game is handed over and taken again at the hand-back
    ([LUI.24](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/bugs.md#lui-the-launchers-screens-and-ui-kit)).
  - launcher.ini's `[Launcher]` `RenderDriver=software` asks for the CPU's renderer, which draws
    into the window's own framebuffer.
  - The Controller page's pad model is kept as a picture while it holds still, and held still at
    rest, as the CPU draws it
    ([LUI.23](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/bugs.md#lui-the-launchers-screens-and-ui-kit)).
  - *Its own files*: `ports/xbox360/sdl3/` (the build, the shaders, the patches),
    `ports/xbox360/port.sh`, `src/platform/xbox360/startup.c` (vulkan4xenon linked in).
  - *Shared*: `ports/xbox360/port.cmake`, `src/screens/window.c` (no GPU renderer behind the
    software one), `src/ui/pad3d.{c,h}`, `src/ui/kit.c`, `src/screens/controller.c`
    (`DXL_PAD_STILL`).
- **The console's places fixed**:
  - The game's profile is made from `game:/Game` at the first start: no first run's pages, no game's
    folder or engine to choose, the one page left saying where the game goes (`DXL_GAME_FOLDER`).
  - The mods are in `game:/Mods`, which deploy and the first start make, each a switch on Home's
    Mods, a mod's profile made at its first switch (`DXL_MODS_FOLDER`).
  - DXController is always on, its row held on, with no mapping wizard (`DXL_DXC_ALWAYS`).
  - *Its own files*: `ports/xbox360/port.cmake` (the three), `port.sh` (Mods made), `tools/xbdm.py`
    (`mv`).
  - *Shared*: `src/app/run.c` (`first_run`), `src/app/session.c` (the mods folder),
    `src/core/dxcontroller.c`, `src/core/settings_table.c` (no engine or game's folder row),
    `src/screens/{firstrun,home,mods,controller,shell}.c`, `shell.h` (`dxl_shell_make_now`),
    `docs/LAUNCHER.md`.
- **GOG's installer on the console**: with no game in `game:/Game` but GOG's installer there, the
  one page left offers Unpack the game, which unpacks it into that folder. The room on the drive is
  asked by xsdk's `statvfs`, and `dxl_fs_replace` moves the files up by the drive's device path
  ([Gotchas](#gotchas)).
  - *Its own files*: `src/platform/xbox360/fs.c`, `tests/test_xbox360_fs.c`,
    `tests/xbox360/xsdk/kernel.h`.
  - *Shared*: `src/screens/firstrun.c`, `tests/CMakeLists.txt`.
- **A profile's id within FATX's 42 characters** (`DXL_NAME_MAX`), as it names the profile's
  folders.
  - *Its own files*: `ports/xbox360/port.cmake`.
  - *Shared*: `src/core/profile.c`, `src/core/profile.h`.

## The device, as measured

What is probed on the owner's console, not assumed, read over xbdm (`tools/xbdm.py info`):

| What | Measured |
|---|---|
| Console | JTAG; Jasper board (`Platform=Waternoose System=Jasper`) |
| Kernel | 2.0.17559.0, the last update |
| Debug monitor | `xbdm.xex` (XDK 2.0.21076.11), loaded by DashLaunch (`launch.xex`) |
| Dashboard | FreeStyle Dash, the title running at rest |
| Drives xbdm names | `Hdd`, `Hdd1`, `HddX`, `GAME`, `D`, `MUINT`, `OnBoardMU`, `SysExt` |

## Verified

What is checked on the owner's console. A scripted run is `tools/consolecap.sh`'s, set against
linux-x86_64's run of the same console by `dxcap.sh dxe` ([scripted runs](#scripted-runs)). A UI
script drives DXLauncher's pages (`DXL_UI_SCRIPT`, by `DXLauncher.args`' `--env=`).

### The toolchain and the tools

| Check | Result |
|---|---|
| xsdk's test title, `xsdk_test.xex` at xsdk `9e6de98f6b5d`, built here, sent and started over xbdm, its log read back | 662 checks passed and 4 failed, each for the console's setup: no `net_host.txt` beside it naming the PC, no pad on port 1 (state and rumble), the speakers not at Dolby Digital 5.1 |
| `tools/xbdm.py` on the console | `sync` twice (the second sends nothing), a changed file sent in its copy's place, no copy kept, `get`, `rm -r`; `launch`, `tail --while` until the title ended; `shot` of the dashboard, its colours as on the TV |

### The engine

| Check | Result |
|---|---|
| A dedicated server of Liberty Island for 60 s (`--server`, a timeline's `exit`), on the console and on linux-x86_64 from the same engine tree, an ini without the master servers' uplinks | the same lines from the scripts in the same order, and the same collection of the map's: 47,616 objects to 41,490, 173,359 references, 52 actors and 6,073 other objects freed; exit 0 |
| That server's collection | 241 ms on the console, 27 ms on the desktop |
| The server's screen | the display opened at 1280x720, scaled to the 1080p output (the title's log) |
| The intro on the Vulkan device (`Settings.json`'s `Type` `Vulkan`), 50 s, a shot at 40 s and 46 s | every shader compiled on the console by xost; the DX logo as linux-x86_64 draws it, in the engine's shots and in xbdm's screenshot of the same run, each shot read back twice alike; the sound device started; exit 0 |
| The intro on the software device (`Type` `Software`), the same run | its six threads; Ion Storm's logo as linux-x86_64 draws it, still showing at 46 s, where the Vulkan device has reached the DX logo; exit 0 |
| Liberty Island on the Vulkan device, 90 s, shots at 70 s and 85 s | the dock, the statue and the skyline as linux-x86_64 draws them, the HUD too; the title at 343.9 MB after the map's collection; exit 0; its frame rate is [Performance](#performance)'s |
| A QuickSave made on the console by a timeline at Liberty Island's start, loaded on linux-x86_64; linux-x86_64's loaded on the console | each loads, the dock as it was saved, the two sides' shots alike but for the HUD's scale; the console's save is a package as the PC's, little endian throughout |

### DXCapture's consoles

Each on the console by `tools/consolecap.sh` and on linux-x86_64 by `dxcap.sh dxe`, the Vulkan
device without multisampling.

**Their logged lines and their shots**

| Consoles | Result |
|---|---|
| `SpriteConsole`, `FlashConsole`, `DecalConsole`, `CaptureConsole`, `FloatConsole`, `BumpConsole`, `ChurnConsole`, `EventEdgesConsole`, `FireHeatConsole`, `CoronaConsole` | alike |
| `FlightConsole` | alike with the desktop held to 9 frames a second (`DXCAP_FPS=9`), the console's rate in that run |
| `ParticleConsole`, `LaserConsole` | alike; the console's smoke is sparser at its frame rate, the game spawning particles a frame |

**Scripts, the VM, the AI and conversations**, at 1280x720

| Consoles | Result |
|---|---|
| `OpsConsole`, `NameConsole`, `PrecisionConsole`, `SweepVmConsole`, `TweenConsole`, `ConObjectsConsole`, `ConPackageConsole`, `RandomLabelConsole`, `StairConsole` | alike, line for line |
| `TextConsole`, `LevelClockConsole`, `MeshBoxConsole`, `TraceConsole`, `FrobConsole` | alike but where a line follows the frame's time: the menu map's ride, an animation's or a settling crate's state when asked, an NPC on its patrol |
| `NaNConsole`, `Nat6Console` | alike but for a NaN's sign, the CPU's by choice ([the natives' edges](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/NATIVES.md#implemented-not-as-the-original)) |
| `EngineWordsConsole` | alike but for MEMSTAT's figures, the title's memory as the kernel counts it; the music's order after MUSICORDER ([AUD.30](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/bugs.md#aud-the-audio)); and the files of the config cache, the harness's folder linking the game's `.int` files on the desktop alone |
| `AIConsole` | its states alike but 2 to 11 of 174 over seven runs, each a pawn still starting up at its 2 s census; every pawn's changes of state the desktop's, in order |

**Saves, demos and inis**, between the console and linux-x86_64 (`DXCAP_SAVES`, `DXCAP_PUT`,
`DXCAP_TAKE`)

| Consoles | Result |
|---|---|
| `SaveConsole` | its save loaded on its own machine and on the other, both ways: the player, his goals, notes (16-bit characters among them), keys and logs as saved |
| `StartConsole` | its start on a save the same on both |
| `SaveEdgeConsole` | its structs and transient objects as saved, in all four directions |
| `DeleteSaveConsole` | its quick save kept |
| `DemoRecConsole` | its recording of each played on both: the island loaded as a client's and the recorded player followed, a frame of it a frame of the player's |
| `ConfigConsole`, `IniWriteConsole` | the config file the desktop's byte for byte, UTF-16 after FF FE; the ini written back |
| A save's time; the Save Game screen's free space | the console's clock; the console's drive's |
| `CommandConsole`'s `DELETEGAME 77` on a slot holding a file and a folder with a file | the slot gone whole, the run's `Save` empty |

**The script's sockets**, on the console alone

| Consoles | Result |
|---|---|
| `UdpRebindConsole`, `HighByteConsole` | alike |
| `LinkConsole` | alike, its 20 links bound and its loopback echo |
| `NetConsole` | its master server asked and its servers pinged, each answering, no socket failing; `GetLocalIP` the console's address |
| `UdpEdgesConsole` | alike but for a datagram of 5,000 characters, which does not arrive (NET.49) |
| `TcpLinkConsole`, `LinkEdgesConsole` | alike to the end of their connections' talk; their last bytes and a close do not reach the other link of the title, the same in a second run ([NET.49](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/bugs.md#net-the-network)) |

**Rendering**, the shots set against the desktop's at 1280x720 (`tools/dxcap/shots.py`)

| Consoles | Result |
|---|---|
| `SnapSmoothConsole`, `MaskEdgeConsole`, `TileEdgeConsole`, `TileConsole`, `CanvasZConsole`, `MeshConsole`, `DecalLiftConsole`, `FlushConsole`, `MipConsole`, `RenderWordsConsole`, `LightConsole`, `SineTableConsole`, `FaceConsole` | alike |
| `NearConsole`, `HugeTileConsole`, on the software device | alike |
| `WallConsole` (UNATCO HQ), `FogConsole` (02_NYC_Underground), `FogTintConsole` (02_NYC_Bar) | alike, `FogTintConsole`'s tint over the baseline within 1%; each map drawn on the console |
| `ScriptedConsole` | alike but for its random texture |
| `CameraConsole`, `GlowConsole` | alike but for a patrolling bot and a pulse caught at another moment |
| `MirrorConsole` | its floor within half a percent, the scene at ten bits a channel, at DXEngine-xbox360 `44c7dd6f` |
| `CommandConsole` at Liberty Island's dock, its shot after the brightness pass (`GammaCorrectScreenshots`) and before it, with Bloom and without | the darks as the desktop's (below); the means within 0.1 of the desktop's each way, Bloom's glow alike; with `Antialias` `MSAA4x` the shot as without, and DXLauncher writes `Off` there |

That shot's darkest pixels, counted by their luma:

| Luma | 0 | 1 | 2 | 3 |
|---|---|---|---|---|
| The console, at DXEngine-xbox360 `44c7dd6f` | 70,674 | 7,294 | 31,699 | 23,879 |
| linux-x86_64 | 70,661 | 6,231 | 33,036 | 23,278 |

**What a frame's time moves**, the desktop held to the console's rate in the run (`DXCAP_FPS=9`, 60
on the menu's map)

| Consoles | Result |
|---|---|
| `StepConsole` | its texture on the menu's map at 60 frames a second; its steps at each cadence within the desktop's own spread: 19, 16 and 14, the desktop's 17 to 19, 16 to 17 and 13 to 14 |
| `WalkConsole` | alike, line for line |
| `JumpLandConsole` | alike but for the player's start, 0.05 lower |
| `SwimConsole` | its falls, dives and swims alike, each tick's trace its own frame's |
| `GarbageConsole`, `WindowChurnConsole` | alike, their counts and collections |
| `NewGameConsole` | alike but for the first game's pistol, still being drawn when asked; its new game through the intro to Liberty Island at 378.1 MB, within the title's memory |

### Sound

The console's sound by `DXCAP_SOUND`, set against the desktop's `DXCAP_RECORD`, each step read where
its onsets fall (`tools/dxcap/sound.py`'s measures):

| Console | Result |
|---|---|
| `SoundConsole`, its fan behind the wall | 9.9 dB down, as the desktop's, its brightness alike |
| `SoundConsole`, its hearing test | the probes heard and silent alike; the two behind the wall 0.7 dB under the desktop's, within the 2 dB its frame rate moves them there |
| `SoundConsole`, its reverb zone | the shots and their decay alike, tenth by tenth; the pans and the root window's sounds within 0.1 dB |
| `AmbientConsole` | its fan 23.3 dB up from a factor of 0.7 to 20 (the desktop's 23.1) |
| `MonoSumConsole` | its sums within 0.2 dB, the player's three beeps before them too |
| `SolidSoundConsole` | its fan 9.9 dB down in the solid (the desktop's 9.7). The step down comes some 2 s after the move, 2 dB down meanwhile, where the desktop's takes 0.3 s at 9 frames a second as at its own; what holds it is not measured |
| `MusicConsole` | its segments at Galaxy's steps from the slider, -8.9 and -24.5 dB; the game's songs at the desktop's levels |
| `LipConsole`, its lines | they start after their beeps as the desktop's, 0.34, 0.41 and 0.56 s |
| `LipConsole`, its mouth shapes | the desktop's analysis of the voice read at other places in it, the frame a line starts in being longer on the console, as the original counts it ([refuted, AUD.31](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/bugs.md#refuted)) |
| `WavKindsConsole` on the menu's map: the harness's sounds of kinds the game ships none of, the console's by `DXCAP_SOUND` against linux-x86_64's `DXCAP_RECORD`, each read from its own onset (`tools/dxcap/wavkinds.py`) | `Cap8Bit`, `Cap24Bit`, `CapALaw`, `CapMuLaw` and `CapFloat` each its own tone, -8.3 and -12.3 dB, within 0.1 dB of all the capture holds there, as the desktop's, at DXEngine `31905484` |

### Memory

A game with DXController as DXLauncher wires it: its two folders first (`DXCAP_PATHS`), its root
window (`DXCAP_INI`), the pad in its mode (`DXCAP_SETTINGS`).

| Check | Result |
|---|---|
| `ThemeConsole`: the menu's map, the intro, Liberty Island | the collections at 240.2, 303.8 and 345.9 MB resident, at DXEngine `98180361` and DXEngine-xbox360 `9a625525` (ENG.62) |
| `NewGameConsole`, at the same commits | through the island, the intro and the island again at 356.1 MB, played to its end |
| `PlayMemConsole`'s session (DXCAP_CONFIG `Session=True`): a new game through the intro, Liberty Island toured, a quick save and load, toured again, UNATCO HQ held 300 s | within the title's memory, never under 45 MB free, HQ some 100 MB free (ENG.69) |

### DXLauncher's title

| Check | Result |
|---|---|
| `--game=game:/Game --import`, then `--play` with `DXL_ENGINE_ARGS=--timeline=` a 30 s timeline's | the profile made from `game:/Game`, its save among it; then the launcher, the engine and the launcher in turn: the game handed over, its timeline's exit, the hand-back "0, cleanly", `LastRun.ini` written clean, `Running.ini` and the note gone, the dashboard back |
| A game DXLauncher handed over, ended from the PC by another title's start (no hand-back), then DXLauncher started | Recovery: "The last run did not end cleanly", the end of the engine's log (kept from `DXEngine.log`), its pad found ("DXController: the Xbox360 pad active") |
| The pages, driven by a UI script, each shot as a PNG | the big screen at 720p, the pad's hints from the first frame; Home with the profile, its save's snapshot; About with `game:/DXLauncher`'s folders |
| Settings, the same way | its seven pages, no vertical sync, HDR, GPU or Keyboard & mouse, Vulkan the renderer; the Controller page naming the console's pad, "Xbox 360 Controller, SDL's mapping" |
| The pages on SDL's Vulkan renderer, by UI scripts, with Play and the hand-back | the pages as the software renderer draws them, on the TV; Play handing the GPU to the engine, which takes it, the engine's end handing back, the launcher's Home on the GPU again and Play again |
| The Controller page's frame on the GPU, a virtual pad's stick swept | 2.6 ms to draw and 13 to present, some 16 ms a frame |
| A page's frame by SDL's software renderer | 200 to 300 ms |
| Home's Play by a UI script, the engine's title playing a 30 s timeline, then the launcher's title again | Home, the game handed over, its timeline's exit, the hand-back "0, cleanly", Home again with "ended cleanly" and the game's time, the script's second half on the second start |
| DXController in that game | its root window (`ControllerRootWindow`, its 38 places to move between) and the pad active; the mod's `DeusEx.u` made on the console by the launcher's patch (`game:/DXLauncher/data/dxcontroller/`) |
| The first start with no `game:/DXLauncher` (moved aside) | the profile made from `game:/Game` at once, its save copied, Home with no first run's pages; Home's ten buttons on the screen |
| Multiplayer by a UI script | the servers of 333networks' master and of the local network listed, 7 answering, sorted by ping; none joined |
| Hotel Carone in `game:/Mods`, its switch on Mods by a UI script, then off | its profile made at once from the game and the mod, Home with "Mod: HotelCarone"; DXController held off there (a mod's profile); off, `default` again; Settings' Launcher page with no engine or game's folder row |
| A mod's profile whose folder then left `game:/Mods`, Mods by a UI script | its row "GoneMod (not in the Mods folder)" on; switched off, `default` in use again |
| Home's Play by a UI script, the engine's title's 30 s game, then a start whose `DXLauncher.args` names `--profile=elsewhere`; a stale `.dxl-` temporary in the profile's state folder | the end recorded for `default`, the profile played, `launcher.log` saying `--profile=elsewhere` passed over; the temporary gone |
| At dxlauncher `c98c7c6` and DXEngine-xbox360 `c6533223`, by UI scripts: Home, Play, a 40 s timeline's game, the launcher again, quit | the game handed over and handed back "0, cleanly", Home again with "ended cleanly", `launcher.log` holding the game's start and its end, the note gone, the dashboard back; the Vulkan renderer at each start; the menu art sharp |
| At the same commits: Settings' Graphics, Anti-aliasing pressed Right twice | `Settings.json`'s `Antialias` `Off` before and after |
| At the same commits: a script's `shot` of Home before the game and after it | each the page as the TV has it, the swapchain's image copied out by vulkan4xenon |
| GOG's offline installer of the game, 1.112fm (550,072,224 bytes), alone in `game:/Game` as `setup_deus_ex_goty.exe`; the first start by a UI script: Unpack the game, Your profile, Play, a 60 s timeline's game, the launcher again, quit | its 290 files unpacked into `game:/Game` in 2 min 17 s, each the same bytes as linux-x86_64's unpack of it, the installer left there; the profile made from them, the game handed over and handed back "0, cleanly" |

### By hand, with the pad

| Check | Result |
|---|---|
| A public server joined from the game's own Multiplayer, Join Internet, at DXEngine-xbox360 `09f5127b` and dxlauncher `057b4a2` | the start's screen, "DEUS EX" and "Loading"; the join refused for DXController's `DeusEx.u` and handed back, the launcher's "Joining the server" page, the start's "Joining <server>", then the match, played with the mod's layout on the engine's pad, things picked up by X |
| A new game from the game's menu, after DXLauncher's Play | the menus worked by the pad in DXController's mode; the intro; Liberty Island played through its fight and into UNATCO HQ |
| A run out of memory | ends in the engine's hand-back, status 1; DXLauncher's next start opens on Recovery with the engine's error, `std::bad_alloc`, which Home's last run then shows |

Due by hand, the owner's play: half an hour into UNATCO HQ with the decoded speech held to 8 MB
(ENG.69); a new game's name typed on DXController's own keyboard, and a save's on XAM's (ENG.71);
DXController's focus frame, and the pad on a screen opened in play (ENG.72).

## Performance

How fast the game runs on the console, where a frame's time goes, and how both are measured.

Each map at its level start by `--url`, the Vulkan device at 1280x720 without multisampling (the
launcher's defaults), the player taking no damage, as [Measuring](#measuring) plays it. The frames a
second and the milliseconds a frame are the engine's `stat fps` line, read from the engine's shot,
at the DXEngine-xbox360 commit the row names:

| Map | Engine | FPS | Frame | Render |
|---|---|---|---|---|
| `01_NYC_UNATCOIsland`, Liberty Island | `3d9c7080` | 25.8 | 38.8 | 26.0 |
| `06_HongKong_WanChai_Market` | `3d9c7080` | 30.2 | 33.1 | 20.7 |
| `15_Area51_Bunker` | `3d9c7080` | 38.1 | 26.2 | 19.2 |

The title's resident memory after the map's collection:

| Map | Resident | Engine |
|---|---|---|
| `06_HongKong_WanChai_Market` | 284.4 MB | `7718fc79` |
| `15_Area51_Bunker` | 285.5 MB | `7718fc79` |

How to read them:

- The stat line's frame is the mean of the 32 frames before the shot, which differs a millisecond
  either way from run to run.
- The render is the frame's drawing on the CPU, the visibility pass in it; the rest is the tick and
  the view.
- The engine runs on a thread of its own, the main thread waiting on it, and its work there is the
  frame.
- What each change of the engine's gave is in DXEngine's
  [`docs/ENGINE.md`](https://github.com/JuggyMcNutty/DXEngine/blob/xbox360/docs/ENGINE.md).

**The frame is the CPU's.** The device's Lock waits for none of the GPU's frame, which is the
shorter of the two. The engine's thread is on one of the Xenon's six hardware threads, an in-order
core that stalls on each load that misses its cache.

| The GPU on Liberty Island | ms a frame | Engine |
|---|---|---|
| Its frame | 12.3 | `67bccd9a` |
| Of it, the dock's planks near the eye, their detail texture's three bands each a fetch over the whole polygon | 5 | `67bccd9a` |

With no commit recorded: the present's pass takes 1.3 ms and the scene's copy for it 0.5, and 150
draws a frame cost the CPU some 1 ms to submit.

The GPU's time is vulkan4xenon's profile build's (its `make V4X_PROFILE=1`, linked in for a run),
which times each render pass and, with a draw's clock added in a copy of it, each draw.

### Where a frame goes

Where the CPU's time goes, by temporary hooks on the console. Each table is the engine at the commit
it names, its frame that commit's. What stands outside a table has no commit recorded.

**All the threads' work.** A Liberty Island frame is some 78 ms of work on all its threads: 60
frames a second is beyond the console with the original's results.

**The engine's thread.** Its visibility walk and its tick are 9.9 and 9.5 ms of the island's 37.

The walk's shares, by hooks that stretch it to 13 ms:

- its surfaces' grid tests and fills: 4.6 ms;
- the nodes' boxes: 2.4;
- the planes' sides: 1.9;
- the actors filed in its nodes: 2.0, of which `VisibleActor::PassedOver`'s checks are 0.76 ms for
  1,030 actors a frame, 102 of them reaching their box's test.

The next step there is a check kept a frame for each actor, as the occlusion proxies' candidates
keep it.

The tick's scripts, profiled:

- They are some 6 ms on the island, spread over some 50 functions, none alone over a fifth.
- The HUD's 1.6 ms is its scripts', none of the engine's own.
- The script interpreter's cost is spread thin on the console; a virtual call's kept lookup measured
  no faster there.

**A whole frame, part by part**, at DXEngine-xbox360 `a130d115`: Liberty Island from 60 to 90 s of
its start as [measuring](#measuring) plays it, 412 frames of 72.8 ms. Each part is timed on the
engine's thread by a temporary hook, the occlusion grid's stages and the meshes' by their own clocks
(`BspClipper::Stats`, STAT MESH's, on for the run, which add some 1.5 ms).

| Liberty Island's frame, at `a130d115` | ms |
|---|---|
| The visibility pass (`VisibleFrame::Process`, the main view's): the BSP walk, each node's surfaces tested against `BspClipper`'s occlusion grid, the actors' proxies and the portals | 28.5 |
| Drawing what is visible (`VisibleFrame::Draw`) | 22.5 |
| The tick (`ULevel::Tick`) | 11.0 |
| The rest | 10.8 |

Their parts, a dash for each level down:

| Part, at `a130d115` | ms |
|---|---|
| **The visibility pass**, with the views through portals': the walks | 25.7 |
| - the surfaces | 14.6 |
| - - the grid's rows filled | 5.8 |
| - - the polygons clipped | 3.3 |
| - - the polygons set up for the rows | 2.0 |
| - the boxes tested (`IsAABBVisible`) | 4.7 |
| - the proxies split at the planes | 1.5 |
| - the actors | 0.9 |
| The proxies | 4.1 |
| - the level's actors gone through, once a scene | 1.7 |
| **The drawing**: the views through portals, the sky's and the mirrors', with their own walks | 4.6 |
| The opaque actors | 10.3 |
| The translucent, the bay's water stepped in it | 3.7 |
| The BSP's opaque surfaces | 4.0 |
| The meshes, in all (`VisibleMesh::DrawMesh`) | 10.7 |
| - their vertices placed and their normals | 2.0 |
| - their lights set up | 0.8 |
| - the vertices lit | 2.3 |
| - the faces | 3.0 |
| - handed to the device | 2.0 |
| The surfaces handed to the device | 2.4 |
| The surfaces' light and fog maps | 2.3 |
| **The tick**: the actors' | 10.5 |
| - the scripts' events | 6.8 |
| **The rest**: the actors filed into the BSP | 2.3 |
| The windows and the HUD drawn | 2.0 |
| The sound device's update | 1.8 |
| The lights' set-up | 1.7 |
| The present | 1.2 |
| The windows' tick | 0.5 |
| The scripts' `PlayerCalcView` and `PreRender`, the input | no figure of their own |
| The wait for the GPU | none |

The sampler ([measuring](#measuring)) puts the visibility pass at 37% of the frame, the draw at 30%
and the tick at 20%.

**The Vulkan device's own work**, timed at its entry points. It runs on a thread of its own:

| The device, at `bc33442a` | ms a frame |
|---|---|
| In all | 6.0 |
| The surfaces, 650 a frame, 3,500 corners | 2.4 |
| The meshes' triangles, 2,100 | 1.9 |
| The submission | 1.2 |
| The tiles | 0.3 |

**The draw beside the workers**, the means of 1,500 frames by temporary hooks:

| The draw, at `83db081a` | ms a frame |
|---|---|
| The BSP's opaque surfaces, drawn while the scene's workers work out the meshes | 3.7 |
| `FinishMeshes`' wait for the meshes, which are ready before the surfaces | 0.02 |
| The meshes' set-up, before that | 0.9 |
| The opaque actors and the translucent, after | 5.5 |
| The device thread's work | 6.0 |
| Unlock's wait for the frame's last draws | 0.46 |

**The sound's two threads** run on the last hardware thread, not the engine's, where they take turns
with the frame:

| The sound's threads, at `0f543ec4` | ms a frame |
|---|---|
| What moving them off the engine's hardware thread takes off the frame | 4.8 |

**The walk and the light maps on three maps**, the means of 300 frames by temporary hooks, at
`67ae1911` (the merge of DXEngine `319f3ddc`) and `08ad5a59`:

| The walk, at `67ae1911` and `08ad5a59`, ms a frame | Liberty Island | Area 51's bunker |
|---|---|---|
| **Its polygons** (`BspClipper::DrawPolygon`): transformed, with their distances to the planes | 2.55 | 2.01 |
| - clipped | 0.39 | 0.45 |
| - projected, with their edges set up | 1.50 | 0.88 |
| - their rows' ends | 2.44 | 1.84 |
| - the rows given to the grid | 2.94 | 2.11 |
| **Its boxes** (`IsAABBVisible`): the frustum's test | 0.95 | 0.48 |
| - the corners projected | 1.93 | 0.65 |
| - their rows tested against the grid | 1.51 | 0.93 |

On the island that is 2,218 polygons a frame of 5.2 points, 416 of them clipped, 35,500 rows, and
2,650 boxes, 316,000 rows. All of the polygons' steps but the grid's read the view alone.

| At `67ae1911` and `08ad5a59` | Liberty Island | Area 51's bunker | Hong Kong's market |
|---|---|---|---|
| The nodes the walk visits | 3,180 | 1,350 | 990 |
| The nodes whose box the frustum holds | 8,540 | 6,040 | 10,800 |
| **The light maps** (`LightSystem::GetLightmap`), before `f5a6ff38`: in all, ms a frame | 1.9 | 3.8 | 3.4 |
| - their rebuilds, ms | 0.35 | 2.6 | 1.5 |
| - rebuilds a frame | 4 | 2 | 8 |
| - their pages written, ms | 0.12 | 0.8 | 1.3 |
| - the rest, finding each surface's map and its lights: surfaces a frame | 640 | 250 | 180 |

### Tried and not kept

What is ruled out for speed, so that it is not tried again. Each is measured as above unless it says
otherwise.

- **The drawing overlapped with the next tick**: ruled out (the owner's, 2026-11-28). Its prototype
  is kept as a record, never offered: the engine's branch `experimental-performance`, a branch of
  the clone on the development machine, not on GitHub (DXEngine-xbox360 `678270d4`, `09100e77`;
  `--env=DXE_OVERLAP=1`). Liberty Island takes 31.9 to 32.7 ms where 38.3, but:
  - it races the tick, which a net game's replication makes a crash;
  - it takes the frame's `LastRenderTime` a tick late into the AI and the server's relevancy;
  - it puts the device a frame behind the pad.
- **The visibility walk split by rows**: not possible with the same picture. A surface fills a row
  past its node's box, and an actor's box sticks out of it.
- **A coarser occlusion grid**, one row per two of the image's: measured slower. Filled only where a
  polygon covers both rows, so that it hides nothing the image's rows would show, it leaves the
  seams between surfaces open and passes far more. Sampling every other row is faster, but can hide
  what a one-pixel slit shows.
- **The grid's rows as bitmaps**, a bit for each pixel, 64 to a word, each test and fill taking a
  word at a time where the spans' loops take a span: the same answers as the spans', and slower, on
  the console and on the desktop.
- **A bit for each row the spans fill from end to end**, which the boxes' and polygons' tests would
  pass over unread: few rows fill before the walk's end on Liberty Island, and the test of each bit
  costs more than it saves.
- **The grid's solid spans filled by one merge at the row's end**, the row's spans read before any
  is written: slower a call than the loop that fills a gap at a time, as a span's end written and
  the next span read from the same few bytes wait on the store.
- **The grid's rows fetched four ahead** in the boxes' and the polygons' row loops: the visibility
  pass takes the same.
- **The lights' pass fetching the actors ahead into the cache**, as the proxies' and the filing's
  do: within a run's noise.
- **The opaque surfaces' draw fetching into the cache ahead of each surface**, a stage at a time
  (its surface, its light map's index, texture, vertices and lights), with the light maps' lookup
  keeping the model's cache from one surface to the next: no faster.
- **The opaque surfaces' textures taken once for a run of one material**: the same picture, and no
  faster, Liberty Island 39.4 ms where 39.2, four runs each way.
- **The meshes' lights set up on the scene's workers**, each actor's from the frame's lights and the
  BSP read alone, its lists the worker's own: the same set-up as the frame's thread's, and no
  faster, the serial set-up's time taken back by the workers' longer mesh work. With each thread's
  lists `thread_local`, the title hangs in its workers' barrier.
- **The light maps' builds made on the scene's workers**, looked up ahead in the draws' order, each
  map into its own place: the page's bytes the same, and slower. Two or eight maps a frame split
  over workers on cores' second hardware threads take longer than the engine's thread building them
  alone, and the meshes' workers begin after them.
- **newlib's `floor`, `ceil`, `trunc` and `round` replaced** by ones that keep the value in the
  float registers, where newlib's move it through memory, some 490 calls in the engine: no change to
  the frame.
- **Link-time optimisation**: within a run's noise.
- **A console preset of less to draw**: detail textures, volumetric lighting, decals, coronas, the
  high-detail actors, moving lights and Medium texture detail, each off alone, move Liberty Island's
  frame by under a millisecond. The GPU's frame is not the limit.

### The start

The engine's start, from `Launching Deus Ex` to `Game: Deus Ex` in its log, against linux-x86_64's,
which takes under a second. It is `CommandConsole` on `DX.dx` beside `tools/netlog.py`, its file
calls timed by a hook:

| The start, at DXEngine `9273b8b0` | Seconds |
|---|---|
| In all | 12.6 |
| The package files' 2,444 reads | 9.3 |
| Of the reads: `DeusExUI.u` | 3.8 |
| Of the reads: `DeusExItems.u` | 1.2 |
| Of the reads: `DeusExSounds.u` | 1.1 |
| Of the reads: `DeusEx.u` | 1.0 |

Why the reads take so long:

- Each takes milliseconds whatever its size.
- Two thirds of them are the texture and sound packages' exports: the textures and sounds the
  classes' defaults name, their data read as each loads, as the original's client reads it.
- The original leaves that data to its first use only on a server, with `-lazy` or at 64 MB of
  memory or less
  ([launch-flow.md](https://github.com/JuggyMcNutty/dx-reverse-info/blob/main/launch-flow.md),
  `GLazyLoad`).

The rest of the start is the package manager's own work.

### Measuring

`scripts/dx.sh profile xbox360 [seconds] [label] [map]` plays the map, Liberty Island by default, as
DXLauncher plays the default profile: its inis and its engine folder, so its `Settings.json`, the
launcher's defaults' where it has none yet. The run:

1. has the player take no damage, so that a map's enemies leave it to be profiled;
2. turns the engine's `stat fps` on from 60 s in;
3. samples the engine's thread for `seconds` (30) from then;
4. takes the engine's shot after and ends the title;
5. brings the samples, their report and the shot to `build/xbox360/profile/<label>-*`.

The frame rate is the shot's foot, the `stat fps` line. The engine's own `DXEngine.args` is the
run's while it runs and put back after from the staged app, its timeline removed, however the
profile ends, a failure or an interrupt among them. The engine is launched once, as a scripted run's
is ([Gotchas](#gotchas)).

[`tools/xprof.py`](tools/xprof.py) is the sampler and its report (its header says how). Over xbdm,
it stops the title as a debugger breaks it, some 31 times a second, and reads the engine's thread's
registers and stack. Each sample's calls are taken by the PowerPC back chain and checked against the
build's ELF, `build/xbox360/engine/DXEngine`, which must be the build the console runs.

How to read its report:

- **The title runs slower while it is sampled.** The shot comes 5 s after, at its own rate again.
- **A share of the samples is not a share of the time.** Some work it stretches far more than the
  rest: the conversations' binding after a map's load some eightfold, libopenmpt's floating-point
  tables some sevenfold, a write to the disk of 0.4 s to 2.5 s. A phase's own time comes from a hook
  timing it.
- **Its 30 s take in the timeline's second `set`** too, the start of the level being some 20 s past
  the launch: 2.3 s of `Engine::ObjectExec` going through every object, `dynamic_cast` most of it. A
  report of the game leaves it out (`Timeline::Run`'s samples).
- **A leaf function that saves no return address shows as its caller.**
- **Each break stops every thread**, so a phase the engine's thread shares with the scene's workers
  waits at its barrier for all of them to go on again. The occlusion proxies' passes run on them,
  and 96% of the samples fall in `SoftwareWorkers::Run`.
  `PROFILE_ENV="DXE_SW_THREADS=1 DXE_DEVICE_THREAD=0"` gives the engine those words as `--env=`
  words, its work all on its own thread, as the sampler can read it.

## Gotchas

What bit on this console, and what to do about it.

- **DashLaunch's `sockpatch` on** where the stock dashboard is the console's own (its `launch.ini`'s
  `Default` unset): without it a title's sockets are refused there (10013), the engine's network log
  and the game's network with them.
- **The output must be progressive**, 720p or 1080p over HDMI or component: on a 480i or 1080i
  output, vulkan4xenon's swapchain fails.
- **FATX takes names of 42 characters at most.** `tools/xbdm.py sync` refuses a longer one, and a
  profile's id is held to them (`DXL_NAME_MAX`;
  [LPORT.27](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/bugs.md#lport-the-launchers-ports-win32-portmasters-package-android-the-xbox-360-the-sysroots),
  its run on the console due).
- **The console now and then freezes between titles**, until it is restarted by hand
  ([X.19](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/bugs.md#x-the-harness-the-scripts-and-ci)).
  Why is not known.
  - It freezes as its dashboard comes back after a title's clean end.
  - It freezes at a launch over xbdm made 20 to 30 s after one, which then starts no title (the
    console frozen or restarted, or the dashboard staying), none of the engine's code having run.
  - So `tools/consolecap.sh` launches once, after the dashboard has run 45 s, asks the console every
    5 s while its dashboard comes back, and stops where it does not answer.
- **A stack overflow hangs the console** until it is restarted. A title has no fault handler: a
  crash ends it within seconds, the dashboard back, its log stopped where it was.
- **A 64-bit store into the GPU's write-combined memory at an address not 8-byte aligned hangs the
  whole console**, xbdm and the network with it, the vulkan4xenon logo left on the TV. GCC makes
  such stores of two 32-bit ones wherever it knows a word's alignment alone, so the engine is built
  with `-mstrict-align` (DXEngine's `docs/ENGINE.md`), and the launcher too (`port.cmake`).
- **A rename through `game:` into another folder is refused** by the kernel (0xC0000022 for a file,
  0xC0000035 for a folder), and taken by the drive's device path. So `dxl_fs_replace` gives a target
  under `game:` by the device path of the running title's folder (`src/platform/xbox360/fs.c`).
- **A hang that takes the console leaves no log on its disk**: its file's last lines never reach it.
  - `net_log.txt` beside the title (`<PC address> 7371`) sends each line over UDP as it is written,
    to the PC by its address. A PC whose address its network changes gets nothing until the file
    names the new one.
  - The engine's lines are written there by a thread of their own, milliseconds after the engine
    logs them (DXEngine's `docs/ENGINE.md`, the Xbox 360), so a hang can keep its last few from
    both.
  - The engine's trace (a word `--env=DXE_VK_TRACE=1` or `2` in `DXEngine.args`) logs each step of
    the Vulkan device's frames, with a heartbeat on the next port. `tools/netlog.py` on the PC keeps
    both, timed, so the last steps before the console stopped, and whether it was the console or the
    engine that stopped, are there.
- **The title's log** is beside its `.xex`, named after it, and can be read while it runs.
- **xbdm's screenshot is the kernel's front buffer**
  ([xsdk#6](https://github.com/xenosworks/xsdk/issues/6)):
  - For a title started from the dashboard, DXLauncher's or the engine's, on either device, it is
    640x480, black or torn.
  - A title another title started -- the engine DXLauncher hands the game to, DXLauncher at the
    hand-back -- comes out whole at 1280x720 where vulkan4xenon's swapchain presents.
  - What xsdk's present shows reaches no xbdm screenshot.
  - The engine's own `shot` and a UI script's take the frame whatever started the title.
- **What SDL's software renderer draws is saved on request.** The port's SDL3 driver saves its
  window's framebuffer as `shot.bmp` beside the title when a file `shot.request` is put there
  (`tools/xbdm.py put`). That shows DXLauncher's pages where the CPU draws them
  (`RenderDriver=software`), which reach no xbdm screenshot. It is a development aid, kept in the
  released title by choice: it does nothing while no such file is there.
