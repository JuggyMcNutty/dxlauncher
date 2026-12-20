### Installation

You need Deus Ex: Game of the Year Edition from [GOG](https://www.gog.com/en/game/deus_ex),
installed on a PC. Copy these folders of the installed game into `ports/deusex/gamedata/`:

- `System`
- `Maps`
- `Music`
- `Sounds`
- `Textures`
- `Help`

At the first start DXLauncher finds the game there: choose it, then the defaults, and play.
DXLauncher keeps its profiles, saves, screenshots and logs in `ports/deusex/conf`.

On spruceOS a missing game shows no message: Deus Ex just does not start. Its speed is
spruceOS's own CPU Mode for Ports (Performance unless you change it; Overclock is faster).

Coming from the spruceOS app (`App/DeusEx`): on the card, which ignores letter case, the app's
game folder `Roms/PORTS/DeusEx` is this port's own folder. Copy or move its six folders into
its `gamedata`, and what is in `Saves/DXLauncher` into its `conf`, before the first start, and
your profiles and saves come along. Uninstalling Deus Ex in PortMaster deletes that whole
folder, with the game and saves in it.

### Controls

DXLauncher's screens: the d-pad or the left stick moves, the bottom face button chooses, the
right one goes back.

In the game, DXLauncher's Modern layout (Settings, Controls changes it):

| Button | Action |
| :-- | :-- |
| Left stick | Move |
| Right stick | Look |
| Right trigger | Fire |
| Left trigger | Use, pick up |
| Bottom face button | Jump |
| Right face button | Crouch |
| Left face button | Reload |
| Top face button | Inventory |
| Left / right shoulder | Previous / next belt item |
| Select | Laser sight |
| Start | Menu (save, load, quit) |
| D-pad up / down | Scope / ammunition |
| D-pad left / right | Lean left / right |

Select+Start ends the game at once, as a crash would: DXLauncher's Recovery screen follows,
and settings changed since the game started are not kept. To keep them, quit from the
game's menu.

### Port details

The engine is [DXEngine](https://github.com/JuggyMcNutty/DXEngine), an open-source engine
for Deus Ex, a hard fork of [Surreal Engine](https://github.com/dpjudas/SurrealEngine),
written from the game's documented behaviour, with none of the original's code. The launcher
is [DXLauncher](https://github.com/JuggyMcNutty/dxlauncher), a recreation of the game's own,
with [DXController](https://github.com/JuggyMcNutty/DXController) (GPLv3, dsgls's controller
mod) played unless a profile's option says no. The engine draws through the firmware's own
SDL2 on OpenGL ES 3.1 or Vulkan, and plays its sound through the firmware's OpenAL. The
launcher's SDL3, which no firmware has, is built into `deusex.aarch64`. Each part's licence
is in `licenses/`.

### Source and build

[Port Ex Machina](https://github.com/JuggyMcNutty/port-ex-machina) builds it:
`scripts/dx.sh deps portmaster`, `build`, `stage`, then `scripts/ci.sh package portmaster`.

### Testing

Run on: the TrimUI Smart Pro (spruceOS 4.4.2's PortMaster, 1280x720), the R36H (dArkOS4Clone
20261126's PortMaster, 640x480; the game's interface runs past the screen's edges there, and
DXLauncher's text is small) and the TrimUI Brick (spruceOS 4.2.0, 1024x768; it has no sticks,
so the game was started and drawn, not played).
