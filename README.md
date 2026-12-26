# DXLauncher for PortMaster

Deus Ex on PortMaster's handhelds: DXLauncher, the launcher, tailored to a
handheld's screen and pad, with [DXEngine](https://github.com/JuggyMcNutty/DXEngine)
beside it, as one PortMaster package, `deusex`. It finds the game in the
port's own folder, keeps each way of playing in a profile, with its own
settings, saves and screenshots, starts the engine and stays with it. It
wears the game's look and sound.

<p align="center">
  <img src="docs/screenshots/home.png" width="100%"
       alt="Home: the game's logo and buttons, the profile, its latest save">
</p>

**You need your own copy of Deus Ex, version 1112fm**, GOG's or Steam's
(1002f, the first release, runs with a warning; a 1112fm copy whose
`DeusEx.exe` another launcher or a patch replaced plays too, with a warning).
None of the game's files are included.
DXLauncher is part of
[Port Ex Machina](https://github.com/JuggyMcNutty/port-ex-machina). Made with
AI assistance.

**Status**: the package plays on the TrimUI Smart Pro under spruceOS's
PortMaster and on the R36H under dArkOS4Clone's, and draws every map at 30
frames a second or more on the TrimUI Brick, not yet played there by hand; the game on
Vulkan or OpenGL ES, or on the CPU with Software, at 853 × 480 on the Smart
Pro by default ([performance](ports/portmaster/README.md#performance);
[where the engine differs](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/NATIVES.md)).
A tester's RG40XX-H under muOS plays it, at 8 to 15 frames a second by the tester's eye;
PortMaster's other firmwares are not yet run ([the devices](ports/portmaster/README.md#the-devices)).
[Where to report a bug](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/README.md#reporting-bugs).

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
- **The firmware's CPU**: the launcher sets none; on spruceOS the Ports'
  CPU Mode does (Performance unless changed, Overclock faster).
- **The device's defaults**: the scene drawn at two thirds of the screen's
  size and scaled up, anti-aliasing and VSync off.
- **Profiles**: one for each way of playing, with its own settings, keys,
  controller, saves and screenshots.
- **Settings**: those the engine really reads, on eight pages: display,
  graphics, audio, keyboard and mouse, controller, gameplay and HUD,
  multiplayer, and the launcher's own.
- **DXController**: dsgls's [DXController](https://github.com/dsgls/DXController),
  on unless switched off: a weapon and augmentation wheel, the pad in every
  menu, conversation and device, an on-screen keyboard; the Smart Pro's
  sticks do not click, so its crouch and its drop in the inventory have no
  button there ([how it plays](docs/LAUNCHER.md#dxcontroller)).
- **Saves and screenshots**: Continue on the latest save, load or delete
  any, look through the game's screenshots. A delete is for good, after
  the page asks.
- **Multiplayer**: the game's servers, from the local network and
  333networks' master server; favourites, passwords, an address joined.
- **Mods**: those with no code of their own, each played through a
  profile of its own, its folders first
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

The shots are of this branch's PC build, at the Smart Pro's 1280 × 720; the Graphics page's
still has the CPU mode row the package no longer has.

## Download

Take `DX-portmaster.zip` from
[Port Ex Machina's releases](https://github.com/JuggyMcNutty/port-ex-machina/releases):
DXLauncher with DXEngine, as a PortMaster package.

1. Unzip it into your firmware's ports folder, so that `Deus Ex.sh` and the
   folder `deusex` are there. On spruceOS that is `Roms/PORTS` on the SD
   card, `/mnt/SDCARD/Roms/PORTS` on the device: spruceOS's PortMaster does
   not install from its `autoinstall` folder. Another firmware's PortMaster
   may take the zip there unopened; that is not yet tried.
2. Copy the game's folders into `ports/deusex/gamedata`, as
   [the package's README](ports/portmaster/package/README.md#installation)
   says. Coming from the spruceOS app, its game folder `Roms/PORTS/DeusEx`
   is the port's own folder on the card: that README says what to move
   (LPORT.38).
   Or copy GOG's offline installer of the game, `setup_deus_ex_*.exe`, into
   `gamedata` alone: the first run lists it, and its page unpacks the game
   there, once it has checked the card has room for its 760 MB; the
   installer stays, to delete.
3. Start Deus Ex from the Ports list; on spruceOS refresh the list first.

The controls are in
[the package's README](ports/portmaster/package/README.md#controls).

**Save before the battery runs low.** In a game spruceOS warns of a low
battery by buzzing SOS twice and blinking its light, its message waiting for
its menu; at 1% it shuts the handheld down, as it does with the power key
held, and kills the game: what is saved in the game is kept, the settings
changed since it started are not, and Recovery opens at the next start
(LPORT.37). Select+Start, PortMaster's exit, ends it the same way (LPORT.36):
quit from the game's menu instead. MENU does nothing in the game.

The profiles, their settings, saves and screenshots are in
`ports/deusex/conf`: copy that folder to back them up
([where everything lives](docs/LAUNCHER.md#where-everything-lives)).

To update, unzip the new one over the old: `gamedata` and `conf` stay. To
remove it, delete `Deus Ex.sh` and `deusex`, the game and the profiles in it
with it, or uninstall Deus Ex in PortMaster, which deletes the same.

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

`portmaster` began from `trimui-smartpro`, linux-aarch64's launcher with
the Smart Pro's tailoring, a branch deleted on 2026-12-20 whose commits its
release tags keep: it keeps that tailoring, takes its window and its pads from
each firmware's own SDL2, and has PortMaster's package where the spruceOS app,
its CPU modes and its game hook were
([what differs](ports/portmaster/README.md#what-differs-from-linux-aarch64)).
Cross-built it makes `deusex-launcher` (`deusex.aarch64` in the package),
`dxl-cli` and `dxl-shots`; its host build, `ports/linux-x86_64/port.cmake`
and its preset, makes them for the PC and runs the tests. Nothing merges
into it, `main` included: a change from linux-aarch64 comes over by a
deliberate cherry-pick
([the branches](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/PORTING.md#the-branches)).

## Documentation

- [`docs/LAUNCHER.md`](docs/LAUNCHER.md): the launcher, from the files it
  writes to its known defects.
- [`ports/portmaster/README.md`](ports/portmaster/README.md): the port, the
  package, the devices as measured, the Smart Pro's performance.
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
