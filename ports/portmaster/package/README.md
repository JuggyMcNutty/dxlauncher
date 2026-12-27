## Notes

Thanks to Ion Storm and Eidos Interactive for Deus Ex; to Surreal Engine's authors (Magnus
Norddahl and its contributors), whose engine DXEngine is forked from; to dsgls for DXController;
and to the PortMaster crew and the testers.

### Installation

You need Deus Ex: Game of the Year Edition from [GOG](https://www.gog.com/en/game/deus_ex),
installed on a PC or as GOG's offline installer. Copy these folders of the installed game into
`ports/deusex/gamedata/`:

- `System`
- `Maps`
- `Music`
- `Sounds`
- `Textures`
- `Help`

`gamedata` comes with the package, with a note of this that may stay there; `data`, beside it,
is DXLauncher's own. At the first start DXLauncher finds the game there: choose it, then the
defaults, and play. DXLauncher keeps its profiles, saves, screenshots and logs in
`ports/deusex/conf`.

Or copy GOG's offline installer of the game, `setup_deus_ex_*.exe`, into
`ports/deusex/gamedata/` alone: at the first start DXLauncher lists it, and its page unpacks
the game there, once it has checked the card has room for its 760 MB. The installer stays
there, to delete.

On spruceOS a missing game shows no message: Deus Ex just does not start. Its speed is
spruceOS's own CPU Mode for Ports (Performance unless you change it; Overclock is faster); on
dArkOS, EmulationStation's governor for the game or for Ports (performance unless you change
it; on demand is a quarter slower).

Coming from the spruceOS app (`App/DeusEx`): on the card, which ignores letter case, the app's
game folder `Roms/PORTS/DeusEx` is this port's own folder. Copy or move its six folders into
its `gamedata`, and what is in `Saves/DXLauncher` into its `conf`, before the first start, and
your profiles and saves come along. Uninstalling Deus Ex in PortMaster deletes that whole
folder, with the game and saves in it.

## Controls

DXLauncher's screens: the d-pad or the left stick moves, A chooses, B goes back. To leave
DXLauncher, choose Quit on Home: Select+Start ends only the game.

In the game, DXController's layout (a profile's Controller page can turn it off, for
DXLauncher's own layouts in Settings, Controller):

| Button | Action |
| :-- | :-- |
| Left stick / right stick | Move / look |
| R2 / L2 | Fire / scope, laser sight |
| A / B | Jump / reload |
| X / Y | Use, pick up / change ammo |
| L1 / R1, held | Weapon wheel / augmentation wheel |
| Select | Inventory and the other screens |
| Start | Menu (save, load, quit) |
| Left stick click | Crouch |
| D-pad | Belt slots 1 to 4 |

How fast the right stick turns the view is DXController's setting, in the game: Settings,
Controller, which has each stick's dead zone too. A new profile begins at half the mod's own
speed, 0.2 where the mod has 0.4. The game's Mouse Sensitivity is the mouse's alone.

On a device with one stick or none, such as the TrimUI Brick, L2 is a shift and the d-pad
moves and turns. A tap of the d-pad turns the view a little, a hold faster.

| Button | Alone | With L2 held |
| :-- | :-- | :-- |
| D-pad up / down | Forward / back; with one stick, look up / down | Look up / down; with one stick, belt slots 1 / 4 |
| D-pad left / right | Turn | Strafe; with one stick, belt slots 2 / 3 |
| A | Jump | Crouch, on or off |
| B | Reload | Drop, in the inventory |
| X | Use, pick up | Scope |
| Y | Change ammo | Laser sight |
| L1 / R1 | Weapon / augmentation wheel: hold, pick with the d-pad, let go | Lean left / right |
| Start | Menu | Quick save |
| R2 | Fire | |
| Select | Inventory and the other screens | |

In menus, conversations and devices the d-pad moves, A chooses and B goes back.

Select+Start ends the game at once, as a crash would: DXLauncher's Recovery screen follows,
and settings changed since the game started are not kept. To keep them, quit from the
game's menu.

## Compile

These files are built from DXLauncher's `portmaster` branch at `{{LAUNCHER}}`, DXEngine at
`{{ENGINE}}`, and DXController's release
[`{{DXCONTROLLER}}`](https://github.com/JuggyMcNutty/DXController/releases/tag/{{DXCONTROLLER}})
(GPLv3; its source is there). [Port Ex Machina](https://github.com/JuggyMcNutty/port-ex-machina)
builds them: `scripts/dx.sh deps portmaster`, `build`, `stage`, then
`scripts/ci.sh package portmaster`.

### Port details

The engine is [DXEngine](https://github.com/JuggyMcNutty/DXEngine), an open-source engine
for Deus Ex, a hard fork of [Surreal Engine](https://github.com/dpjudas/SurrealEngine),
written from the game's documented behaviour, with none of the original's code. The launcher
is [DXLauncher](https://github.com/JuggyMcNutty/dxlauncher), a recreation of the game's own,
with [DXController](https://github.com/JuggyMcNutty/DXController) (GPLv3, dsgls's controller
mod) played unless a profile's option says no. The engine draws through the firmware's own
SDL2 on OpenGL ES 3.1 or Vulkan, and plays its sound through the firmware's OpenAL. The
launcher's SDL3, which no firmware has, is built into `deusex.aarch64`, and takes its window
and its controller from that same SDL2. Each part's licence is in `licenses/`.

### Testing

Run on: the TrimUI Smart Pro (spruceOS 4.4.2's PortMaster, 1280x720), the R36H (dArkOS4Clone
20261126's PortMaster, 640x480; the game's interface runs past the screen's edges there, and
DXLauncher's text is small) and the TrimUI Brick (spruceOS 4.2.0, 1024x768; every map drawn at
30 frames a second or more, not yet played by hand). By a tester, on an Anbernic RG40XX-H
(muOS 2601.1, 640x480): it plays, at 8 to 15 frames a second as the tester saw it.
