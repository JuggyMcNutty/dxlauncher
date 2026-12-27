# Port: PortMaster

DXLauncher and DXEngine as one PortMaster package, `deusex`, for PortMaster's aarch64 handhelds.
It is cross-built from a PC and laid out as PortMaster's own packages are.

- The launcher is linux-aarch64's, tailored to a handheld: the big screen alone, driven by the
  pad ([what differs](#what-differs-from-linux-aarch64)).
- It takes its window and its pads from the firmware's own SDL2, as the engine does
  ([how](#the-window-and-the-pads)).
- The performance work is measured on the TrimUI Smart Pro, an Allwinner A133 handheld (4×
  Cortex-A53, PowerVR GE8300).

This doc is for whoever builds, tests or measures the port. A player's are the branch's
[README](../../README.md) and [the package's](package/README.md).

## Status

What plays, and where ([the devices](#the-devices) has each handheld's details):

- **The TrimUI Smart Pro**, under spruceOS's PortMaster, and **the R36H**, under dArkOS4Clone's,
  play the package.
- **The TrimUI Brick** starts and draws, every map at 30 frames a second or more
  ([every map](#every-map-on-the-brick)). It is not yet played there by hand.
- **A tester's RG40XX-H** under muOS plays the game, at 8 to 15 frames a second by the tester's
  eye ([muOS](#muos-on-an-h700)).
- **PortMaster's other firmwares** are not yet run. The launcher has a window wherever the
  firmware's SDL2 gives the engine one.
- **The renderers**: the game plays on Vulkan or OpenGL ES, the Graphics page's choice. Software
  draws it on the CPU, at half their frame rate or less. The Smart Pro draws at 853x480 by
  default. [Performance](#performance) has the numbers, and
  [where a frame goes](#where-a-frame-goes) the work left.
- **Known defects**: LPORT.36, LPORT.37, LPORT.38, LPORT.40, LPORT.41, LPORT.42, LUI.26 and
  LCORE.46 are the launcher's ([`docs/LAUNCHER.md`](../../docs/LAUNCHER.md#known-defects));
  WIN.65 is filed under the game's window, the engine's. Each is in Port Ex Machina's
  [`bugs.md`](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/bugs.md).

## Build and run

The workspace builds the launcher and the engine, lays the package out and sends it to a
handheld over SSH.

```sh
# from Port Ex Machina
scripts/dx.sh fetch                    # once: the engine, the launcher's branches, the RE
scripts/dx.sh deps   portmaster        # the toolchain and the sysroot
scripts/dx.sh deploy portmaster        # build, stage, send (--no-engine; --game)
scripts/ci.sh package portmaster       # DX-portmaster.zip, checked
```

`deploy`, step by step:

1. It builds (incrementally) and stages the current tree. An engine with uncommitted changes
   (the profiling hooks, say) goes with a warning.
2. It lays the package out ([the package](#the-package)).
3. It sends `deusex/` into the device's ports folder, `Deus Ex.sh` beside it: only the files
   whose checksum differs. The device's copies of those are kept in `deusex/.prev-<date-time>`
   (the device's clock).
4. It checksums every file on the device against the staged one.

What it leaves alone, and its options:

- Nothing is ever deleted on the device: copying a previous copy back is a rollback (newest
  last).
- The player's `conf` is never touched.
- `--no-engine` leaves the engine and its `DXEngine.pk3` out.
- `--game` sends the game's folders too, into `deusex/gamedata`: some 750 MB the first time. The
  IDA databases and logs kept beside the game in the workspace's `gamefiles` stay behind.
- The ports folder is the first the device has of `/mnt/SDCARD/Roms/PORTS` (spruceOS),
  `/roms/ports`, `/storage/roms/ports` and `/userdata/roms/ports`, or `DEVICE_PORTS`.

Start the game from the firmware's Ports list, refreshed first. On the device:

| Folder | What is in it |
|---|---|
| `deusex/gamedata` | the game (all 38 `.u` packages), which the first run finds there |
| `deusex/conf` | the launcher's own files: `launcher.ini`, the profiles, their saves, shots and logs (`DXL_HOME`, which `Deus Ex.sh` sets) |

**Access.** The device by default is `spruce@192.168.1.211`, password `happygaming`: spruceOS's
stock password, a default in `port.sh` on purpose; SSH is root. Override with `DEVICE`,
`DEVICE_USER`, `DEVICE_PASS`, `DEVICE_PORTS`. Asleep, a spruceOS handheld drops off the network
(no ping, SSH times out): ask its owner to wake it.

### Diagnosing

`dxl-cli` says what a start would do, with no window. Run it in the port's folder,
`ports/deusex`:

```sh
export DXL_HOME=$PWD/conf    # in the port's folder, as Deus Ex.sh names it
./dxl-cli --dry-run          # the files, profile, install, decision and command; writes nothing
./dxl-cli --probe            # the GPU alone, nothing else run: Vulkan device, OpenGL ES version
./dxl-cli --print-command    # the engine's command line for the profile in use
```

The logs, which the window's log page shows too:

| Log | Where | What it holds |
|---|---|---|
| `log.txt` | the port's folder | `Deus Ex.sh`'s own output |
| `launcher.log` | `$DXL_HOME/state/dxlauncher/launcher.log` | the launcher's log |
| `last-run.log` | the profile's ([where everything lives](../../docs/LAUNCHER.md#where-everything-lives)) | a game's output |

For a game that is slow, the logs name what drew it and at what clocks:

- `launcher.log`'s `renderer:` says when a profile began on another renderer than the package's
  Vulkan, and why; and, after a game whose renderer did not start, that the software device drew
  in its place.
- `launcher.log`'s `governors:` has the governors and clocks the firmware held the CPU, the GPU
  and the memory to as the game started
  ([the game and the launcher](../../docs/LAUNCHER.md#the-game-and-the-launcher)).
- `last-run.log` names the device that drew (`Vulkan device:`, `GLDrv:`, `Software device:`),
  and where Vulkan did not start, that the OpenGL ES one drew in its place.

### Tests

`scripts/dx.sh test portmaster` builds the branch for the PC (`ports/linux-x86_64`) and runs its
tests ([`docs/LAUNCHER.md`](../../docs/LAUNCHER.md#how-it-is-tested)). The port's own:

- `test_pmscript` runs `Deus Ex.sh` with bash as PortMaster runs it, against a stand-in
  PortMaster folder (`control.txt`'s helpers, gptokeyb2) and launcher: the game missing, found,
  and found in lower case, and the file's own rules.
- The UI's tests draw by the PC's SDL3. [`tools/driver-test.sh`](tools/driver-test.sh) runs them
  by this port's own drivers ([the window and the pads](#the-window-and-the-pads)), with the
  PC's SDL2 or another release's, on a display of its own at the size it is given: what a
  firmware not here can be tried with.

## The package

`DX-portmaster.zip` holds PortMaster's entry and one folder:

```
DX-portmaster.zip
├── Deus Ex.sh                  PortMaster's entry (package/Deus Ex.sh)
└── deusex/
    ├── deusex.aarch64          DXLauncher (deusex-launcher, renamed)
    ├── dxl-cli                 its helper (the GPU probe), started by name
    ├── DXEngine, DXEngine.pk3  the engine, which gptokeyb2 watches by that name
    ├── data/                   fonts, renderers.ini, engine-settings.json.default, dxcontroller/
    ├── gamedata/               where the player copies the game: PUT_GAME_FILES_HERE.txt alone
    ├── licenses/               LICENSE.<part>.txt, each from its part's source (DXEngine's
    │                           LICENSE.md split by part, the fonts' among them), and
    │                           THIRD-PARTY.DXLauncher.md, what the launcher builds in
    ├── port.json, gameinfo.xml, screenshot.jpg, cover.jpg
    └── README.md               the players' README (package/README.md)
```

The player copies the game into `deusex/gamedata`; the first start makes `deusex/conf`.

**How it is made.** `pm_tree` (`port.sh`) lays the package out from the staged app.
`scripts/ci.sh package portmaster` lays the staged build out so, runs our check and zips the
tree as `build/portmaster/DX-portmaster.zip`.

- `gamedata` is there with a note of what goes in it, which `pm_tree` writes from `port.json`'s
  `inst`. PortMaster-New's repository, git's, keeps no empty folder, and pmcheck's
  `files.data-folder` names the note so.
- The players' README has its sources' commits filled in: `pm_tree` writes them for its
  `{{LAUNCHER}}`, `{{ENGINE}}` and `{{DXCONTROLLER}}`. It has the name a testing zip has it by;
  PortMaster-New's own build renames it `deusex.md`.
- The screenshot is the Brick's screen at Liberty Island's dock, its 1024x768 (4:3, as 640x480
  is) scaled down.
- The cover, which the firmware's game list shows, is Port Ex Machina's own cover (its
  docs/quiver) over that screenshot.

**How it is checked.** [`tools/pm-check.sh`](tools/pm-check.sh) `<tree>` checks the tree against
PortMaster-New's list:

- the three programs;
- `shellcheck -S error` and LF endings on the script;
- real files only, none over 90 MB, no nested `deusex/deusex` and no `.gitkeep`;
- `gamedata` holding its note alone, none of the game's files;
- a licence for each part, none empty;
- the players' README, under the name a testing zip has it by, its sources' commits filled in;
- `gameinfo.xml`'s paths;
- the screenshot and the cover at 640x480 under 100 KB;
- `port.json` as PortMaster's JSON generator writes it, its `min_glibc` the highest `GLIBC_2.x`
  the programs need.

PortMaster checks a testing zip with its own [pmcheck](https://github.com/PortsMaster/pmcheck),
which finds no error in it.

On a device, [`tools/device-sh.sh`](tools/device-sh.sh) runs
[`tools/zip-check.sh`](tools/zip-check.sh) with a built zip, beside the port installed there and
touching none of it: it lists the libraries the zip's programs do not find, prints
`DXEngine --version` and `dxl-cli --probe`, and removes what it unpacked and the zip.

**The script.** `Deus Ex.sh` keeps the shape of PortMaster-New's ports:

1. the control folder, `control.txt`, the firmware's `mod_` file and `get_controls`;
2. its log, `log.txt`;
3. the game, or GOG's installer of it, looked for case-blind (`find -ipath`, with none of GNU
   find's own options: spruceOS's `find` is busybox 1.27.2's), else `pm_message` and an exit;
4. `DXL_HOME`, the device's sticks (`DXL_PAD_STICKS`, from PortMaster's `ANALOG_STICKS`), the
   libraries' path and the pad's mapping;
5. gptokeyb2 watching `DXEngine` for the exit combo, Select+Start, which kills it (LPORT.36);
6. the launcher, given the game's folder.

It sets no CPU mode, no SDL driver and no `LD_PRELOAD`, as PortMaster-New asks: the firmware
owns the CPU.

**Installing it on spruceOS.** The zip is unzipped into `Roms/PORTS`: spruceOS's PortMaster
takes nothing from an `autoinstall` folder, its own or `Roms/PORTS`'s.

## What differs from linux-aarch64

The branch is linux-aarch64's launcher, with this port in place of linux-aarch64's and the
handhelds' tailoring, each edit a commit of its own. Each commit's own paragraphs of
[`docs/LAUNCHER.md`](../../docs/LAUNCHER.md) come with it.

The Smart Pro's spruceOS app, `trimui-smartpro`, which the branch grew from, is retired: its
release tags keep its commits (`trimui-smartpro-2026.12.20-047fb463` the last;
`trimui-smartpro-tabbed` the device's tabbed launcher). What served that app alone is left out
on purpose:

- its CPU modes and their game hook: PortMaster's ports leave the CPU to the firmware;
- its `launch.sh` with its watch for [spruceOS's shutdown](#spruceoss-interruptions):
  PortMaster-New's scripts hold no `trap` and no firmware's paths;
- its home in the card's `Saves`: a port keeps its own, `conf`.

The edits follow, by what they are for. Under each: **Own**, the files that are the edit's
alone; **Shared**, the files linux-aarch64 has too, where a cherry-pick from it may meet the
edit; **Gone**, what the edit took out.

**The port and its package**

- **The port**: the SDK's toolchain for both, SDL3 without what the devices cannot use.
  - Own: `ports/portmaster/*`.
  - Shared: `CMakePresets.json` (the preset swapped); `ports/linux-aarch64/` removed (the host
    build's `ports/linux-x86_64` kept); `cmake/deps.cmake` (`DXL_PORT_SDL3_ARGS`);
    `cmake/deps.lock` (no SDL2: the engine's is the firmware's own).
- **[The window and the pads](#the-window-and-the-pads)**, the firmware's SDL2's.
  - Own: `ports/portmaster/sdl3/`.
  - Shared: `cmake/deps.cmake` (`DXL_PORT_SDL3_DRIVER`); `src/screens/window.c` (the firmware's
    `SDL_VIDEODRIVER` and `SDL_AUDIODRIVER` kept from SDL3); `THIRD-PARTY.md`.
- **[PortMaster's package](#the-package)**: its entry, `port.json`, `gameinfo.xml`, the players'
  README, the screenshot.
  - Own: `ports/portmaster/package/`, `tests/test_pmscript.c`.
  - Shared: `tests/CMakeLists.txt`.
- **Deploy, package and profile.**
  - Own: `port.sh`, `tools/pm-check.sh`, `tools/profile-map.sh`.

**A new profile and a game's start**

- **A new profile on OpenGL ES where Vulkan would not do**: none found, or a display drawn by
  KMSDRM.
  - Shared: `src/core/renderers.{c,h}` (`dxl_renderer_for_display`),
    `src/screens/{firstrun,settings}.c`; `tests/test_renderers.c`.
- **A new profile's right stick at half DXController's own speed**
  ([DXController](../../docs/LAUNCHER.md#dxcontroller)).
  - Shared: `src/core/dxcontroller.{c,h}` (`dxl_dxc_begin_stick`), `src/app/session.{c,h}`,
    `src/app/run.c` (the first run with no window); `tests/test_dxcontroller.c`,
    `tests/test_shell_make.c`, `tests/test_cli.c`, `tests/test_gamefiles.c`,
    `tests/test_ui_scripts.c`.
- **The CPU's, the GPU's and the memory's governors and clocks in `launcher.log` at a game's
  start** ([the game and the launcher](../../docs/LAUNCHER.md#the-game-and-the-launcher)).
  - Own: `src/platform/governors.h`, `src/platform/posix/governors.c`, `tests/test_governors.c`.
  - Shared: `src/app/run.c`; `CMakeLists.txt`, `tests/CMakeLists.txt`,
    `tests/test_ui_scripts.c`.
- **Full screen's size as imported**: linux-aarch64's, the desktop's (`FullscreenViewportX` and
  `Y` 0), not taken, as the engine draws borderless over the whole framebuffer whatever size the
  ini names, there being no desktop mode to switch from.
  - Shared: `src/core/profile.c`, `tests/test_profile.c`.

**The handheld's screen and pad**

- **The big screen alone**, the pad's hints from the first frame.
  - Shared: `src/screens/window.c` (no launcher size, no window size kept, no switch),
    `src/app/session.h` (no `[Window]`), `src/ui/kit.{c,h}` (no F11),
    `src/screens/{shell,settings}.c` and `shell.h` (no offer of it, no `dxl_shell_big`),
    `src/core/settings_table.c` (Big screen and the launcher's size gone), `tools/shots.c` (no
    offer's scene).
  - Gone: `src/core/bigscreen.{c,h}` and `test_bigscreen`, with `--big-screen` (`src/main.c`,
    `src/app/run.{c,h}`, `tests/test_play.c`), the UI scripts' `big`
    (`src/screens/uiscript.{c,h}`), `CMakeLists.txt`, `tests/CMakeLists.txt`; the `big_screen*`
    UI scripts, with their checks and the environment they cleared in `tests/test_ui_scripts.c`.
- **The game full screen alone**, the device showing a window only in its corner: no Full
  screen, Full screen size, window size or `-defaultres` row, every run full screen whatever the
  profile's ini says, the next run on the software renderer with `-nohard` alone.
  - Shared: `src/core/settings_table.c`, `src/core/settings.h` (an id's example),
    `src/screens/recovery.c`, `src/app/run.c` (`commit`), `docs/LAUNCHER.md`;
    `tests/test_settings.c`, `tests/test_ui_scripts.c`, the `recovery` and `settings_roundtrip`
    UI scripts.
- **`dxl-shots` on the big screen** at 1280x720, 1024x768 and 640x480.
  - Shared: `tools/shots.c`, `tests/CMakeLists.txt`.
- **A pad without stick clicks.**
  - Shared: `src/core/bindings.{c,h}` (Modern and its swap leave `Joy9`/`Joy10` unbound, the
    laser sight on `Joy7`; fourteen rows), `src/screens/controller.c` (DXController's crouch and
    its drop in the inventory named as having no button); `tests/test_bindings.c`.

**No desktop**

- **No desktop**: no app menu, `xdg-open` or folder dialog.
  - Gone: `src/platform/desktop.h`, `src/platform/posix/desktop.c`, `test_desktop` and the
    `.desktop.in`.
  - Shared: `src/main.c`, `src/screens/{window,about,log,shots,mods,firstrun,shell}.c`,
    `shell.h`, `window.h`, `src/platform/process.h`, `src/platform/posix/process.c`,
    `src/ui/icon.{c,h}` (no `dxl_icon_save`), `CMakeLists.txt`.
- **Deleting for good**, after the page's confirm: no trash to put back from.
  - Own: `src/platform/delete.h`, `src/platform/posix/delete.c`, `tests/test_delete.c`.
  - Gone: `src/platform/trash.h`, `src/platform/posix/trash.c` and `test_trash`.
  - Shared: `src/app/session.{c,h}`, `src/screens/{shots,saves,profiles}.c`, `shell.h`; the
    `profiles`, `saves_delete` and `shots` UI scripts and their checks in
    `tests/test_ui_scripts.c`.
- **The port's `gamedata` in the first run's words**, spruceOS's Ports folder among a drive's
  folders.
  - Shared: `src/core/finder.{c,h}` (`Roms/PORTS` among a drive's folders),
    `src/screens/firstrun.c` (the first run names `ports/deusex/gamedata`);
    `tests/test_finder.c`.

**The devices' data and renderers**

- **The devices' data.**
  - Shared: `data/renderers.ini` (Vulkan, OpenGL ES, Software),
    `data/engine-settings.json.default` (Off, VSync off, RenderScale 0.6666667);
    `tests/test_settings.c`, the `settings_roundtrip` UI script.
- **The launcher's renderer row**: OpenGL ES or Software, this SDL3 having no OpenGL or Vulkan
  (`port.cmake`).
  - Shared: `src/core/settings_table.c` (the `render_drivers` choices).
- **Mesa's CPU drivers left out**, there being no Mesa on the TrimUI handhelds: linux-aarch64's
  Vulkan (lavapipe) and OpenGL (llvmpipe) renderers, the probe's CPU drivers and `CPUDriver` not
  taken.
  - Shared: `data/renderers.ini`, `data/engine-settings.json.default`,
    `src/core/{renderers,engine_settings}.{c,h}`, `src/core/{settings,settings_table}.c`,
    `src/platform/posix/gpu_probe.c`, `src/screens/{settings,recovery,firstrun,shell}.c`,
    `src/cli_main.c`, `docs/LAUNCHER.md`; `tests/test_{renderers,engine_settings,settings}.c`.

### The toolchains

One toolchain builds the launcher and the engine, at glibc 2.28, as every Linux build is
([the glibc ceiling](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/DEVELOPMENT.md#gotchas-that-cost-time)).
It is linux-aarch64's: Godot's Buildroot SDK
`aarch64-godot-linux-gnu_sdk-buildroot-2023.08.x-4`, GCC 13.2 on glibc 2.28, kernel headers
5.15. So the package's `min_glibc` is 2.28 ([the glibc ABI](#verified)).

What each program links:

- **The launcher** links none of the firmware's libraries. SDL3, FreeType, SDL3_ttf and
  libxmp-lite are built into it from `cmake/deps.lock`'s sources. Its SDL3 opens at run time the
  firmware's SDL2 ([the window and the pads](#the-window-and-the-pads)), and ALSA and PipeWire
  for its sound. It needs only libc, libm, libdl, libpthread and librt.
- **The engine** links the firmware's SDL2 and OpenAL by their sonames, and opens EGL, GLESv2
  and the Vulkan loader at run time (through SDL2 and volk).
- **The engine's `libstdc++` and `libgcc`** are linked statically (~1 MB): the SDK's `libstdc++`
  is 6.0.32 (`GLIBCXX_3.4.32`), newer than some firmwares' (the Smart Pro's 6.0.28).

`scripts/check-abi.sh --max 2.28` checks them, on every build of both:

- It fails on any reference above 2.28. The launcher's build runs it because `port.cmake` sets
  `DXL_PORT_GLIBC_MAX`, and `scripts/engine.sh build` runs it on the engine.
- It fails a load segment aligned under 64 KiB too: every program is linked for pages of that
  size (`port.cmake`, `toolchain-cxx.cmake`), as linux-aarch64's are, harmless at 4 KiB.

The sysroot: [`fetch-sysroot.sh`](fetch-sysroot.sh) (run by `deps`) makes
`deps/sysroots/portmaster`, what the programs are linked and built against, never what they run
with. No device is needed to build.

- **Its libraries** are from TrimUI's SDK for the Smart Pro (TG5040), pinned by its SHA256: SDL2
  2.26.1 -- the oldest SDL2 a firmware's may be, the engine calling nothing it lacks -- EGL,
  GLESv2 and ALSA under their sonames; and OpenAL Soft, which the SDK lacks, Debian buster's.
- **Its headers** are pinned: SDL2 from its 2.30.8 release; Vulkan, EGL/GLES/KHR and OpenAL from
  exact Arch Linux packages; Mesa's two EGL extension headers; and Debian bookworm's packages,
  in the sysroot's usr folder, the headers SDL3's ALSA and PipeWire sound is built against and
  the sonames it opens.
- **pkg-config** is kept on that sysroot alone by `toolchain-cxx.cmake`, never the host's or the
  toolchain's own.

### The window and the pads

The launcher's SDL3 has no display of its own: it takes the window, its OpenGL ES and the pads
from the firmware's SDL2. Where the game has a window, the launcher has one.

- **Why.** PortMaster's firmwares each put a picture on the panel in their own way -- KMSDRM, a
  Wayland compositor, `/dev/fb0` under a Mali's or a PowerVR's EGL, a panel lying on its side --
  and each patches its SDL2 for it: the library PortMaster has every port use, and the one the
  engine links. SDL3, which no firmware has, draws by the first two alone.
- **How.** [`sdl3/SDL_sdl2.c`](sdl3/SDL_sdl2.c), SDL3's private video and joystick drivers,
  opens the firmware's `libSDL2-2.0.so.0` as the window opens. `SDL_VIDEO_DRIVER_PRIVATE` and
  `SDL_JOYSTICK_PRIVATE` put them in SDL3's lists, alone there, and
  [`sdl3/sdl3.cmake`](sdl3/sdl3.cmake), SDL3's project include, adds them to the library, with
  no patch to SDL's sources.

What each part does:

- **The window** is the display's size from the first and borderless, not switched to full
  screen, which the TrimUI handhelds' SDL2 deadlocks doing (the engine's
  `DXE_SDL2_BORDERLESS_FULLSCREEN`); a Wayland compositor is asked for full screen. It is drawn
  with SDL3's `opengles2` renderer, VSync on.
- **SDL2's video is up only while the window is**: it goes with the window before the game
  starts, whose own opens the display, and comes back for a screen after the game.
- **The pads** are SDL2's: its GUIDs, its numbers, read as its state. A firmware's SDL2 may
  number a pad's buttons its own way ([muOS's](#muos-on-an-h700)), and PortMaster's mapping,
  `SDL_GAMECONTROLLERCONFIG`, is by those numbers, as is one the launcher makes for the engine.
  A pad SDL3 knows no mapping of has SDL2's own. SDL3's joystick driver is left out
  (`HAVE_LINUX_INPUT_H` off): it would find each pad a second time.
- **The keys** are a keyboard's; the volume and power keys a handheld has as one are not taken.
- **`SDL_VIDEODRIVER` and `SDL_AUDIODRIVER`**, which a firmware may set (ROCKNIX: `wayland`,
  `pulseaudio`), are for its SDL2, the launcher's and the engine's: kept from SDL3, which would
  look for drivers of those names among its own (`src/screens/window.c`).

The driver itself:

- SDL2's types and values are written out in it, SDL2's ABI being fixed. It asks for 37
  functions, each in SDL2 2.0.9 and since.
- sdl2-compat, SDL2's names on an SDL3 of its own, serves as SDL2 does: the launcher exports
  none of its SDL3's names.
- The log's `window:` line names the SDL2 driver the window is on (`mali`, `KMSDRM`, `wayland`),
  and one that cannot open says why, in SDL2's words.
- An SDL2 that finds no display and takes its `offscreen` driver opens none.

### Engine settings

The profile's engine folder has the engine's `Settings.json`. Its defaults file,
`data/engine-settings.json.default`, is the handhelds':

- **`Antialias: Off`**: the GE8300's resolve turns partially covered pixels into speckle. The
  launcher holds it off on any PowerVR, and writes Off before a game that would multisample, a
  first run's "the engine's defaults" too.
- **VSync off**: below the panel's 60 Hz, vsync would hold the game to 30 or 20.
- **`Performance.RenderScale` 0.6666667**: 853x480 on the Smart Pro. A profile the first run's
  pages make with the engine's defaults takes 480 lines of its panel's instead, the panel's own
  on one of 480 lines or fewer (`dxl_es_default_render_scale`). The Display page's render scale
  changes it.

## The devices

The handhelds the package is run on, each with how its firmware's SDL2 draws and what the engine
draws on there.

| Device | Firmware | SoC, GPU | Panel | Its SDL2 draws by | The engine | Result |
|---|---|---|---|---|---|---|
| TrimUI Smart Pro | spruceOS 4.4.2, its PortMaster | Allwinner A133, PowerVR GE8300 | 1280x720 | fb0, by its `mali` driver | Vulkan, full screen, 853x480 scaled up | plays ([verified](#verified)) |
| TrimUI Brick | spruceOS 4.2.0 | Allwinner A133, PowerVR GE8300 | 1024x768 | fb0 | Vulkan, full screen | starts and draws, with sound; not yet played by hand |
| R36H (an R36S-class handheld) | dArkOS4Clone 20261126 (Debian 13), its PortMaster 2026.09.13 | Rockchip RK3326, Mali-G31 | 640x480 | KMSDRM | OpenGL ES 3.2, full screen, 640x480 | plays; save and load not run |
| Anbernic RG40XX-H, a tester's | muOS 2601.1, its PortMaster | Allwinner H700, Mali-G31 | 640x480 | fb0, by its `mali` driver ([read](#muos-on-an-h700)) | not known | plays, by the tester's run ([muOS](#muos-on-an-h700)) |

More of each:

- **The Brick**: the launcher is whole on the panel. Every map is drawn under each of Graphics'
  presets, each at 30 frames a second or more with the defaults
  ([every map](#every-map-on-the-brick)). Its controls are the layout for no sticks.
- **The R36H**: its Vulkan makes no surface there, so a new profile begins on OpenGL ES under
  KMSDRM, and the engine draws one on Vulkan by OpenGL ES ([verified](#verified)). What plays:
  the first run and Home with the pad, a new game drawn with sound, the pad moving and looking,
  its quit back to Home. Liberty Island's start is [measured](#the-r36h-on-opengl-es). The
  game's UI runs past the screen's edges (WIN.65), and the launcher's text is small (LUI.26).

### The Smart Pro, as measured

Probed over SSH, not assumed. Port Ex Machina's
[device probes](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/PORTING.md#device-probes)
and `dxl-cli --probe` reproduce it.

**The system**

| Fact | As measured |
|---|---|
| Device | TrimUI Smart Pro (`hwserial TG5040`), spruceOS `PLATFORM=SmartPro` |
| SoC | Allwinner A133 `sun50iw10p1`, 4× Cortex-A53; 3 GB RAM (`free`) |
| OS | TinaLinux "Neptune", kernel 4.9.191, **glibc 2.33**; spruceOS's busybox 1.36.1, and `/usr/bin/find` busybox 1.27.2's, which has no `-quit` |
| The CPU in spruceOS's menu | **power-save, cores 0 and 3 only, `conservative`, 408 MHz–1.49 GHz** |
| The CPU for a game from the Ports list | the Ports' CPU mode, spruceOS's setting: Performance by default, all four cores, `performance`, 1.8 GHz (read throughout the package's engine's run); Overclock 2.0 GHz (`spruce/scripts/platform/SmartPro.cfg`) |
| PortMaster | spruceOS 4.4.2's, in `/mnt/SDCARD/Persistent/portmaster/PortMaster` (2026.12.16 after its own update); its ports in `/mnt/SDCARD/Roms/PORTS` |
| What PortMaster installs | nothing from an `autoinstall` folder. Installing a port, it writes `status` and `files` into the port's `port.json`; `deploy` sends ours over it |
| Storage | SD is **exFAT**: case-insensitive, no links, no meaningful permission bits. The spruceOS app's game folder, `Roms/PORTS/DeusEx`, is the port's `deusex` (LPORT.38) |
| Profiling | no `perf` (`CONFIG_PERF_EVENTS` off); CPU-time timers fire only on the scheduler tick, every 4 ms |

**The display**

| Fact | As measured |
|---|---|
| Framebuffer | `/dev/fb0` alone (`/sys/class/graphics`); 1280x720, 32 bpp, BGRA in memory (red at bit 16), `line_length` 5120, 64 MB |
| Its pages | found at a virtual 1280x13107; takes a 2x and 3x `yres_virtual`, pans to any page; `FBIO_WAITFORVSYNC` returns at once |
| A copy into it | 1280x720 in ~3.5 ms at power-save (`probe-fbdev-egl.c`) |
| DRM | `/dev/dri`'s `card0` and `renderD128`, the GPU's (`pvrsrvkm`): no display |
| Consoles | `/dev/tty0`, `/dev/tty1` in text mode; no fbcon cursor control in sysfs |
| EGL | 1.4, Imagination's `1.19@6345021`, OpenGL ES alone; `libEGL.so.1`, `libEGL.so`, `libGLESv2.so.2` and `libGLESv2.so` all load |
| EGL's window surfaces | a NULL native window only (`{ushort w,h}` and `{int w,h}` refused, `EGL_BAD_NATIVE_WINDOW`); the surface's height not given by `eglQuerySurface` |
| EGL's swaps | flip fb0 between pages 0 and 1, 16.6 ms apart at interval 0 and 1 |
| EGL started again and again | five create-draw-terminate cycles in one process draw, ~170 ms each; `dxl-cli --probe` beside a live surface works; a process killed mid-draw leaves the next drawing; the vendor SDL2 draws after all of it |
| SDL2 (the engine's, and the launcher's window and pads) | vendor 2.30.8 in `/usr/trimui/lib`; video driver **`mali`**; 1280x720 @60Hz, `opengles2` |
| A window not full screen | drawn at its size in the screen's bottom left corner, the rest black (the engine at 640x480 with `-nohard -noddraw`, read from the framebuffer) |

**The GPU**

| Fact | As measured |
|---|---|
| GPU APIs | Vulkan **1.3.225** on the PowerVR Rogue GE8300; **OpenGL ES 3.2** (`build 1.19@6345021`) through EGL; no desktop OpenGL. Detection takes ~0.5 s |
| Vulkan | no `VK_EXT_descriptor_indexing`; BC1–5, RGB8 and RGBA32F not sampled or filtered as the engine needs (`probe-vulkan-caps.c`, `probe-texture-formats.c`) |
| OpenGL ES | no S3TC, float-linear filtering or anisotropy; `GL_EXT_buffer_storage`, its persistent coherent mapping working, which the engine does not use; `GL_MIRROR_CLAMP_TO_EDGE` rejected (`probe-gles-sampler.c`) |
| OpenGL ES, drawing a scene | no `EXT_clip_cull_distance`; RGB10_A2 drawn, resolved, sampled and read with its ten bits, multisampled up to 4x (`probe-gles-scene.c`) |
| Pipelines | the engine's 37 Vulkan scene pipelines, at `b26be5f`: ~2.8 s to build, at start and on each change of resolution or anti-aliasing (a desktop's Radeon: under 2 ms) |

**The pad**

| Fact | As measured |
|---|---|
| Input | one pad, `event3` `"TRIMUI Player1"`, USB ids `045e:028e` (an Xbox 360 pad's), 11 keys, both sticks ±32767, triggers 0–255, a hat; besides it the power key, the audio jack and two keys (`sunxi-keyboard`). `libudev.so.1` loads |
| Pad | to SDL `"Xbox 360 Controller"`, GUID `0300a3845e0400008e02000014010000`, with SDL's built-in mapping |
| Pad controls | A B X Y, L1 R1, SELECT START MENU (MENU is spruceOS's), d-pad (a hat), two sticks |
| Triggers | **L2/R2 are digital**, though mapped to axes `a2`/`a5` |
| Stick clicks | **No L3/R3**: the sticks do not click, though the device reports `BTN_THUMBL` and the mapping lists `leftstick:b9`/`rightstick:b10` |

### spruceOS's interruptions

What spruceOS does to a running port, and what becomes of the game. spruceOS starts a port from
its Ports list as it starts any game (`principal.sh` runs `/tmp/cmd_to_run.sh`, which runs
`Deus Ex.sh` through its `run_port`, its menu closed), and interrupts it as it would any.

The table is read in spruceOS's scripts, and measured on the Smart Pro where a row says so, with
the Smart Pro's spruceOS app: the same launcher and engine.

| Interruption | What spruceOS does | The game |
|---|---|---|
| A low battery, below `Battery Settings` › `lowPowerWarningPercent` (`low_power_warning.sh`, every 30 s) | in a game, SOS buzzed twice and blinked by the LED, its message waiting for the menu, which shows it on the way back (`low_battery_check`); in the menu, a popup (`display_text.elf`) until a button | plays on, its CPU time steady throughout (measured). A popup up in the menu as the game starts lives on in it, idle, drawn over by the game, and goes at a face button the game takes too |
| 1% (`hard_shutdown`), the power key held 2 s, a restart, sleep's timer (`save_poweroff.sh`) | its lock, `/tmp/save_poweroff.lock` with its pid in it; some 1.4 s later `kill -9` to the last process down the line from the game's command, or to every process at the first level with more than one; at least 1.7 s after that, `kill -9` to whatever holds the card | ends with `kill -9`, `Deus Ex.sh` shielding nothing: the settings changed in that run are lost and Recovery opens at the next start; the game's saves are kept (LPORT.37; read, not yet run) |
| The power key tapped (`sleep_helper.sh`) | the Wi-Fi taken down, a wake alarm set at `shutdownFromSleep`, the system suspended (`echo mem > /sys/power/state`) | frozen with the rest, no signal sent; woken, it plays on, its picture, sound and pad as before (the owner's run) |
| MENU tapped (`homebutton_watchdog.sh`, `tapHomeAction` `Emulator menu`) | RetroArch's menu, for RetroArch alone | nothing: the engine takes the guide button as no key (measured) |
| MENU held a second (`holdHomeAction` `Game Switcher`) | passes the game over, `Not in game`, then forgets it: `/tmp/cmd_to_run.sh` and its `lastgame.lock` removed | plays on (measured) |

### muOS on an H700

A tester's RG40XX-H under muOS 2601.1, "Funky Jacaranda", plays the package:

- the launcher's pages and the game, its window and pads the firmware's SDL2's, the buttons
  found easy to use;
- the game at 8 to 15 frames a second by the tester's eye; the renderer that drew and the CPU's
  and GPU's clocks are not known (LPORT.41; the same GPU on the R36H,
  [measured](#the-r36h-on-opengl-es));
- the right stick too quick for the tester, the game's Mouse Sensitivity changing nothing
  (LPORT.42).

What follows is read in muOS's image for that handheld, none of it measured there:

| Fact | As read |
|---|---|
| SoC | Allwinner H616 (`sun50iw9`), Mali-G31; kernel 4.9.170, glibc 2.38 |
| Display | `/dev/fb0`, 640x480 (1280x720 over HDMI), by libmali's EGL |
| Its SDL2 | 2.28.5, with the driver, `mali`, as the Smart Pro's is named, which gives any window the whole panel (`SDL_BLITTER_DISABLED=1`, set by muOS) |
| GPU APIs | OpenGL ES; no Vulkan loader |
| A profile's renderer | a new profile begins on OpenGL ES where the launcher's probe finds it, and the engine draws one on Vulkan by its OpenGL ES device; which renderer drew the tester's run is not known |
| Pad | `Deeplay-keys`, GUID `19000000010000000100000000010000`, two sticks that click, a hat; PortMaster gives its mapping |
| Its buttons' numbers | its SDL2 counts the key codes upwards, the volume keys first (`b1`, `b2`): code 304 is `b3`, where SDL's own order has it `b0` |
| Libraries | every library and symbol the launcher, `dxl-cli` and the engine ask for is in the image, SDL2's 37 for the launcher's driver among them; no SDL3 |

### What is not available

The original x86 Windows `Core.dll`/`Engine.dll`/`DeusEx.dll` cannot run here: the device has no
box64, box86, wine or qemu, and box64's own notes record Deus Ex under Wine crashing before the
menu on far stronger hardware.

### Probes

Small programs that ask a device a question: Port Ex Machina's
[device probes](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/PORTING.md#device-probes).

- Each is built with this port's toolchain against its sysroot, checked by
  `scripts/check-abi.sh --max 2.28` and run over SSH.
- One that links a library the sysroot lacks (the Vulkan loader, libstdc++) links a copy of the
  device's own, and runs with `LD_LIBRARY_PATH=/usr/trimui/lib:/usr/lib:/lib`.
- Pause the spruceOS menu before one that draws, or `probe-sdl.c --pad` ([gotchas](#gotchas)).
- `dxl-shots` from the host build renders every launcher screen on the big screen at the Smart
  Pro's 1280x720, the Brick's 1024x768 and 640x480.

## Verified

What is run on the handhelds, and what it showed.

**The package on the Smart Pro**: deployed by `scripts/dx.sh deploy` and started from spruceOS's
Ports list; then installed again from `DX-portmaster.zip` as a player installs it, unzipped into
`Roms/PORTS`, and played again.

| Check | Result |
|---|---|
| glibc ABI | the launcher references `GLIBC_2.17`, `2.27` and `2.28`, `dxl-cli` `2.17` and `2.28`, the engine at most `2.27` (built at 2.28): `port.json`'s `min_glibc`, 2.28 |
| `pm-check.sh` | passes the package |
| The first run | finds the game in `ports/deusex/gamedata`; makes the profile in `conf` on the exFAT card, which an install over it keeps |
| Playing | Liberty Island with the pad's Modern layout: moving, looking, firing, the menus, DXController's among them; music and effects (the owner's run) |
| Saves | a save made, the game quit from its menu back to Home and on to the Ports list, the save loaded at the next start |
| Select+Start | PortMaster's exit combo: the engine ended at once, Recovery saying how (LPORT.36) |
| The CPU | spruceOS's Ports mode, Performance: cores 0–3, `performance`, 1.8 GHz throughout the engine's run |
| The engine | Vulkan on the GE8300, full screen at 1280x720; `Settings.json` with Antialias Off, RenderScale 0.6666667 |
| `scripts/dx.sh deploy` | sends only the changed files, keeps the previous copies; every file's checksum matches |

**The launcher's window and pad by the firmware's SDL2**, on the Smart Pro (`mali` on fb0 at
1280x720) and the R36H (KMSDRM at 640x480):

| Check | Result |
|---|---|
| The pages | the first run's pages, Home, Saves and Recovery whole on the display, by the handheld's own pad's A, B, d-pad and left stick |
| Around a game | the display and the pad let go for the game and taken back for Recovery after Select+Start; the game's own end and Quit both back to the firmware's menu |
| Idle on Home | 19% of a core at 2.0 GHz on the Smart Pro and 15% at 0.6 GHz on the R36H, 8% of a core of each the music's |
| A profile an earlier package made, on the Smart Pro | a copy of it: Home at once, Continue loading its latest save at Liberty Island on Vulkan, the game's end clean; while it runs the launcher takes no CPU and 18 MB |

**The R36H**:

| Check | Result |
|---|---|
| A profile on Vulkan, where the engine's Vulkan makes no surface | the engine's OpenGL ES device draws it: `The Vulkan device did not start (Could not create vulkan renderer: Could not create vulkan surface): the GL ES device is tried in its place`, `GLDrv: Mali-G31`, `The GL ES device draws in the Vulkan device's place` |
| That run beside an OpenGL ES profile's | its frame at 30 s 0.4 % from that profile's (RMSE); 39 s of the CPU in the run's first 30, as that profile's; its window 0.07 s later (4.51 s into the start where 4.44); 19.6 frames a second, as that profile's ([measured](#the-r36h-on-opengl-es)) |
| How that run was made | DXEngine `b0943054` with the render devices' chain, started as the launcher starts it, on a scratch copy of the profile set to Vulkan, the pad not read. Not yet through the launcher there, nor on a firmware with no Vulkan loader |
| `launcher.log`'s governors | the line's function alone, built for the handheld and run on its sysfs: `cores 0-3; cpu0 performance 816 MHz, 408-816 of 1296; ff400000.gpu performance 520 MHz, 200-520 of 520; dmc performance 666 MHz, 194-666 of 666`, each value its file's; not yet by the launcher at a game's start there |

**GOG's offline installer alone in `gamedata`**, on the R36H and the Brick, by UI scripts:

| Check | Result |
|---|---|
| The game's page | its focus on the installer, `gamedata` above it in red, no game there |
| Unpack the game | its 290 files in `gamedata`, each the same bytes as linux-x86_64's unpack of it, no staging folder left |
| After it | the profile made from them, the engine up and its end clean; the next start on Home |

**The Brick**:

| Check | Result |
|---|---|
| The engine | full screen at 1024x768 on Vulkan, Liberty Island drawn, with sound (the owner's look) |
| Every map | loaded and drawn under each of Graphics' presets, 352 runs, none without frames ([every map](#every-map-on-the-brick)) |

Not yet run on the Brick: the launcher's window and pad by the firmware's SDL2. The Brick's rows
are runs of a launcher that drew by a driver of its own for fb0.

**With the Smart Pro's spruceOS app**, its launcher and engine these, but for the CPU modes,
started through the app's `launch.sh` on a fresh `DXL_HOME`:

| Check | Result |
|---|---|
| Vulkan and OpenGL ES | Liberty Island drawn on both, through the launcher |
| Full screen alone | a fresh `DXL_HOME`'s profile whose `DeusEx.ini` asks for a window, played by `dxl-cli --play`: full screen at 1280x720 on Vulkan, the launcher's log saying it set it |
| Descriptors | the engine holds none of the launcher's: its fonts not among them |
| A second start | handed to the running launcher, which takes its line |
| `dxl-cli --probe` | the GPU [as measured](#the-smart-pro-as-measured), in 0.5 s |
| [A profile](#measuring) | the engine as the launcher starts it, on Vulkan, OpenGL ES and Software ([performance](#performance)) |
| Face buttons by place | the pad's bottom one `Joy1`, its right one `Joy2`, in the engine's key log |
| The same, a Nintendo pad | a Nintendo Switch Pro Controller made by `uinput` (`057e:2009`, version `0x8111`, the kernel driver's codes), the pad its own (`SDL_GAMECONTROLLER_IGNORE_DEVICES`): bottom `Joy1`, right `Joy2`, left `Joy3`, top `Joy4` |

## Performance

What a frame costs on the handhelds measured: the Smart Pro here,
[the Brick](#every-map-on-the-brick) and [the R36H](#the-r36h-on-opengl-es) below.

How the Smart Pro's tables are taken:

- **The map**: Liberty Island's level start (`01_NYC_UNATCOIsland.dx`) unless a row names
  another.
- **The CPU**: spruceOS's Overclock, 2.0 GHz. The Ports' CPU mode is Performance, 1.8 GHz,
  unless the player changes it ([the CPU](#the-smart-pro-as-measured)).
- **The numbers**: frames a second, then milliseconds a frame, averaged over 60 frames, by the
  profiling hooks ([measuring](#measuring)).
- **The engine**: the commit each row names, every pawn thinking. The first table's are built
  with the SDK's GCC ([the toolchain](#the-toolchains)); `aea5d4c` and `4de67a5` differ only in
  the light map pages' borders, which Battery Park's thin maps under its fire feel.

| Engine | Renderer, resolution | FPS | Frame | Tick | Render CPU | GPU wait |
|---|---|---|---|---|---|---|
| `4de67a5` | Vulkan, 853x480 | 22.5 | ~44.5 | ~12.2 | ~29.2 | ~3.8 |
| `aea5d4c` | Vulkan, 1280x720 (native) | 16.4 | ~61.1 | ~10.5 | ~47.6 | ~20.2 |
| `aea5d4c` | OpenGL ES, 853x480 | 19.8 | ~50.5 | ~11.3 | ~37.5 | |
| `aea5d4c` | OpenGL ES, 1280x720 | 18.1 | ~55.4 | ~9.8 | ~42.8 | |
| `4de67a5` | Battery Park (outdoors), Vulkan, 853x480 | 31-33 | ~30.5-32 | ~9.7 | ~18-21 | ~2-5 |
| `c7ac0a3` | Software, 853x480 | 10.0 | ~99.6 | ~9.6 | ~87.5 | |
| `c7ac0a3` | Software, 1280x720 (native) | 6.1 | ~163.8 | ~10.3 | ~151.2 | |

How to read it:

- The render CPU includes the GPU wait, the lightmaps and the texture uploads.
- The hooks measure only the Vulkan device's GPU wait; in GL the driver's time lands inside the
  render CPU.
- The hooks' own timers take ~3.5 of the render CPU (`steady_clock::now`: each box and surface
  test is timed).

On Software the render CPU is the drawing too, on the four cores with NEON
([the software device](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/ENGINE.md#rendering)):

| Software's render CPU, at `c7ac0a3` | 853x480 | 1280x720 (native) |
|---|---|---|
| All of it | ~87.5 | ~151.2 |
| The tiles drawn at the frame's end | ~31 | ~71 |
| The wait there for those the three other cores drew while the frame was recorded | ~13 | ~38 |
| The frame scaled up to the screen | ~7 | none (each tile maps itself) |
| The window's present (SDL's texture, through the GPU) | ~11 | ~12 |

Tried and not kept, each on Liberty Island at 853x480 with every pawn thinking:

| Tried | Engine | Frames a second | What is kept gives |
|---|---|---|---|
| Surreal Engine's one pass of detail texture, in place of `D3DDrv`'s three bands, which sample it only nearer than 380 units | `590635b`, Vulkan | 17.0 | 20.0 |
| Bootlin's GCC 10.3 (glibc 2.33) in place of the SDK's GCC 13.2 (2.28), the same engine and launcher | `cfb396b`, Vulkan | 20.0 | 20.7 |
| The same | `cfb396b`, OpenGL ES | 17.3 | 18.1 |

Far pawns skipping their thinking (Distant AI) is no option either: it made the AI behave oddly,
so every pawn thinks every frame, as the original's (the owner's call).

### Every map on the Brick

Whether the package's defaults hold 30 frames a second on every map, and what each of Graphics'
presets would cost. The sweep:

- each of the game's 88 maps at its start, under the profile the Brick had and under each of
  Graphics' presets written into it ([measuring](#measuring));
- DXEngine `b0943054` with the profiling hooks, Vulkan at 1024x768 scaled up from the set's
  render scale;
- spruceOS's Ports mode, every core at 1.8 GHz; VSync and anti-aliasing off;
- 30 s a run, its loading in it, the player turning on the spot (`profile-map.sh`'s turn, 3000);
- frames a second over each run's windows of 60 frames, past its first two.

| Set, at `b0943054` | What it changes | Median | Slowest map | Maps at 30+ | At 60.2, the ceiling |
|---|---|---|---|---|---|
| The profile | as in 2000 at a render scale of 0.667, 683x512 | 58.1 | `06_HongKong_MJ12lab`, 30.2 | 88 | 32 |
| As in 2000 | the render scale 1 | 51.1 | the same, 27.7 | 87 | 12 |
| Enhanced | bloom, the render scale 1 | 26.3 | the same, 20.6 | 3 | 0 |
| Performance | no detail textures or volumetric lighting, the render scale 0.75 | 59.6 | the same, 31.2 | 88 | 41 |

The slow maps are held by the engine's thread. Seven are under 40 frames a second with the
profile: `01_NYC_UNATCOIsland`, `06_HongKong_MJ12lab`, `06_HongKong_WanChai_Market`,
`06_HongKong_WanChai_Underworld`, `09_NYC_Dockyard`, `12_Vandenberg_Cmd` and `14_OceanLab_Lab`.

| What the sweep shows, at `b0943054` | The numbers |
|---|---|
| Performance's lighter drawing, on those seven | gains a frame a second at most |
| The full resolution, on those seven | takes 4-11% from them |
| Bloom beside it, on those seven | takes a further 26-35% |
| The hottest runs | As in 2000's: four of them with the CPU's clock fallen below 1.8 GHz, the other sets' one or none |

So the package's defaults stay: the original's look at 480 lines (a new profile's render scale,
0.625 on the Brick; the measured profile's 0.667), every map at 30 frames a second or more. No
run passes 60.2 with VSync off, the presents keeping to the panel's 60 Hz yet tearing
(LPORT.40).

### The R36H on OpenGL ES

What the R36H, which has the RG40XX-H's GPU, makes of Liberty Island's start, and whether a
lighter set or the firmware's governors change it. The runs:

- the R36H: RK3326, four Cortex-A35 at 1,248 MHz; a Mali-G31, the RG40XX-H's GPU;
- DXEngine `b0943054` with the render devices' chain and the profiling hooks, OpenGL ES by
  KMSDRM at 640x480, under the profile it had and four sets written from it;
- VSync and anti-aliasing off; the pad not read, nobody being at the sticks;
- 60 s a run, its loading in it, the player turning on the spot (3000);
- EmulationStation stopped for each run and started again; each set's files in a scratch copy of
  the profile, the engine a hooks build beside it, away from the install.

Each cell has the frames a second, the median of the run's windows of 60 frames past its first
two, and in brackets the frame in milliseconds: its tick, its render and, of the render, the
buffers' swap, where the GL driver waits for the GPU. The two columns are the governors:

- **`performance`** for the CPU, the GPU and the memory (1,248, 520 and 666 MHz) is what
  dArkOS's EmulationStation gives a port unless the player chooses others
  (`sudo perfmax performance`, read from its process as it started the port).
- **`ondemand`**: the CPU kept its top clock, the GPU ran at 200 or 300 MHz for the most part
  and the memory at 450, at 328 under the software renderer.

| Set, at `b0943054` with the chain | `performance`, the default | `ondemand` |
|---|---|---|
| The profile: as in 2000, the render scale 1 | 19.6 (51.0: 11.2, 39.3, 7.2) | 15.5 (64.4: 12.7, 50.3, 11.7) |
| Performance: no detail textures or volumetric lighting, the render scale 0.75 | 20.3 (49.2: 11.1, 37.8, 6.0) | 15.1 (66.5: 13.1, 52.3, 13.4) |
| The render scale 0.667, 427x320 | 20.5 (48.8: 11.3, 37.0, 5.7) | 15.3 (65.2: 13.2, 51.0, 12.8) |
| The render scale 0.5, 320x240 | 20.9 (47.8: 11.1, 35.8, 5.0) | 16.0 (62.3: 13.0, 48.4, 11.2) |
| The software renderer, 640x480 | 8.1 (123.2: 12.0, 110.5) | 7.0 (141.9: 16.4, 124.4) |
| A profile on Vulkan, which the OpenGL ES device draws ([verified](#verified)) | 19.6 (51.1: 11.2, 39.2) | |

No set reaches 30 there, nor comes near it: the engine's thread holds the island, one of the
game's slowest maps ([every map on the Brick](#every-map-on-the-brick)).

| What was tried, at `b0943054` with the chain | What it gains |
|---|---|
| A quarter of the pixels, the render scale 0.5 | 1.3 frames a second: the tick and the render's own work are some 42 of the 47.8 ms left |
| The lighter sets, on demand | little or nothing, the GPU's governor lowering its clock as its load falls: 200 MHz through Performance's run, where the profile's ran at 300 or more for most of its own |

So no default changes: a new profile there begins as measured, OpenGL ES at a render scale of 1.

### Where a frame goes

Where the milliseconds of a frame go on the Smart Pro, and what is left to gain in each area.
The run: Vulkan at native 1280x720 at the level start, a sampled run of `4de67a5` (its frame as
long as in `aea5d4c`'s row), in ms, by the frame-time hooks and the device's CPU samples.

| Area, at `4de67a5` | ms a frame | What it is |
|---|---|---|
| The main thread's CPU | 42.3 | by the device's CPU samples |
| Game tick | ~10 | over the ~770 dynamic actors (the level ticks no static actor, as the original's) |
| Render CPU | ~28 | besides waits, lightmaps and uploads |
| Lightmaps | ~0.4 | |
| Texture uploads | ~0.3 | |
| `view+audio` | ~2 | mostly `UDXEngineAudioDevice::StartAmbience` reading every actor's `AmbientSound` each frame (~1.7) |
| GPU wait | ~21 at native, ~4 at 853x480 | the render's wait on the GPU |

- **The GPU** draws the previous frame while the input, tick and view run
  ([the Vulkan device](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/ENGINE.md#rendering)),
  and at native it is the longer. Its time is the render's wait plus the input, tick and view it
  overlaps. CPU and GPU compete for the SoC's shared memory.
- **At native a frame is about the render CPU plus the GPU's time.** At 853x480 the CPU's work
  is the frame: render-CPU savings count in full there, and the tick's too.
- **`view+audio`**: the original does the same scan every frame
  ([each frame](https://github.com/JuggyMcNutty/dx-reverse-info/blob/main/galaxy-dll.md#each-frame)):
  nothing to port.

**The game tick**, ~10:

| Part of the tick, at `4de67a5` | ms | What it is |
|---|---|---|
| Script VM | ~7 | `CallEvent` ~7.7 under the tick by the samples |
| The interpreter's own, of that | ~3 | `Frame::Run`, `ExpressionEvaluator`, `Frame::Call` self time: mostly the Cortex-A53 waiting on memory for each expression node |
| Physics | ~1.0 | `TickPhysics`, the walking, swimming and flying pawns and anything falling taking the tick at once, as the original's, without `TryStepToGround` |
| Collision traces | ~0.6 | `TraceTester::Trace`; the player's ladder probe and floor and wall materials ~0.2 |
| Per-actor work around the scripts | ~2.4 | `ULevel::TickDeusEx` ~1.2 and `TickActorDeusEx` ~0.6 self, `dynamic_cast` ~0.6 (`TryCast`) |

Left in the script VM: only a denser, compiled form of each function's code would change the
interpreter's own time, a rewrite of the evaluator's core. How the original does it:
[the script interpreter](https://github.com/JuggyMcNutty/dx-reverse-info/blob/main/core-dll.md#the-script-interpreter).

**The render CPU**, ~28, by section:

| Section, at `4de67a5` | ms |
|---|---|
| Visibility | 11.5 |
| Actors | 4.1 |
| End of frame (`unlock`) | 2.2 |
| Portals | 2.1 |
| BSP surfaces | 1.8 |
| Translucent | 1.6 |
| `PostRenderFlash` (script) | 1.3 |
| BSP set-up (`bsp-info`) | 1.2 |
| The rest | 1.3 |

Visibility, by part and by function:

| Visibility's part or function, at `4de67a5` | ms | What it is |
|---|---|---|
| Box tests | ~2.6 | ~3,200 a frame against `BspClipper`'s occlusion grid |
| Surface tests | ~2.7 | ~1,860 a frame against the grid |
| Portals | ~0.9 | |
| Actor set-up | ~0.9 | |
| The BSP walk, by function | ~2.2 and ~1.7 | `ProcessNodeSurface` and `ProcessNode`, cache misses |
| `DrawPolygon` | ~1.7 | |
| `DrawSpan` | ~1.2 | |
| `IsAABBVisible` | ~0.8 | |

The rest of the render CPU, by what does the work:

| Work, at `4de67a5` | ms | What it is |
|---|---|---|
| Actor meshes | ~3.9 | ~44 in view: `DrawLodMeshFaceDX` ~1.9 and the vertex lighting `GetVertexLight` ~0.5 of own time |
| The Vulkan driver | ~3.3 and ~2.3 | `libVK_IMG` and `libsrv_um`, each with what it calls, per draw call and submit |
| `UActor::UpdateBspInfo` | ~1.0 | the dynamic actors' BSP set-up each frame |
| `LightSystem::BeginFrame` | ~1.0 | every actor looked at for a light each frame (a script can change a static light) |
| The fractal textures | ~1.8 | `StepWater`, the wet textures |

What stands behind those numbers, and what is left:

- **Visibility**: the grid's rows are a cache line each, and the movers' mirrors are looked for
  among the movers with one. Left: the walk's memory.
- **The Vulkan driver**: without descriptor indexing a batch breaks at each texture. The light
  maps share pages, each with a border repeating its edges, and the opaque surfaces go by zone,
  texture and light map, so that a run of one texture and one page is one batch.
- **The static actors**: the 1,831 static actors of Liberty Island's 2,604, which do not move,
  are filed when the level sorts its actors and then a sixteenth a frame.
- **Lightmaps**: the `BarrelFire`, a dynamic light with the fire waver effect, rebuilds its 6
  lightmaps every frame, built, converted and sent only where its light reaches
  ([lighting](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/NATIVES.md#lighting)).
- **Fog maps**: in Battery Park a fog map takes only the fog lights a line of sight to it
  crosses, and one they leave clear is sent once: its one volumetric light's maps cost nothing a
  frame at the level start.
- **OpenGL ES** leads Vulkan at native, where Vulkan waits on the GPU, and trails it at 853x480
  ([the table](#performance)): the GL driver's time lands in its render CPU and is not
  overlapped by the tick.
- **The GL device's workarounds for this driver**: ENGINE.md's
  [rendering](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/ENGINE.md#rendering) and,
  for fullscreen,
  [running on our devices](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/ENGINE.md#running-on-our-devices).

### Measuring

How a frame-time profile is taken on a device:

1. Build the engine with the frame-time hooks: `tools/perf/perf.sh on` applies DXEngine's
   `tools/perf/perf-instrumentation.patch`
   ([the profiling hooks](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/ENGINE.md#the-profiling-hooks)).
2. Deploy it: `scripts/dx.sh deploy portmaster`.
3. Run `scripts/dx.sh profile portmaster [seconds] [label] [turn] [map]`. That runs
   [`tools/profile-map.sh`](tools/profile-map.sh) on the Smart Pro (its header documents the
   arguments, `SHOT`, `SAMPLE` and `DXE_PERF_DETAIL`) and brings back
   `build/portmaster/profile/perf-<label>.log`.
4. Take the hooks out, `tools/perf/perf.sh off`, and deploy again.

The log has the frame split into input, tick, render CPU, GPU wait, lightmaps and texture
uploads, the render CPU by section, the visibility pass by part, and the time under script
calls.

What a run is, and what to check before reading its numbers:

- **The engine** is started as the launcher does for the profile in use (its command line
  `dxl-cli --print-command`'s, `--url=<map>` added), in the package's folder.
- **The settings** are the profile's own `Settings.json`, and the script switches nothing: check
  the log's `settings:` line (renderer, anti-aliasing, render scale) before taking a run as
  native (one at 0.6666667 is an 853x480 run, whatever its label). For another renderer or
  resolution, set it there for the run and put the owner's value back after.
- **The CPU** is left as it is found, the log's `cpu:` line saying what the run had: over SSH
  that is the spruceOS menu's power-save, two cores, not the Ports' mode a game started from the
  list gets. For a run as the game plays, pause the menu (`kill -STOP` `principal.sh` and
  `MainUI`, which put power-save back) and set the four cores, the governor and the clock as the
  Ports' mode does, then put both back.
- **The pad** is read as the profile has it, and sticks that rest off their middle walk the
  player and turn the view: look at a run's shot (`SHOT`) before reading its numbers, or switch
  the pad off for the run (`"Enabled": false` in the `Settings.json`'s `Gamepad`).
- **The end**: a profile stops the engine with SIGKILL; started without the launcher, it leaves
  no `Running.ini`
  ([running it](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/ENGINE.md#running-it)).

`SAMPLE=1` also brings back samples of the main thread's CPU (4 ms apart) and the engine that
made them, for
[`tools/perf/sample-report.py`](https://github.com/JuggyMcNutty/DXEngine/blob/main/tools/perf/sample-report.py):

```sh
# from the parent folder of Port Ex Machina's repositories
SAMPLE=1 port-ex-machina/scripts/dx.sh profile portmaster 90 mylabel
NM=deps/toolchains/aarch64-godot-linux-gnu_sdk-buildroot-2023.08.x-4/bin/aarch64-godot-linux-gnu-nm \
    DXEngine/tools/perf/sample-report.py build/portmaster/profile/samples-mylabel \
    build/portmaster/profile/samples-mylabel.engine --sysroot deps/sysroots/portmaster \
    --root ULevel::Tick
```

#### Every map under each graphics preset

`scripts/dx.sh profile portmaster maps [seconds] [turn] [preset ...]` (30 s, 3000, every preset
by default) plays every map of the game, one after another, under each set: the profile in use
as it is (`base`), then each of Graphics' presets.

- **The sets** are written into copies of the profile's files by
  [`tools/preset-files.py`](tools/preset-files.py) from the launcher's own table
  (`src/core/settings_table.c`), anti-aliasing held at Off on a PowerVR as the launcher holds
  it.
- **The sweep** is run on the device by [`tools/profile-maps.sh`](tools/profile-maps.sh),
  detached: some three and a half hours for 88 maps and four sets.
- **The CPU** is as spruceOS's Performance mode sets it for Ports (every core online, the
  performance governor, 1.8 GHz on the A133P devices; `CPU_KHZ` for another), the menu paused.
- **The order** is each map's sets in turn, so that they see one device's heat.
- **At its end, or at a signal**, the profile's own files, the CPU and the menu are put back,
  the files checked.
- **`MAPS="<map>.dx ..."`** plays those maps alone.

`scripts/dx.sh profile portmaster maps-report` says how far it is, brings the logs back to
`build/portmaster/profile/maps-latest/` and writes `report.md` there by
[`tools/maps-report.py`](tools/maps-report.py): each set's median and slowest map, how many maps
reach 30, 25 and 20 frames a second, and every map's rate and its slowest stretch of 60 frames,
past each run's first two windows (the map's first frames, the player's first turn).

## Gotchas

What costs time on the handhelds, most of it spruceOS's and busybox's.

- **The development unit's battery warning and forced shutdown are off by hand.**
  - The warning is `Off` in `/mnt/SDCARD/Saves/spruce/spruce-config.json` (`Battery Settings` ›
    `lowPowerWarningPercent`; the original is beside it, `.bak-lowpower-20260923`).
  - `spruce/scripts/low_power_warning.sh` has its 1% forced shutdown disabled (the original is
    `low_power_warning.sh.bak-lowbat`).
  - The warning is tried with its level set above the battery's for a while (`"100"`: the script
    takes any number), the file put back after.
- **Pause the spruceOS menu while running anything that draws over SSH**:
  `kill -STOP $(pidof MainUI)`, and `kill -CONT` after (use a `trap`). Two programs on one
  framebuffer fight, and pad presses would drive the menu too.
- **Killing over SSH**: `ps | grep deusex` and `pkill -f` match the SSH command itself
  ([why](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/DEVELOPMENT.md#gotchas-that-cost-time));
  use `pidof`. busybox `killall` rejects `-x`. Always check afterwards: SSH-launched engines
  survive sloppy kills, and two engines fight over the display.
- **Several files off the device**: one `scp` with several sources on the device brings only the
  first. Use tar over SSH: `ssh spruce@<device> 'cd <dir> && tar cf - <files>' | tar xf -`.
- **busybox has no `timeout` and no `nohup`.** Use `setsid` with all three fds redirected, or
  SSH hangs waiting on the pipes.
- **busybox's `pgrep` matches `argv[0]`, its path and all**: `pgrep -x deusex.aarch64` finds
  nothing started as `./deusex.aarch64`; `pgrep 'deusex.aarch64$'` finds it, as procps's does on
  the desktop.
- **ash's `read -t` takes whole seconds**: `read -t 0.2` fails at once (`invalid timeout`), so a
  loop waiting on it spins.
- **A firmware's `find` may be busybox's**: spruceOS's `/usr/bin/find` is 1.27.2's, with no
  `-quit` and none of GNU's own options; `Deus Ex.sh` uses none (`test_pmscript` fails one).
- **spruceOS 4.2.0's SSH runs a command without a shell** (the Brick's:
  `spruce/bin/SSH/dropbear-wrapper.sh` `exec`s it): a loop, `;`, `&&` or a variable in the
  command fails (`for: not found`). A script on `sh -s`'s input runs, which is how `deploy` and
  `profile` send theirs, and [`tools/device-sh.sh`](tools/device-sh.sh) one of yours; spruceOS
  4.4.2's, the Smart Pro's, takes either.
- **A spruceOS message waiting for a button** (`acknowledge`) takes a press only when it is the
  last line its `getevent` wrote, and the sticks' noise is some 90 lines a second on `event3`:
  most presses are missed. Press again.
- **The screen is seen over SSH only by dumping the framebuffer.** The page shown is at the
  pan's line (`/sys/class/graphics/fb0/pan`, `x,y`; EGL flips between 0 and the panel's height).
  - On the Smart Pro: `dd if=/dev/fb0 bs=5120 skip=<y> count=720`, gzip it to copy, and decode
    it as BGRA (`magick -size 1280x720 -depth 8 bgra:frame -alpha off`).
  - On the Brick the stride is 4096 and the panel 1024x768 (`/sys/class/graphics/fb0/stride`).
  - `SHOT=<seconds>` keeps the first page mid-profile. While a game runs, both pages hold whole
    frames a frame apart (five dumps on Liberty Island apart in 0.04% to 0.05% of their pixels),
    and the pan flips during the second's read, so the shot is the frame shown or its neighbour;
    a still screen's pages are the same.
