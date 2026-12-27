# DXLauncher for the Xbox 360

Deus Ex on an RGH or JTAG Xbox 360, as two homebrew titles: DXLauncher, a launcher made for the
TV and the controller, and [DXEngine](https://github.com/JuggyMcNutty/DXEngine), our engine,
which plays the game. The launcher keeps your profiles, settings and saves, hands the game to the
engine and takes it back when it ends; both are cross-built on a PC with
[xsdk](https://github.com/xenosworks/xsdk).

<p align="center">
  <img src="docs/screenshots/home.png" width="100%"
       alt="Home: the game's logo and buttons, the profile, its latest save">
</p>

**You need your own copy of Deus Ex, version 1112fm**, GOG's or Steam's (1002f, the first
release, runs with a warning; a 1112fm copy whose `DeusEx.exe` another launcher or a patch
replaced plays too, with a warning). None of the game's files are included. DXLauncher is part of
[Port Ex Machina](https://github.com/JuggyMcNutty/port-ex-machina). Made with AI assistance.

## Status

DXLauncher and DXEngine run on the console, and the game plays on Vulkan at 720p: about 26 frames
a second on Liberty Island, 30 in Hong Kong's market and 38 in Area 51's bunker
([performance](ports/xbox360/README.md#performance)). Verified on a JTAG console
([the port's status](ports/xbox360/README.md#status),
[everything verified](ports/xbox360/README.md#verified)):

- a new game from the game's own menu, through the intro and Liberty Island into UNATCO HQ,
  within the console's memory, by scripted runs
  ([ENG.62, ENG.69](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/bugs.md#eng-the-engine-its-input-and-its-config));
- a new game played by hand with the pad, through Liberty Island's fight and into UNATCO HQ, the
  game's menus worked through DXController;
- DXLauncher's pages, Play and the return to Home, mods switched on and off, and Recovery after
  a game that did not end cleanly;
- saves made on the console loading on a PC, and a PC's on the console;
- a public server joined from the game's own Multiplayer menu and played;
- the sound, by recordings made on the console and compared with the desktop's; no one has
  listened to it on a TV yet.

Known defects: the launcher's are in [`docs/LAUNCHER.md`](docs/LAUNCHER.md#known-defects).
Those a player can meet on the console are under
[Platform notes and gotchas](#platform-notes-and-gotchas), each with its ID in Port Ex Machina's
[`bugs.md`](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/bugs.md).
[Where to report a bug](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/README.md#reporting-bugs).

## Requirements

What you need to play:

- **The console**: an Xbox 360 with the RGH or JTAG hack, on its retail kernel. The port is
  developed on a JTAG with the last kernel update
  ([the console, as measured](ports/xbox360/README.md#the-device-as-measured)).
- **A way to start homebrew**: a dashboard or file manager that starts `.xex` titles, such as
  FreeStyle Dash. For online play from the stock dashboard, DashLaunch's `sockpatch`
  ([below](#platform-notes-and-gotchas)).
- **The video output** set to 720p or 1080p, progressive, over HDMI or component.
- **Room on the console's hard drive**: some 50 MB for the app, some 750 MB for the game, and
  more for saves and screenshots.
- **An Xbox 360 controller**: the launcher and the game are played with it.
- **A PC**, to unpack the download and copy it and the game to the console, over FTP or on a USB
  drive.

## Download

To play, take the app. The launcher and the engine are also released each alone:

- **The app**, DXLauncher and DXEngine together with dsgls's DXController:
  [`DX-xbox360.zip`](https://github.com/JuggyMcNutty/port-ex-machina/releases/latest/download/DX-xbox360.zip)
  in Port Ex Machina's latest release
  ([every release](https://github.com/JuggyMcNutty/port-ex-machina/releases)).
- **The launcher alone**, `DXLauncher-xbox360.zip`, in
  [this repository's releases](https://github.com/JuggyMcNutty/dxlauncher/releases), tagged
  `xbox360-<date>-<sha8>`.
- **The engine alone**, `DXEngine-xbox360.zip`, in
  [DXEngine's](https://github.com/JuggyMcNutty/DXEngine/releases), tagged the same way.

### Installing it

1. Unpack the zip on a PC. It holds one folder, `DeusEx`: the two titles, `DXLauncher.xex` and
   `DXEngine.xex`, with their files.
2. Copy the `DeusEx` folder to the console's hard drive, over FTP or from a USB drive with a file
   manager. These steps use `Hdd:\Apps\DeusEx`, where the project's own tools put it; the titles
   call their folder `game:\`.
3. Make a `Game` folder in it and put the game there, one of two ways:
   - **From a GOG or Steam install**: copy its `Help`, `Maps`, `Music`, `Sounds`, `System` and
     `Textures` folders, some 750 MB, so that `Hdd:\Apps\DeusEx\Game\System\DeusEx.exe` is there.
     To bring your PC's saves, copy the game's `Save` folder too: the first start copies its saves
     into your profile.
   - **From GOG's offline installer**: put it in `Game` in place of the game, renamed
     `setup_deus_ex_goty.exe`. The console's hard drive takes names of 42 characters at most, and
     GOG's has 56; any name that begins `setup_deus_ex` and ends `.exe` is found. The first
     start's page offers **Unpack the game**, which unpacks the game there once it has checked the
     drive has room for its 760 MB. The installer stays, for you to delete.
4. Mods, if you want them: each in a folder of its own in a `Mods` folder beside `Game`
   ([mods](#platform-notes-and-gotchas)).
5. Set the console's video output to 720p or 1080p, then start `DXLauncher.xex` from your
   dashboard or file manager.

With no game in `Game` yet, DXLauncher makes the `Game` and `Mods` folders, says where the game
goes, and quits.

## First run and playing

The first start makes your profile, `default`, from the game in `Game`, its settings and key
bindings imported and its saves copied, and opens Home with no setup pages
([the first run](docs/LAUNCHER.md#the-first-run)). Its graphics start on the As in 2000 preset,
on Vulkan.

**Play**, or **Continue** on your latest save, hands the game to the engine: DXLauncher's title
ends and `DXEngine.xex` starts. The TV shows "DEUS EX" and "Loading" (or "Joining" and the server)
while it loads.

When you quit the game, the engine starts DXLauncher again, which records how the game ended and
opens Home. With **Back here after playing** off (Settings, Launcher), it goes to the dashboard
instead ([the game and the launcher](docs/LAUNCHER.md#the-game-and-the-launcher)).

### Controls

| Button | In DXLauncher | In the game, with DXController |
|---|---|---|
| Left stick | move | move |
| Right stick | | look |
| D-pad | move | belt slots 1 to 4 (up, left, right, down) |
| A | choose; on a text field, the on-screen keyboard | jump |
| B | back | reload |
| X | | use, pick up |
| Y | | change ammo |
| LB, RB | change tabs | the weapon wheel, the augmentation wheel |
| LT | | scope or laser |
| RT | | fire |
| Back | | inventory and persona menus |
| Start | play | main menu |
| Left stick click | | crouch |

In the game's menus, conversations and devices the d-pad moves, A confirms and B cancels
([all of DXController's controls](https://github.com/dsgls/DXController#controls)). For text, the
game opens DXController's own keyboard for a new game's name, a computer's login and an ATM, and
the console's own (XAM's) for a save's name and the other fields. Online, the layout changes a
little ([DXController online](docs/LAUNCHER.md#dxcontroller)).

### Where your files are

| What | On the console |
|---|---|
| The two titles and their files | the app's folder, `game:\` to the titles |
| The game; the mods | `game:\Game`; `game:\Mods` |
| Settings: `launcher.ini`, and each profile's `DeusEx.ini`, `User.ini` and `Settings.json` | `game:\DXLauncher\config` |
| Saves | `game:\DXLauncher\data\profiles\<profile>\Save` |
| Screenshots | `game:\DXLauncher\config\profiles\<profile>\engine\Screenshots` |
| Logs | `game:\DXLauncher\state\launcher.log`; the last game's, `game:\DXLauncher\state\profiles\<profile>\logs\last-run.log` |

`<profile>` is the profile's folder, `default` for the first. Copy the `DXLauncher` folder to back
up everything of yours. Nothing is written to `Game` but the game DXLauncher unpacks there from
GOG's installer ([where everything lives](docs/LAUNCHER.md#where-everything-lives)).

For a bug report, copy `last-run.log` off the console; Recovery's log page shows it on the TV.

### Saves and a PC

A save is a folder, `SaveNNNN` or `QuickSave`. Copied from the profile's `Save` folder on the
console into a PC's save folder, it loads there, and a PC's loads on the console the same way
(tried with DXEngine on Linux, both ways). On a PC the original game keeps its saves in the game's
`Save` folder, and DXLauncher in each profile's own
([on Linux](https://github.com/JuggyMcNutty/dxlauncher/blob/linux-x86_64/docs/LAUNCHER.md#where-everything-lives)).

## Platform notes and gotchas

What differs on the console, and what can go wrong there:

- **Retail kernel only.** The titles are developed and verified on an RGH or JTAG console's
  retail kernel. A devkit kernel shadowbooted with RGLoader is never used here and is untried.
- **Use a progressive video output.** On 480i or 1080i, vulkan4xenon's swapchain fails, and the
  Vulkan drawing with it. The game draws at 1280x720, scaled up on a 1080p output.
- **Online play from the stock dashboard needs DashLaunch's `sockpatch`.** Where the stock
  dashboard is the console's default (DashLaunch's `launch.ini` with no `Default`), a title's
  network sockets are refused (error 10013) unless `sockpatch` is on: no server list and no
  online game.
- **Now and then the console freezes between titles**
  ([X.19](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/bugs.md#x-the-harness-the-scripts-and-ci)):
  as the dashboard comes back after a title ends, and once with DXLauncher idle. Only turning the
  console off and on helps; the cause is not known. DXLauncher's hand-over to the game has never
  failed.
- **A crash ends at the dashboard, not in DXLauncher.** The titles have no fault handler: a crash
  ends the game within seconds and the dashboard comes back, and a stack overflow hangs the
  console until it is restarted. Start DXLauncher again: Recovery shows how the game ended and
  the end of its log.
- **Memory is the console's limit.** Running out ends the game, losing what was not saved, and
  DXLauncher opens on Recovery with the engine's error, `std::bad_alloc`. Scripted runs stay
  within it ([Status](#status)); a long session played by hand is due
  ([ENG.62, ENG.69](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/bugs.md#eng-the-engine-its-input-and-its-config)).
- **Starting the game takes some 13 seconds**, where a PC takes under one: the engine reads its
  packages from the hard drive ([the start](ports/xbox360/README.md#the-start)).
- **The CPU sets the frame rate.** Turning off detail textures, volumetric lighting, decals,
  coronas or moving lights moves Liberty Island's frame by under a millisecond. The game also
  holds a frame for 60 to some 220 ms at a conversation's camera cut, the first sight of a room,
  an InfoLink, a bark or a fight's start
  ([ENG.68, ENG.70](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/bugs.md#eng-the-engine-its-input-and-its-config)).
- **Fewer settings than on a PC.** No anti-aliasing (vulkan4xenon draws one sample a pixel), no
  vertical sync switch (every frame is synced), no HDR, render scale or GPU choice, and every run
  is full screen. The renderers are Vulkan and Software, which draws on the CPU
  ([Settings](docs/LAUNCHER.md#settings)).
- **DXController needs the stock `DeusEx.u`**, GOG's or Steam's. With a translation's or a mod's
  `DeusEx.u`, and in a mod's profile, the game plays on the engine's own pad without the mod; the
  Controller page says why.
- **Online games run without DXController**, as a server refuses a client whose `DeusEx.u`
  differs. A join from the game's own Multiplayer menu comes back to DXLauncher, which starts the
  game again on that server without the mod. On one public server's map the game stalls about once
  a minute
  ([ENG.76](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/bugs.md#eng-the-engine-its-input-and-its-config)).
- **Mods** go in `Mods`, each in a folder whose name is 42 characters or fewer, the most the
  console's FATX drive takes. One plays at a time, switched on Home's Mods, each through a
  profile of its own. The console cannot ask the engine about a mod before it runs, so every mod
  is listed; one with native code of its own stops where it calls it, and Recovery says so
  ([which play](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/NATIVES.md#mods)).
- **Deleting is for good.** The console has no trash: a profile, save or screenshot deleted in
  DXLauncher cannot be brought back. DXLauncher asks first.

## Updating and removing

**To update**, copy the new zip's `DeusEx` folder over the one on the console, replacing its
files. The zip has no `Game`, `Mods` or `DXLauncher` folder, so the game, the mods and your
profiles, settings and saves stay as they are. It does carry `DXEngine.args`: if you edited yours
for a dedicated server, edit it again.

**To remove**, delete the app's folder, `Hdd:\Apps\DeusEx`. That deletes the game copied there,
the mods, and the `DXLauncher` folder with every profile, save and screenshot: copy `DXLauncher`,
or the saves, off the console first. DXLauncher keeps all its files in that folder.

## Features

What DXLauncher does on the console:

- **Made for the console**: full screen on the TV at 720p, driven by its pad from the first
  frame, with an on-screen keyboard for the launcher's text.
- **No setup**: the game in its `Game` folder becomes your first profile at the first start, its
  settings and keys imported.
- **GOG's installer**: given GOG's offline installer in the `Game` folder, it unpacks the game
  there itself, with no Windows PC to run the installer on.
- **Profiles**: one for each way of playing, each with its own settings, keys, saves and
  screenshots.
- **Settings**: those the engine really reads that the console can use, on seven pages: display,
  graphics, audio, controller, gameplay and HUD, multiplayer, and the launcher's own.
- **DXController**: dsgls's [DXController](https://github.com/dsgls/DXController), always on for
  the game: a weapon and augmentation wheel, the pad in every menu, conversation and device
  ([how it plays](docs/LAUNCHER.md#dxcontroller)).
- **Saves and screenshots**: Continue on the latest save, load or delete any, look through the
  game's screenshots.
- **Multiplayer**: the game's servers, from the local network and 333networks' master server;
  favourites, passwords, an address joined.
- **Mods**: a mod's folder dropped in `Mods` is a switch on Home's Mods, played through a profile
  of its own.
- **The game handed over and back**: the launcher's title starts the engine's and ends; the
  engine's starts the launcher's again as the game ends.
- **Recovery**: after a crash, how the run ended, the end of its log, and what to try next
  ([Recovery](docs/LAUNCHER.md#recovery)).
- **A dedicated server**: `DXEngine.xex` started by itself reads its words from `DXEngine.args`
  beside it; with `--server` and `--url=<map>` there it runs a server, its status on the TV, the
  pad's Back stopping it ([the port](ports/xbox360/README.md#build-and-run)). A client joining
  it is not verified yet.
- **The game's look and sound**: its logo, menu buttons, colour theme, title music and menu
  sounds, read from your copy.

## Screenshots

<table>
  <tr>
    <td width="50%"><img src="docs/screenshots/saves.png" width="100%"
        alt="Saves, each with its place, date and snapshot"></td>
    <td width="50%"><img src="docs/screenshots/graphics.png" width="100%"
        alt="Settings, Graphics: the As in 2000 preset, Vulkan the renderer"></td>
  </tr>
  <tr>
    <td align="center">Saves, each with its snapshot</td>
    <td align="center">Graphics: Vulkan, anti-aliasing off</td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/screenshots/controller.png" width="100%"
        alt="Settings, Controller: the Xbox 360 pad, DXController on"></td>
    <td width="50%"><img src="docs/screenshots/multiplayer.png" width="100%"
        alt="Multiplayer: the servers 333networks lists"></td>
  </tr>
  <tr>
    <td align="center">The console's pad, DXController on</td>
    <td align="center">The game's servers</td>
  </tr>
</table>

The shots are taken on the console, of this branch's title driven by a UI script
([how it is tested](docs/LAUNCHER.md#how-it-is-tested)).

## Building

Port Ex Machina fetches this branch beside the engine, then builds, sends and runs it
([its quick start](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/README.md#quick-start)):

```sh
scripts/dx.sh deps    xbox360          # xsdk, its toolchain, SDL-xenon, vulkan4xenon
scripts/dx.sh test    xbox360          # the launcher's unit tests, on the PC's build
scripts/dx.sh build   xbox360          # DXEngine.xex, and DXLauncher.xex by the xbox360 preset
scripts/dx.sh deploy  xbox360 --game   # build, stage, send over xbdm, and the game once
scripts/dx.sh run     xbox360          # start the engine there, its log here
scripts/dx.sh profile xbox360          # Liberty Island's frame rate and where a frame goes
```

Sending needs xbdm, the debug monitor DashLaunch loads, on the console (TCP 730). What the build
needs and makes, and how the console is reached:
[the port](ports/xbox360/README.md#build-and-run); its pitfalls:
[the port's gotchas](ports/xbox360/README.md#gotchas).

## The branch

`xbox360` is linux-x86_64's launcher with the Xbox 360's port (`ports/xbox360`, its preset in
`CMakePresets.json`) and the console's tailoring on top, each a commit of its own
([what differs](ports/xbox360/README.md#what-differs-from-linux-x86_64)):

- the console's platform code, and the game handed to the engine's title and back;
- the big screen alone, no desktop, deleting for good, the game full screen alone;
- the settings cut to what the console can use;
- the game and the mods in fixed folders, DXController always on.

It builds two ways:

- **Cross-built**, it makes `DXLauncher.xex`, beside the engine's title, which DXEngine's
  `xbox360` branch builds.
- **Its host build**, `ports/linux-x86_64/port.cmake` and its preset, makes `deusex-launcher`,
  `dxl-cli` and `dxl-shots` for the PC and runs the tests.

Nothing merges into it, `main` included: a change from linux-x86_64 comes over by a deliberate
cherry-pick
([the branches](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/PORTING.md#the-branches)).

## Documentation

Where to read more:

- [`docs/LAUNCHER.md`](docs/LAUNCHER.md): the launcher in depth, from the files it writes to its
  known defects.
- [`ports/xbox360/README.md`](ports/xbox360/README.md): the port, for developers: the toolchain,
  building and sending, the console as measured, what is verified, its performance and gotchas.
- [DXEngine's `xbox360` branch](https://github.com/JuggyMcNutty/DXEngine/blob/xbox360/README.md):
  the engine's console code.
- The other platforms, each a branch of its own:
  [Port Ex Machina's ports](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/README.md#engine-ports).
- How ports work:
  [`PORTING.md`](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/PORTING.md).

## License

[zlib](LICENSE). What the app carries of others' is under their own terms
([`THIRD-PARTY.md`](THIRD-PARTY.md)): the engine's `DXEngine-LICENSE.md`; in its `licenses/`,
xsdk's, vulkan4xenon's, SDL-xenon's and newlib's notices; and DXController, under the GNU GPL,
version 3 or later.

Deus Ex belongs to its owners; this project is not affiliated with or endorsed by them. Xbox and
Xbox 360 are trademarks of Microsoft; this project is not affiliated with or endorsed by it.
