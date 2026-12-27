# DXLauncher for PortMaster

Deus Ex on PortMaster's handhelds: DXLauncher, the launcher, tailored to a
handheld's screen and pad, with
[DXEngine](https://github.com/JuggyMcNutty/DXEngine) beside it, as one
PortMaster package, `deusex`. It finds the game in the port's own folder,
keeps each way of playing in a profile, with its own settings, saves and
screenshots, starts the engine and stays with it. It wears the game's look
and sound.

<p align="center">
  <img src="docs/screenshots/home.png" width="100%"
       alt="Home: the game's logo and buttons, the profile, its latest save">
</p>

**You need your own copy of Deus Ex, version 1112fm**, GOG's or Steam's
(1002f, the first release, runs with a warning; a 1112fm copy whose
`DeusEx.exe` another launcher or a patch replaced plays too, with a
warning). None of the game's files are included.

DXLauncher is part of
[Port Ex Machina](https://github.com/JuggyMcNutty/port-ex-machina). Made
with AI assistance.

## Status

The package plays on the handhelds it is run on
([the devices](ports/portmaster/README.md#the-devices)):

| Handheld | Firmware | Status |
|---|---|---|
| TrimUI Smart Pro | spruceOS, its PortMaster | plays |
| R36H | dArkOS4Clone, its PortMaster | plays |
| Anbernic RG40XX-H, a tester's | muOS | plays, at 8 to 15 frames a second by the tester's eye |
| TrimUI Brick | spruceOS | starts and draws, every map at 30 frames a second or more; not yet played by hand |

PortMaster's other firmwares are not yet run.

- **The renderers**: the game plays on Vulkan or OpenGL ES, or on the CPU
  with Software, at 853 × 480 on the Smart Pro by default
  ([performance](ports/portmaster/README.md#performance)).
- **The engine**:
  [where it differs from the original](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/NATIVES.md).
- **Known defects**: the launcher's are in
  [`docs/LAUNCHER.md`](docs/LAUNCHER.md#known-defects). Those a player can
  meet are under [Platform notes and gotchas](#platform-notes-and-gotchas),
  each with its ID in Port Ex Machina's
  [`bugs.md`](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/bugs.md).

[Where to report a bug](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/README.md#reporting-bugs).

## Requirements

| What | You need |
|---|---|
| Handheld | an aarch64 handheld whose firmware has PortMaster, and glibc 2.28 or newer |
| Libraries | the firmware's own SDL2, 2.26.1 or newer, and its OpenAL: the package uses them and brings neither ([the toolchains](ports/portmaster/README.md#the-toolchains)) |
| Graphics | a GPU driver with Vulkan or OpenGL ES 3.1; with none, the CPU draws (Software), at half the frame rate or less |
| Controls | the handheld's own pad; one with one stick or none has a layout of its own ([controls](#controls)) |
| The game | Deus Ex, version 1112fm: its folders from a PC, or GOG's offline installer of it ([which copies play](docs/LAUNCHER.md#an-install)) |
| Card | some 760 MB for the game, and room for saves and screenshots |

## Download

Take `DX-portmaster.zip` from
[Port Ex Machina's releases](https://github.com/JuggyMcNutty/port-ex-machina/releases):
DXLauncher with DXEngine, as a PortMaster package.

### Installing it

1. Unzip it into your firmware's ports folder, so that `Deus Ex.sh` and the
   folder `deusex` are there. On spruceOS that is `Roms/PORTS` on the SD
   card, `/mnt/SDCARD/Roms/PORTS` on the device: spruceOS's PortMaster does
   not install from its `autoinstall` folder. Another firmware's PortMaster
   may take the zip there unopened; that is not yet tried.
2. Copy the game's folders into `ports/deusex/gamedata`, as
   [the package's README](ports/portmaster/package/README.md#installation)
   says. Or copy GOG's offline installer of the game, `setup_deus_ex_*.exe`,
   into `gamedata` alone: the first run unpacks the game there.
3. Start Deus Ex from the Ports list; on spruceOS refresh the list first.

Coming from the spruceOS app, its game folder `Roms/PORTS/DeusEx` is the
port's own folder on the card:
[the package's README](ports/portmaster/package/README.md#installation) says
what to move (LPORT.38).

## First run and playing

The first start makes your profile, in three pages: Welcome, The game and
Your profile ([the first run](docs/LAUNCHER.md#the-first-run)).

1. **The game** lists the game it finds in `gamedata`: choose it. With GOG's
   installer there in its place, the page lists the installer: choose it,
   and **Unpack the game** on its page unpacks the game there, once it has
   checked the card has room for its 760 MB. The installer stays, to delete.
2. **Your profile** says what will be made, and how it begins: its name, its
   graphics, the engine's defaults or a preset, and its controller's layout.
   **Make the profile** makes it, the game's settings and keys imported.
3. **Home** has Play, and Continue on your latest save.

How a new profile begins:

- **The renderer**: Vulkan; OpenGL ES where the handheld has no Vulkan or
  its firmware draws by KMSDRM; Software where it has no GPU driver
  ([Settings](docs/LAUNCHER.md#settings)).
- **The picture**: with the engine's defaults, the scene drawn at 480 lines
  and scaled up to a taller screen, anti-aliasing and VSync off.
- **The pad**: DXController, its right stick at half the mod's own speed.

Quit from the game's menu, and the launcher ends with the game: the
firmware's list comes back. With **Back here after playing** on (Settings,
Launcher), Home opens again. After a game that did not end cleanly,
DXLauncher opens on Recovery ([Recovery](docs/LAUNCHER.md#recovery)).

### Controls

DXLauncher's screens: the d-pad or the left stick moves, A chooses, B goes
back. To leave DXLauncher, choose Quit on Home: Select+Start ends only the
game.

In the game the layout is DXController's; a handheld with one stick or none,
such as the TrimUI Brick, has it reshaped, L2 a shift. Every button is in
[the package's README](ports/portmaster/package/README.md#controls).

### Where your files are

Everything is in the port's folder, `ports/deusex`:

| What | Where |
|---|---|
| The game | `ports/deusex/gamedata` |
| Settings: `launcher.ini`, and each profile's `DeusEx.ini`, `User.ini` and `Settings.json` | `ports/deusex/conf/config/dxlauncher` |
| Saves | `ports/deusex/conf/data/dxlauncher/profiles/<profile>/Save` |
| Logs | `ports/deusex/conf/state/dxlauncher/launcher.log`; the last game's, `ports/deusex/conf/state/dxlauncher/profiles/<profile>/logs/last-run.log`; the script's, `ports/deusex/log.txt` |

`<profile>` is the profile's folder, `default` for the first. Copy
`ports/deusex/conf` to back up the profiles, their settings, saves and
screenshots
([where everything lives](docs/LAUNCHER.md#where-everything-lives)).

## Platform notes and gotchas

- **Quit from the game's menu.** Select+Start, PortMaster's exit, ends the
  game at once, as a crash would: Recovery follows, and the settings changed
  since the game started are not kept (LPORT.36). MENU does nothing in the
  game.
- **Save before the battery runs low.** In a game spruceOS warns of a low
  battery by buzzing SOS twice and blinking its light, its message waiting
  for its menu. At 1% it shuts the handheld down, as it does with the power
  key held, and kills the game: what is saved in the game is kept, the
  settings changed since it started are not, and Recovery opens at the next
  start (LPORT.37).
- **A missing game shows no message on spruceOS**: Deus Ex does not start.
  Put the game, or GOG's installer, in `ports/deusex/gamedata`.
- **The firmware sets the CPU's speed**, the launcher none. On spruceOS it
  is the Ports' CPU Mode (Performance unless changed, Overclock faster); on
  dArkOS, EmulationStation's governor for the game or for Ports (performance
  unless changed; on demand is slower, as
  [measured](ports/portmaster/README.md#the-r36h-on-opengl-es)).
- **A game that is slow**: `launcher.log` says when a profile began on
  another renderer than Vulkan, and names the governors and clocks the
  firmware held as the game started
  ([diagnosing](ports/portmaster/README.md#diagnosing)). On a tester's
  RG40XX-H under muOS the game runs at 8 to 15 frames a second by the
  tester's eye (LPORT.41).
- **Vulkan that does not start** is no stop: the engine draws by OpenGL ES
  in its place, and on the CPU only where that does not start either.
- **The picture tears**, VSync being off by default. Display's Vertical sync
  on gives a whole picture, the game then held to 30 or 20 frames a second
  (LPORT.40).
- **On a 640 × 480 screen**, the R36H's, the game's interface runs past the
  screen's edges (WIN.65) and DXLauncher's text is small (LUI.26).
- **The right stick's speed** is DXController's setting, in the game:
  Settings, Controller. A new profile begins at half the mod's own speed.
  The game's Mouse Sensitivity is the mouse's alone (LPORT.42).
- **Sticks that do not click**, the Smart Pro's: DXController's crouch and
  its drop in the inventory have no button there.
- **DXController needs the stock `DeusEx.u`**, GOG's or Steam's. With a
  translation's or another mod's, and in a mod's profile, the game plays on
  the engine's own pad; the Controller page says why. A game that joins or
  hosts a server runs without it
  ([DXController](docs/LAUNCHER.md#dxcontroller)).
- **Deleting is for good.** A handheld has no trash: a profile, save or
  screenshot deleted in DXLauncher cannot be brought back. DXLauncher asks
  first.

## Updating and removing

**To update**, unzip the new one over the old: `gamedata` and `conf` stay.

**To remove it**, delete `Deus Ex.sh` and `deusex`, the game and the
profiles in it with it, or uninstall Deus Ex in PortMaster, which deletes
the same. Copy `ports/deusex/conf` off the card first to keep your profiles
and saves.

## Features

- **Made for the handheld**: full screen at its panel's size, driven by its
  own pad from the first frame, with an on-screen keyboard for text.
- **It finds the game** in the port's `gamedata` folder,
  `ports/deusex/gamedata`, which PortMaster's script hands it. The first run
  makes a profile from it, the game's settings and keys imported. Nothing in
  the game's folder is written but an ini a command line names (`INI=`,
  `USERINI=`).
- **GOG's installer**: with GOG's offline installer of the game in
  `gamedata` in place of the game, the first run unpacks the game there
  itself, with no PC.
- **The firmware's CPU**: the launcher sets none; on spruceOS the Ports' CPU
  Mode does (Performance unless changed, Overclock faster).
- **The device's defaults**: the scene drawn at 480 lines and scaled up, two
  thirds of the Smart Pro's screen; anti-aliasing and VSync off.
- **Profiles**: one for each way of playing, with its own settings, keys,
  controller, saves and screenshots.
- **Settings**: those the engine really reads, on eight pages: display,
  graphics, audio, keyboard and mouse, controller, gameplay and HUD,
  multiplayer, and the launcher's own.
- **DXController**: dsgls's
  [DXController](https://github.com/dsgls/DXController), on unless switched
  off: a weapon and augmentation wheel, the pad in every menu, conversation
  and device, an on-screen keyboard; the Smart Pro's sticks do not click, so
  its crouch and its drop in the inventory have no button there
  ([how it plays](docs/LAUNCHER.md#dxcontroller)).
- **Saves and screenshots**: Continue on the latest save, load or delete
  any, look through the game's screenshots. A delete is for good, after the
  page asks.
- **Multiplayer**: the game's servers, from the local network and
  333networks' master server; favourites, passwords, an address joined.
- **Mods**: those with no code of their own, each played through a profile
  of its own, its folders first
  ([which play](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/NATIVES.md#mods)).
- **Recovery**: after a crash, how the run ended, the end of its log, and
  what to try next.

## Screenshots

<table>
  <tr>
    <td width="50%"><img src="docs/screenshots/saves.png" width="100%"
        alt="Saves, each with its place, date and snapshot"></td>
    <td width="50%"><img src="docs/screenshots/graphics.png" width="100%"
        alt="Settings, Graphics: the renderer and how the game is drawn"></td>
  </tr>
  <tr>
    <td align="center">Saves, each with its snapshot</td>
    <td align="center">Graphics</td>
  </tr>
  <tr>
    <td width="50%"><img src="docs/screenshots/keyboard.png" width="100%"
        alt="The on-screen keyboard, a profile's name typed on the pad"></td>
    <td width="50%"><img src="docs/screenshots/multiplayer.png" width="100%"
        alt="Multiplayer: the servers 333networks lists"></td>
  </tr>
  <tr>
    <td align="center">The on-screen keyboard</td>
    <td align="center">The game's servers</td>
  </tr>
</table>

The shots are of this branch's PC build, at the Smart Pro's 1280 × 720. The
Graphics shot has a CPU mode row, which the package's page does not have.

## Building

Port Ex Machina fetches this branch beside the engine, cross-builds both
from a PC, packs them and deploys them to a device over SSH
([the port](ports/portmaster/README.md#build-and-run)):

```sh
scripts/dx.sh deps   portmaster       # the toolchain and the sysroot
scripts/dx.sh test   portmaster       # the unit tests, on the PC's build
scripts/dx.sh deploy portmaster       # build, stage, send into the device's ports folder
scripts/ci.sh package portmaster      # DX-portmaster.zip, checked against PortMaster-New's rules
```

## The branch

`portmaster` is linux-aarch64's launcher with PortMaster's port
(`ports/portmaster`, its preset in `CMakePresets.json`) and the handhelds'
tailoring on top, each a commit of its own
([what differs](ports/portmaster/README.md#what-differs-from-linux-aarch64)):

- the big screen alone, no desktop, deleting for good, the game full screen
  alone, a pad without stick clicks;
- its window and its pads from each firmware's own SDL2;
- PortMaster's package. The Smart Pro's spruceOS app, `trimui-smartpro`, is
  retired, its CPU modes and its game hook with it; its release tags keep
  its commits.

Cross-built it makes `deusex-launcher` (`deusex.aarch64` in the package),
`dxl-cli` and `dxl-shots`; its host build, `ports/linux-x86_64/port.cmake`
and its preset, makes them for the PC and runs the tests.

Nothing merges into it, `main` included: a change from linux-aarch64 comes
over by a deliberate cherry-pick
([the branches](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/PORTING.md#the-branches)).

## Documentation

- [`docs/LAUNCHER.md`](docs/LAUNCHER.md): the launcher, from the files it
  writes to its known defects.
- [`ports/portmaster/README.md`](ports/portmaster/README.md): the port, for
  developers: building and sending, the package, what differs, the devices
  as measured, what is verified, performance and gotchas.
- [`ports/portmaster/package/README.md`](ports/portmaster/package/README.md):
  the package's README for players, in its `deusex` folder.
- The other platforms, each a branch of its own:
  [Port Ex Machina's ports](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/README.md#engine-ports).
- How ports work:
  [`PORTING.md`](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/PORTING.md).

## License

[zlib](LICENSE); what the package carries of others', its fonts, libraries,
engine and DXController, under their own terms
([`THIRD-PARTY.md`](THIRD-PARTY.md); each a file of its own in the package's
`deusex/licenses`). Deus Ex belongs to its owners; this project is not
affiliated with or endorsed by them.
