# DXLauncher

DXLauncher is a launcher for Deus Ex: an app of its own, outside the game's
folder. It finds the game, keeps the player's settings and saves in a
profile, starts
[DXEngine](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/ENGINE.md)
and stays with it.

It is two programs, in C11, the core with no SDL:

- `deusex-launcher`, the launcher. Its screens are a window of its own,
  drawn with SDL3 and SDL3_ttf: Home, the first run, Settings, Profiles,
  Mods, Saves, Screenshots, Multiplayer, Recovery, the log, About
  ([the window](#the-window)).
  - SDL3 takes the window and the pads from the firmware's own SDL2, the
    engine's ([how](../ports/portmaster/README.md#the-window-and-the-pads)).
- `dxl-cli`, the same with no window, for scripts and for looking
  ([dxl-cli](#dxl-cli)).

It keeps part of the original, which `main` recreates
([what it changes](#what-it-changes-from-the-original)).

This file is the PortMaster package's copy: linux-aarch64's, tailored to
PortMaster's handhelds, their screen and pad and no desktop, each change
said in its place
([what differs](../ports/portmaster/README.md#what-differs-from-linux-aarch64)).

The launcher is the desktop Linux branches', linux-x86_64's and
linux-aarch64's, whose launcher commits each come over to the other by a
cherry-pick
([the branches](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/PORTING.md#the-branches)).

| To read about | Sections |
|---|---|
| The files and the game | [Where everything lives](#where-everything-lives), [An install](#an-install) |
| A profile and what it holds | [The first run](#the-first-run), [Profiles](#profiles), [Mods](#mods), [Saves and screenshots](#saves-and-screenshots) |
| Playing | [Multiplayer](#multiplayer), [One start](#one-start), [The game and the launcher](#the-game-and-the-launcher), [Recovery](#recovery) |
| The window | [The window](#the-window), [Settings](#settings), [The controller](#the-controller), [DXController](#dxcontroller) |
| Scripts, tests and the original | [dxl-cli](#dxl-cli), [How it is tested](#how-it-is-tested), [What it changes from the original](#what-it-changes-from-the-original), [Known defects](#known-defects) |

## Where everything lives

The launcher keeps its files in the home's XDG folders, each with a
`dxlauncher` folder in it (`src/core/xdg.h`). `DXL_HOME=<dir>` puts all four
under one folder, a scratch home; a relative one is taken from the working
folder. PortMaster's script, `Deus Ex.sh`, names one: the port's `conf`
folder, `ports/deusex/conf`, beside its `gamedata`.

Nothing is written to the game's folder, but for one ini: the one a line's
`INI=` or `USERINI=` names, the original's words. That one is taken from
`System`, its folders and name found in any case, and the engine and the
launcher read and write it.

| Folder | What is in it |
|---|---|
| `$XDG_CONFIG_HOME/dxlauncher/` (`~/.config`) | `launcher.ini` |
| `$XDG_CONFIG_HOME/dxlauncher/profiles/<id>/` | a profile's `profile.ini`, `DeusEx.ini`, `User.ini` and `engine` folder |
| `$XDG_DATA_HOME/dxlauncher/` (`~/.local/share`) | `gamecontrollerdb.txt`, `mods`, `dxcontroller` |
| `$XDG_DATA_HOME/dxlauncher/profiles/<id>/` | a profile's `Save` and `Screenshots` |
| `$XDG_STATE_HOME/dxlauncher/` (`~/.local/state`) | `launcher.log`; in `profiles/<id>/`, each profile's `Running.ini`, `LastRun.ini` and `logs` |
| `$XDG_CACHE_HOME/dxlauncher/profiles/<id>/Cache/` (`~/.cache`) | the inis' `CachePath`: a net game's downloads |
| `$XDG_RUNTIME_DIR` (else `/tmp/deusex-launcher-<uid>`, made 0700) | every launcher's lock, and each client's channel |

### The launcher's own files

`launcher.ini` keeps:

| Key | What it holds |
|---|---|
| `[Launcher] Profile` | the active profile |
| `Engine` | the engine chosen |
| `ReducedMotion`, `ReturnAfterPlaying`, `RenderDriver`, `MusicVolume`, `SoundVolume` | the launcher's own settings ([Settings](#settings)) |
| `[Install.<id>]` `Path`, `Version`, `SHA1` | each install met |

The data folder holds:

- `gamecontrollerdb.txt`: the controllers the launcher has mapped, in SDL's
  words ([the controller](#the-controller));
- `mods`: the launcher's mods folder ([Mods](#mods));
- `dxcontroller`: the changed `DeusEx.u` DXController plays with
  ([DXController](#dxcontroller)).

The state folder holds `launcher.log`, each start's. A start beside a
running launcher appends to it.

The cache folder holds, beside the profiles' folders, `audit`: the paths
Mods' audit of a mod reads ([Mods](#mods)).

### A profile's files

| File or folder | In | What it is |
|---|---|---|
| `profile.ini` | config | `[Profile]` `Name`, `Install`, `Mod` ([Mods](#mods)), `EngineArgs`, `Favourites` ([Multiplayer](#multiplayer)); `DXController`, `DXControllerProblem`, `[DXController.Undo]`, `[DXController.Input]` ([DXController](#dxcontroller)) |
| `DeusEx.ini`, `User.ini` | config | the engine's `--ini` and `--userini` |
| `engine` | config | the engine's `--userdir`: `Settings.json` (its renderer, how it draws, the controller's settings), a class's own config files, the engine's log |
| `Save` | data | the inis' `SavePath` |
| `Screenshots` | data | the engine's shots |
| `Running.ini`, `LastRun.ini` | state | the crash sentinel and the last run's end ([Recovery](#recovery)) |
| `logs` | state | the engine's output, `last-run.log` and `previous-run.log` |
| `Cache` | cache | the inis' `CachePath`: a net game's downloads |

- The `engine` folder's `Screenshots` is a link to the profile's
  `Screenshots`. On a filesystem with no links, exFAT or FAT, that folder is
  the shots folder itself.
- Before a run, `last-run.log` becomes `previous-run.log`. One that cannot
  be moved there, held open by another program, is emptied for the run, with
  a warning in `launcher.log`.
- In the package, the default profile's `last-run.log` is
  `ports/deusex/conf/state/dxlauncher/profiles/default/logs/last-run.log`.

### The runtime folder

`$XDG_RUNTIME_DIR` holds what tells one launcher of another
([one start](#one-start)):

- `deusex-launcher.<hash>.lock`, a lock on which every launcher of a home
  marks itself running;
- each client's `deusex-launcher.<hash>.<pid>.<n>.sock`, a channel a second
  start hands its command line over, the newest's first, removed as it ends.

### A profile's inis

- **`Paths`**: a profile's inis keep `[Core.System]`'s `Paths` as the game
  has them: the engine resolves them against the game's `System` folder. A
  mod's profile names the mod's folders before them, by their absolute paths
  ([Mods](#mods)), and, while a game plays with DXController, that mod's two
  ([DXController](#dxcontroller)).
- **`SavePath` and `CachePath`** are absolute, the profile's.
- **Line ends** are LF, as the engine writes them back.
- **Their text** is as the engine reads it: a byte a character, Latin-1. A
  UTF-16 file is kept UTF-16, and one holding a character past Latin-1, a
  path under such a home, is written UTF-16. The text ends at its first NUL:
  what is past it is neither read nor written back.
- A `SavePath`, `CachePath` or `Paths` an earlier launcher wrote as UTF-8 is
  read as that UTF-8 at the next run.
- The launcher's own inis are UTF-8.

The engine never touches `~/.config/DXEngine`, which the harness's runs
read: an engine whose `--version` lacks `userdir` is refused.

### A home that has moved

A profile whose `SavePath` ends as its own does but under another data
folder, as after a home that has moved (`DXL_HOME` or the XDG folders), is
written for the folders it is in:

- **When**: at each start, but a `--dry-run` or `--print-command`, or one
  beside a running launcher.
- **What**: that `SavePath`, the `Paths` under the old data folder (a mod's
  in the mods folder), `profile.ini`'s `Mod` and, likewise, its `CachePath`.
  `launcher.log` says so.
- **The order**: `profile.ini` first, `DeusEx.ini` last, so that a start cut
  short between them is mended at the next.
- A `SavePath` of the player's own elsewhere is left as it is.

### How a file is written

A file the launcher writes is written whole or not at all
(`dxl_path_write_atomic`):

- **To a new file beside it**, synced, then renamed over it. The new file's
  name is the launcher's own, `.<file>.dxl-` and six characters. One that a
  write killed before its rename left there is swept by the file's next
  write, once a minute old.
- **A link is written through**: its target is replaced, or made where the
  link points when it is not there yet, and the link is kept. One that
  cannot be followed, a loop, is refused.
- **The mode is kept**: the new file has the mode the old one had, set only
  where the new one's differs. A filesystem with no permissions to keep
  (exFAT, FAT) refusing that is no failure.
- **A read-only file is not replaced**: its save fails,
  `<file> is read-only`, as the original's write in place does. To root too
  where its every write bit is off, as Windows' read-only attribute holds
  for an administrator.
- **One file's failure stops no other's save**: `User.ini` is written
  whatever `DeusEx.ini`'s save did, the profile's file whatever
  `launcher.ini`'s did. Settings says which file was not written: the game
  reads the files, and a change that is in none is not kept.

A file it copies is copied in place, not synced: Duplicate's engine files
([Profiles](#profiles)). The import's saves and shots are each copied whole
or not at all, and synced ([the first run](#the-first-run)).

### The launcher's own folder

The launcher's own folder is where `deusex-launcher` is. It holds:

- the engine beside it: `DXEngine` and its `.pk3`;
- `THIRD-PARTY.md`, with the notices it names (`DXEngine-LICENSE.md`);
- `data/`: the window's type (`data/fonts`), the engine's renderers and what
  each needs of the machine (`renderers.ini`), `Settings.json`'s defaults
  (`engine-settings.json.default`) and DXController's files
  (`data/dxcontroller/`, [DXController](#dxcontroller)).

That engine is the one played with unless another is chosen, on Settings'
Launcher page or Home's The engine..., `launcher.ini`'s `[Launcher] Engine`.
`DXL_ENGINE=<path>` names one over both.

`Settings.json`'s defaults are the handhelds':

- no multisampling;
- no VSync, which below the panel's 60 Hz would hold the game to 30 or 20;
- a render scale of 0.6666667, 853x480 on the Smart Pro. A profile the first
  run's pages begin with the engine's defaults has 480 lines of its panel's
  instead, the panel's own on one of 480 lines or fewer
  (`dxl_es_default_render_scale`), as Back to the defaults gives it too.

## An install

An install is a copy of the game the launcher can make a profile from. What
makes a folder one is `src/core/install.c`'s; which builds play is
`src/core/gamedb.c`'s, the engine's own list, which Port Ex Machina's
`scripts/dx.sh check` holds them to.

A folder is an install when `System/DeusEx.exe` is there, each name in any
letter case, as the engine finds them. Beside it go the files the engine
cannot start without, in any letter case too: `System`'s `Core.u`,
`Engine.u`, `Extension.u`, `DeusEx.u`, `DeusExUI.u`, `Default.ini` and
`DefUser.ini`, and `Maps/DX.dx`.

The engine plays it when that file's SHA1 is one it knows:

| `System/DeusEx.exe` | What the launcher does |
|---|---|
| 1112fm, GOG's and Steam's | plays |
| 1002f, the first release | runs with a warning |
| one of another hash, beside 1112fm's packages | plays 1112fm, with a warning in the finder's row, on Home and in `launcher.log` at each start |
| one of another hash, beside others' packages | refused, the message naming the first that is not 1112fm's |

An exe of another hash is another launcher's in the stock one's place, a
patched or a localized one. Neither program runs the exe, so its packages
decide:

- The packages are 1112fm's when `System`'s `Core.u`, `Engine.u` and
  `DeusEx.u` each have a GUID of the same file's list in its header, read
  alone.
- Such an install goes only to an engine whose `--version` has
  `game-by-packages`: another is refused, saying so.
- The GUIDs are GOG's and Steam's, whose packages are the same files. A copy
  that carries others is a row more in the list, the engine's too.

## The first run

With no profile yet, the first run makes `default`, in three pages
(`src/app/session.c`):

| Page | What it is |
|---|---|
| Welcome | what the launcher is and does |
| The game | the install the profile is made from |
| Your profile | what will be made, before anything is, and how it begins |

Your profile's choices of how it begins are:

- its name;
- its graphics: the engine's defaults, or one of [Graphics'](#settings)
  presets;
- with a controller connected, its [layout](#the-controller): Modern over
  the game's own three buttons or none, else the controls as imported, a
  layout of the player's.

`dxl-cli` has no pages: it makes the profile from `--game=<dir>`'s install.

### Where the game is looked for

The game lists what the finder finds (`src/core/finder.c`, its places in
`src/core/finder_places.c`), in a worker of the window's, each folder once
and checked, as it is found:

1. the folder `--game=<dir>` names, and the installs `launcher.ini` lists;
2. the libraries Steam's `libraryfolders.vdf` lists, the game where its
   `appmanifest_6910.acf` puts it, as Steam's distro package, its Flatpak
   and its Snap keep them;
3. Heroic's GOG games, the `installed.json` of its `gog_store`, and each
   folder in `~/Games/Heroic`;
4. each folder in `~/GOG Games` and `~/Games`;
5. what each of Lutris' games runs, a program named from its folder in the
   folder Lutris' `pga.db` has the game in (read with SQLite, opened read
   only), and its Wine prefix;
6. Bottles' bottles and the other Wine prefixes: `$WINEPREFIX`, `~/.wine`,
   winetricks', those in `~/Games` and Heroic's;
7. the drives `/proc/self/mountinfo` has mounted in `/run/media`, `/media`
   and `/mnt`, however deep, each once, at its top and two folders down. A
   network file system's or an automount point's (NFS, SMB, SSHFS, autofs
   and the like) is left out: a walk would wake it or wait on it.

In a prefix's `drive_c`, and on a drive, it looks where Windows' installers
put the game:

- `DeusEx`, the CD's folder;
- each folder in `GOG Games`, GOG Galaxy's `Games` and `Games`;
- Steam's library;
- each folder in spruceOS's `Roms/PORTS`, the Smart Pro's card's.

A Windows Steam in a prefix gives its libraries too. Its list's Windows
paths (`D:\SteamLibrary`) are taken where the prefix's `dosdevices` lead, in
any letter case; a network path (`\\server\share`) is passed over.

### A folder shown

An install the finder misses is shown by the launcher's folder browser,
which a pad works. A game's `System` folder, shown or named, is taken for
the game it is in.

The browser reads each folder in a worker of the window's, saying it reads
until it is done. A network mount that does not answer so holds the worker
alone: the folder above, Home folder and Cancel go on working, and Use this
folder waits for the folder's list.

### GOG's installer

GOG's offline installer of the game (`setup_deus_ex_*.exe`, as GOG names it)
stands in for the game where a player has no PC to run it on.

**Where it is offered.** The game lists those in `gamedata`, the folder
`--game=<dir>` names, after the installs: the port's script, `Deus Ex.sh`,
starts the launcher with one there and no game. It lists those in
`~/Downloads`, `~/Download` and the home folder too. A folder shown, by the
browser, that holds no game but holds one gives it.

The page's focus is on the first install that plays or, with none, on the
first installer, not on `gamedata`'s row above it, no game in it.

**Its page.** Chosen, it is read (`src/core/inno.c`), and its page, GOG's
installer, says what it is, how many files it has and where the game goes:

- the installer in `gamedata`, the folder `--game` names: into that folder
  and no other, since the port's script looks for the game there alone;
- elsewhere, into `Deus Ex` beside it;
- or into another folder, which Another folder... chooses: the game into it
  when it is empty, else into a `Deus Ex` in it.

A folder on a volume with fewer bytes free than the game's files is refused
before anything is written. A game already where it would go, unpacked there
before or not, is chosen at once, the launcher saying that copy is used.

**Unpacking.** Unpack the game unpacks it in a worker of the window's
(`src/core/installer.c`), saying how far it is, with Cancel. Then comes Your
profile, from the game unpacked, as from one found.

- **What is unpacked**: the game's folder (`{app}`) and GOG's file parts put
  back together, as GOG's installer puts them, each file's SHA-1 checked
  against the installer's. Never the installer's own files, Windows' or
  GOG's redistributables (`__redist`).
- **What is refused**: an installer with a file whose path would leave the
  folder; one with no `System/DeusEx.exe`, which is no Deus Ex's; a
  destination that holds a game, or a folder or file of one of the game's
  top names.
- **Whole or not at all**: the game goes into a hidden folder in the
  destination, `.dxl-unpacking`, is checked as an install, then moved up.
  The destination has the whole game or none of it. What was beside it --
  the installer, the rest of `gamedata` -- is left as it is.
- **Stopped**, cancelled, the window closed or failed
  (`No space left on device`): nothing of the game is left, and the folder
  is gone again when it was made for it.

**Which installers are read.** The reader takes Inno Setup's layouts 5.5.0
to 6.3, unicode, the data in the exe and not encrypted, stored, zlib, LZMA
or LZMA2, as GOG's offline installers are. Another is refused, saying why,
6.4's among them.

GOG's of Deus Ex GOTY, 1.112fm (Revision 1.6.3.0), is Inno Setup 5.6.2's
layout as GOG builds it. Its 290 files, 759 MB, are innoextract's byte for
byte, the game's icon, which it carries twice, the later of the two, as
installing leaves it.

### What the profile is made from

The profile is made from the install by `dxl_profile_import`
(`src/core/profile.c`), in the window and in `dxl-cli` alike, reading the
install and writing nothing there:

- **`DeusEx.ini`**: the game's own, else `Default.ini`.
  - One with no `[Core.System] Paths`, a stub the engine cannot start from,
    is `Default.ini` with its values over it. A key it gives, once or line
    by line (`ServerActors`), is in place of all `Default.ini`'s lines of
    that key.
  - The engine's own sections (`Engine.DXEngineClient`,
    `DXEngineAudioDevice` and `DXEngineRenderDevice`) come from
    `DXE-DeusEx.ini`, which the engine writes when no launcher names an ini,
    for each the game's lacks. Then each key of them they lack is written,
    as the engine would take it (`src/core/engine_sections.h`).
- **`User.ini`**: the newer of `User.ini` and `DXE-User.ini`, else
  `DefUser.ini`. The bindings the original game saved, in
  `[Extension.InputExt]`, are put in `[Engine.Input]`, the one section of
  them the engine reads, and taken out of the other.
- **The paths**: `SavePath` and `CachePath` the profile's.
- **The master server**: GameSpy's closed one
  (`[DeusEx.MenuScreenJoinGame] MasterServerAddress=master0.gamespy.com`)
  given 333networks', `master.333networks.com`.
- **The saves and the shots**, copied: every folder of the game's save
  folder but `Current` and a linked one (that folder its `SavePath` in any
  case, as the engine finds it), and the shots (`System/Shot*.bmp`). The
  saves counted are those of them the Saves page lists.
  - A save folder or a shot the profile's folders hold already -- a data
    folder an earlier profile of the id left, its config folder removed to
    start afresh -- is the profile's own and is kept as it is: the game's of
    that name is not copied into or over it. The first run says how many
    were kept.
  - Each save folder and shot is copied under a temporary name, `.dxl-copy-`
    before its own, which neither the Saves page nor the engine lists, and
    renamed to its own once whole. One an import cut short left is taken
    away as the next begins.
  - The copy is synced once, for its file system's whole (`syncfs`), before
    `profile.ini` is written.
- **Not read**: `main`'s launcher's files in `System` (its `DeusEx`,
  `run-game.sh`, `Running.ini`).

### Making the profile

Your profile says how large the copy is. Make the profile runs the import in
a worker of the window's, the window live meanwhile, into a profile of the
worker's own that becomes the session's once it is done:

- the page says "Copying saves: n of m files" and the megabytes;
- Cancel stops the copy and takes away what it made;
- closing the window does too, and waits for the worker.

`dxl-cli` makes it at once. `dxl-cli --dry-run --game=<dir>` says what it
would make, before anything is made.

An import that fails, or a `profile.ini` that cannot be written, takes away
what it made and nothing else:

- the folders it created, the saves and shots it copied, an ini it wrote,
  one that was there before put back as it was;
- not a link of the player's own among them -- a save folder linked to
  another drive, an ini linked into a folder of dotfiles: it stays, the file
  written through it alone taken away.

Its message says why (`No space left on device`).

### Another install for a profile

On a profile that has an install, `--game=<dir>` points it at that install
from then on. Two buttons do the same:

- Settings' Launcher page's The game's folder;
- Home's The game's folder..., when the install is not there to play.

Each opens The game: the one chosen is the profile's install from then on,
and the launcher goes back to the page it came from.

A profile opens on The game by itself in two cases:

- its install is not there to play (moved or deleted);
- `launcher.ini`, which alone keeps its install's folder, has it no more
  (deleted, or the profiles copied without it): the page says so, to choose
  the game again.

A mod's profile goes with the game chosen:

- A mod that was in the game's folder the profile had, and is not there now,
  is found at the same place in the one chosen, as Home's The mod's
  folder... points it ([Mods](#mods)), and its paths into the old folder are
  given the new.
- A mod that is elsewhere and runs from its own `System` has its paths into
  the old folder given the new too.

## Profiles

Each profile is one way to play: its own settings, keys, controller, saves
and screenshots, and its install, and a mod's profile its mod.

Profiles, from Home (`src/screens/profiles.c`), lists each with its game (a
mod's profile's, its mod on it), its saves and its last run, the one in use
marked. It lists 32 at most: the first by id, and the one in use always
among them. Its buttons act on the one chosen, the row last focused:

- **Use this one**, or the row chosen: the profile played from now on,
  `launcher.ini`'s `Profile` (`dxl_run_use_profile`, `src/app/run.c`: the
  run's inis, `Running.ini` and last run its own).
- **New profile...**: The game, then Your profile, as the first run makes
  one, its folders named after its name (`Deus Ex 2`, `deus-ex-2`). Back out
  of them leaves the one in use as it was. Made, it is the one in use.
- **Mods...**: [the mods](#mods), each played with a profile of its own.
- **Duplicate**: a new profile with the chosen one's settings, keys and
  controller -- `profile.ini`, the inis with its own `SavePath` and
  `CachePath`, the engine folder's `Settings.json` and a class's config
  files -- and none of its saves, shots or logs (`dxl_profile_copy`). One
  that fails half-way takes away what it made.
- **Name**, under the list: the chosen one's, edited in place.
- **Delete...**: the chosen one's four folders deleted for good, once asked,
  its settings last (`src/platform/posix/delete.c`): a handheld has no trash
  to put them back from. A folder that cannot all go stops it: the profile
  and what is left of it are kept, and the page says so. Never the one in
  use.

## Mods

A mod is a folder of its own with a `System` folder of its packages
(`src/core/mods.c`). It is played through a profile of its own, whose paths
name the mod's folders before the game's, by their absolute paths.

- Nothing of it is copied but its saves, and nothing is written to it or to
  the game's folder.
- A mod is known by the folder it is found by, a link's kept, and is named
  after it.
- Its text and the objects its `.int` files register come from its folders
  too, with an engine whose `--version` has `int-paths`
  ([DXEngine's mods](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/NATIVES.md#mods)):
  the original reads them from `System` alone, where a mod's had to be put.

### The Mods page

Mods, from Profiles (`src/screens/mods.c`), lists those it finds, each with
where it is, whose settings it starts from and the profiles that play it:

- each folder of the game's folder that is one;
- each of the launcher's mods folder, `$XDG_DATA_HOME/dxlauncher/mods`;
- the profiles' mods.

A folder with no `System` of its own, or no packages in it, is no mod, nor
is a copy of the game (its `System/DeusEx.exe`).

Its buttons:

- **Use its profile**, or the row of a mod that has one: that profile played
  from now on, as Profiles uses one.
- **Make its profile...**, or the row of a mod that has none: Your profile,
  as a new profile's, on the game the profile in use plays, named after the
  mod. Back leaves the one in use as it was. Made, it is the one in use.
- **Browse...**: a mod's folder anywhere else, listed while the launcher
  runs, and by its profile from then on. Its `System` folder shown instead
  is taken for the mod's.

### A mod with native code

A mod with native code of its own does not play
([DXEngine's mods](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/NATIVES.md#mods)),
and no rule by its files' names tells it from one that does: the engine
tells.

With an engine whose `--version` has `audit-natives`, Mods asks it of each
mod it lists whose answer it does not have yet, one at a time, in the
window's worker:

- **What it runs**: `--audit-natives=<the mod's System>`, `--ini=` the paths
  a profile of the mod would have, and the game's folder
  ([DXEngine's options](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/ENGINE.md#running-it)),
  in 30 seconds at most, the engine stopped as the window goes.
- **Where the paths are**: written in the launcher's cache, in its `audit`
  folder, so that a mod of several folders, GMDX's `HDTP` beside it, has its
  packages' imports found.
- **A mod that does not play**: one whose packages declare natives the
  engine lacks, where a script of the mod's can reach them. The count is the
  engine's: one in a package that only the mod's own DLLs would load is not
  counted.
- **What is said of it**: first, in red, "does not play: native code of its
  own", how many functions and the first three named. It is made no profile:
  its Make its profile... is off, and its row says why.
- **While it is asked**: a mod's Make its profile... waits for its answer.
- **How long an answer lasts**: each is kept by the mod's folder while the
  launcher runs, for that engine and game. Another engine or game asks
  again.
- **No answer**: an engine without the feature, or one that fails, runs out
  of time or answers in part, marks nothing.

A profile made of such a mod before still plays it, and Recovery says why it
stopped.

### A mod's profile

A mod's profile is made as the first run makes one
(`dxl_profile_import_mod`, `src/core/profile.c`), but:

- **`DeusEx.ini`**: the mod's own, when it has one, else the game's. The
  mod's own is a `System` ini with `[Core.System] Paths`, in its `System`,
  else in a `System` folder of one of its folders (GMDX's `GMDXv9\System`,
  which its shortcut's `INI=` names). Of several, the first of:
  1. the one named after its folder (or the folder a link of it is to);
  2. one with its own `<name>User.ini` beside it;
  3. any but `Default.ini`;
  4. `Default.ini`.
- **Its paths**: the mod's folders first, by their absolute paths, then the
  others as they are. A path is the mod's when:
  - it comes to a folder of the mod's, a relative one as the engine resolves
    it against the game's `System`, in any case; or
  - it is `..\<the mod's name>\<rest>`, the mod's ini's path for it in the
    game's folder, where it is not, and the mod has the rest; or
  - the mod laid out in its folder as its installer lays it over the game
    (The Zodiac's `ZodiacMaps`, GMDX's `HDTP` and `System`), it is
    `..\<folder>\<rest>` and the mod has that folder: its own copy, the
    game's after it where the game has one.

  When no path names a folder of the mod's by its place or its name, the
  first two of these, the mod's `System`, `Maps`, `Textures`, `Sounds` and
  `Music` that no path gave come after those the third gave. A path whose
  last part is no pattern (`*` or `?` in it) is kept as it is.
- **A mod that runs from its own `System`**, its own `Core.dll` there
  (Transcended's `Mods\Transcended`):
  - its ini's relative paths are taken from that `System`, as its own
    launcher starting there takes them: by their absolute paths where the
    folder is there, and one that climbs out of the mod's folder to none as
    the game's folder of its last names (Transcended's `..\..\..\System`,
    the mod anywhere);
  - the engine is given `--system` naming it, which takes the mod's config
    files and text from there too
    ([DXEngine's options](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/ENGINE.md#running-it)).
- **`User.ini`**: the mod's own, beside its settings (`<name>User.ini`; a
  launcher's `<name>Default.ini`'s `<name>User.ini`, else
  `<name>DefUser.ini`; `User.ini` beside a `DeusEx.ini`, else
  `DefUser.ini`), else the game's.
- **The saves**: those of the mod's own save folder, its ini's `SavePath`
  (from its own `System` for a mod that runs from one) when that is a folder
  in the mod's other than its `System`. None of the game's, and no shots.
- **`profile.ini`'s `Mod`**: the mod's folder. A profile whose mod is not
  there says so on Home and Profiles, and does not play.

### A mod that moved

Home's **The mod's folder...**, on a game that is there, shows the
launcher's browser, from the nearest folder there is of the one the mod had.
The folder chosen, checked as Mods checks a mod (its `System` folder taken
for it), is the profile's mod from then on (`dxl_run_set_mod`,
`src/app/run.c`):

- its `DeusEx.ini`'s paths under the folder it had are given the new one, in
  their places, and the mod's paths made again as at the profile's making;
- `DeusEx.ini` is written first, `profile.ini`'s `Mod` last;
- its saves and settings are left as they are.

A folder of another name than the one the mod had is asked about first,
"Another mod?": the settings and the saves being the old one's, saves made
with one mod may not load with another.

### HX's co-op

HX's co-op is the one mod with native code that plays: DXEngine carries what
its `HX.dll` does.

- **Its folder** is made a profile on Mods as any mod is, its natives all
  the engine's. It is its `System` as its build ships, with HXFix's
  `HXFix.u` and `HXFix.int` beside its packages, and `HXDefault.ini`
  registering HXFix as HXFix's installer leaves it (`EditPackages` and
  `ServerPackages` after HX's, `HXFix.HXFixUdpServerQuery` for HX's query).
- **Its host** plays the map with `?Listen?Game=HXFix.HXFixGameInfo`, as
  HXFix's "Host Co-op" starts `HX.exe`: the profile's next run's words, or
  the original's command line.
- **Its friends** join it from Multiplayer by its address, their game sent
  HXFix by the host as a server package.

Proven by a host of DXEngine and a client of DXEngine, each from its own
profile, on Liberty Island: the client joined as HXFix's player, HXFix in
the host's package list.

## Saves and screenshots

A profile's saves are its `Save` folder's, the engine's `SavePath`: each
`SaveNNNN` under the engine's own name for slot NNNN, and `QuickSave`, the
quick save, slot -1 (`src/core/saves.c`).

- A folder and its `SaveInfo.dxs` are found in any letter case, as the
  engine finds them: a copy of the game recased by its unpacker has
  `save0003` and `saveinfo.dxs`.
- Each is read from its `SaveInfo.dxs`, the game's `DeusExSaveInfo`
  (`src/core/upkg_assets.c`): what it says, where and when it was made, how
  long the game had been played, its snapshot.
- They are listed the newest first, one whose info does not read last.

What the window does with them:

- **Continue**, Home's first button where there is a save: the game started
  on the newest, which Home names, its snapshot under the profile's panel.
  Play is the game's own start.
- **Saves**, from Home: each save, the one chosen beside the list with its
  snapshot (the game's 160 x 120 of its picture), when it was made, how long
  it had been played, its map and folder. Load, or Enter or a click on its
  row, starts the game on it. Delete... deletes its folder for good, once
  asked.
- **Screenshots**, from Home: the profile's `Screenshots` folder's pictures,
  the engine's `ShotNNNN.bmp` and those the import copied, BMPs and PNGs,
  newest first (`src/core/shotlist.c`).
  - They are a gallery of thumbnails read off the window's thread
    (`src/ui/thumbs.c`). Their textures are held to 64 MB: those of tiles
    scrolled past are let go of the least lately seen first, and read again
    when they come back.
  - The one chosen is beside the gallery, with when it was taken and its
    size.
  - Show, or Enter or a click on one, shows it whole, Previous and Next
    stepping through them. Delete... deletes it for good, once asked.

The game starts on a save by the engine's start URL, `?loadgame=N` in
`--url`, which only an engine whose `--version` names `loadgame-url` takes
([the start URL](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/NATIVES.md#the-command-line)).
With an older one there is no Continue, and Load is off, saying why.

A run started on a save that the engine stopped with an error before its
first map opens Recovery saying the save did not load, its fix Saves.... A
crash, or an error Recovery knows, has its own advice.

## Multiplayer

Multiplayer, from Home (`src/screens/servers.c`), lists the game's servers
in one list, as the game's own Join LAN and Join Internet screens ask for
them, in a worker of the window's (`src/app/browser.c`).

### Where the servers come from

1. **The local network** first, as `DeusEx.DeusExLocalLink` asks it:
   - `REPORTQUERY` goes to the ten ports from `DeusEx.ini`'s
     `[DeusEx.DeusExLocalLink] ServerBeaconPort` (8777 when none), at
     255.255.255.255 and each broadcast address of the machine's interfaces.
   - A beacon's answer that begins with its `BeaconProduct` (`DeusEx`) and a
     space names its server's query port, and the server is listed as LAN.
   - The beacons are given a second at least, and what they answer is read
     however long the master takes.
2. **The profile's master server** meanwhile, on a thread of its own, as the
   game's Join Internet asks it:
   - Its address is `DeusEx.ini`'s
     `[DeusEx.MenuScreenJoinGame] MasterServerAddress` (333networks', which
     the import writes), resolved whole.
   - It is asked over TCP at its `MasterServerTCPPort` (28900, the class's,
     where it holds no number).
   - Its challenge is answered as `IpDrv.dll`'s `Validate` answers it,
     GameSpy's RC4 keyed by six spaces for Deus Ex, and its list asked for
     ([the master server](https://github.com/JuggyMcNutty/dx-reverse-info/blob/main/ipdrv-dll.md#the-master-server)).
   - An entry of its list that is not a dotted address and a port is no
     server.
3. **The profile's favourites**, `profile.ini`'s `Favourites`, asked whether
   the master lists them or not. Each is `address:port`, the game's port,
   asked at the next one, or `address:port:query` where its query port, as
   it answered, is another: the game's `UdpServerQuery` takes the next free
   one, a second server's on one host past the first's.

### How a server is asked

Each server is asked for its `\status\` over UDP as it is listed:

| Server | Asked |
|---|---|
| a favourite at an address | at once |
| a favourite by a host name | once a thread of its own has looked it up, the names one after another |
| a beacon's server | at the beacon's answer |
| the master's | as its list comes |

256 are asked at most, room kept among them for the favourites' names still
looked up.

Each answer is the game's: a packet each for its basic, info and rules and
one for each player, in whatever order they come (`src/core/gamespy.c`).

- One not whole a second after its asking -- a packet lost, or all of them
  -- is asked again, its answer begun again, three times at most, and given
  up two seconds after the last.
- The later ask's answer is known by its id, which the server counts from 1
  to 100 and begins again.

Refresh asks them all again.

### The list and the server chosen

Each server shows as it answers:

- its name, or its address where it gives none;
- its map, game and players;
- its ping, the time to its first packet;
- LAN for one of the local network's.

A server's text has its control characters each a `?`, as `dxl-cli` shows
it. Once all have answered, they are in the order of the sort chosen: ping,
players or the name shown. The filter shows them all, those with players,
those not full, those with no password, the favourites, or those on this
network.

Beside the one chosen:

- its address, on this network for a LAN server, map, game, players and each
  player's frags and ping, a version not the game's 1100 said;
- Join, with the password typed for it in its field when it asks for one;
- a favourite or not.

One the filter hides is still the one chosen, shown again with it.

An address the list does not have, typed, `host` or `host:port` (7790 when
none), is joined by Enter or Join it; a Tab or a click away keeps it.

### Joining a server

A server joined is the game's start. Its `--url` is made of:

| Part | When |
|---|---|
| the server's `host:port` | always |
| `?lan` after it | for one of the local network's, as the game's Join LAN screen adds it (the client's LAN speed) |
| `?password=` after that | when it asks for one |

- A host with no dot (`localhost`, a machine's name) is looked up first and
  given as its address: the engine's URL takes such a name for a protocol,
  as the original's does. One not found plays no game, the run's error
  saying so.
- The launcher's log and the last run keep where it went, not the password.

### A link to a server

A `deusex://host:port` link on the command line opens Multiplayer asking
whether to join its server:

| When it comes | What is done |
|---|---|
| with `--play`, with no window, or after another screen's Play that chose no other start | it is joined |
| by a second start, the window up | the start hands it on, and the window asks, once nothing is half done there: a dialog, a text being edited or a key being taken, the game's folder or a profile being chosen |
| while the game plays | the game comes to the front, and joins the link's server only where it is on a server already, a player going from one server to another; a single-player game stays as it is, the link in `launcher.log` |

- While the game plays, a link never travels unasked. An engine whose
  `--version` lacks `open-link` cannot tell, and joins none.
- What begins `deusex:` and is no such link -- no host, a host that is not a
  name or an address, a port that is not a number from 1 to 65535 -- is
  passed over, with a message. It is never a word of the original's command
  line, whose `INI=` and `USERINI=` it could carry, nor handed to a game
  that plays.

## One start

One start of the launcher, from its command line to the game's end, goes in
this order (`src/app/run.h`):

1. **A second start** hands its command line to the launcher that runs and
   ends, unless the line holds one of the original's four bypass words
   (`Server`, `NewWindow`, `changevideo`, `TestRenDev`)
   ([a second start](#a-second-start)).
2. **The profile**, made by the first run if there is none; pointed at
   another install, on The game, if its own is not there to play.
3. **The decision**, the original's (`src/core/policy.c`): Recovery after
   `-safe`, or after a run whose `Running.ini` survived; Graphics after
   `-changevideo`; else Home.
   - The original's first-time renderer page has no screen of its own here:
     the first run is the launcher's.
   - `--play` and `DXL_NO_HOME=1` skip Home, not the others. So does a
     window that does not open, Home being only a way to play: the game is
     played as `--play` plays it, and why the window did not open is in
     `launcher.log`.
   - The first run, The game for a profile whose install is gone, Recovery
     and Graphics are never skipped so: each must be seen before anything
     plays.
4. **Before the game**, after the screens, as the original does it: the inis
   saved, `FirstRun` raised to 1100 (one above it kept, but under
   `-firstrun`, which writes 1100), `Running.ini` made; and any key of the
   engine's sections they lack written.
5. **The engine** asked what it can do (`--version`), and started. Or
   refused, saying why:
   - not there;
   - one this system cannot start, a glibc newer than its own or a library
     it lacks: the loader's words, which the launcher keeps, past a notice
     that it ignored a preload, as Steam's 32-bit overlay is in every 64-bit
     program;
   - one that gives no answer in 5 s;
   - no DXEngine;
   - one without `userdir`.
6. **The end**: the inis read again, as the engine left them.
   - A clean end (exit 0, with the engine's "ready" seen) takes
     `Running.ini` away and runs at once a `RELAUNCH` the engine passed on,
     as the original's relaunched `DeusEx.exe` does.
   - A `RELAUNCH` is decided again in this process but for Home, on its
     words alone: `-server` a dedicated server, `-changevideo` Graphics. An
     `INI=` or `USERINI=` of the line before is gone with that line's words,
     and the profile's inis are read and written.
   - With no `RELAUNCH`, Home again when `[Launcher] ReturnAfterPlaying` is
     on.
   - One that is not clean leaves `Running.ini`, and says how the run ended.

### A second start

Every launcher of a home marks itself running for its whole run: a lock each
holds on a file in the user's runtime folder named after its config folder,
as the original's every instance keeps its `DeusExIsRunning` mutex. A start
so finds one started beside another live after that one has ended, its
`Running.ini` no crash.

**Who takes the line.** The line is a socket file beside the lock, each
client's own (`src/platform/posix/instance.c`), as the original marks every
client's log window `IsBrowser`. It goes to the newest, as the original's to
the log window it finds first:

- One started beside another by a bypass word takes a later start's line,
  and still does once the other has ended.
- One the game relaunches takes a channel anew, the newest, as the
  original's relaunched copy is a new instance.
- One playing a dedicated server (`-server`, started so or relaunched to it
  by the game) takes none, as the original's server, whose log window is
  never `IsBrowser`. A second start so plays beside it and takes the line,
  as the original's client, and a third start hands its command line to that
  one.

**A game whose launcher is gone.** The game, an engine whose `--version` has
`launcher-mark`, keeps its launcher's mark for its whole run, as the
original's mutex is the game's process's. A launcher killed alone while its
game plays so leaves the mark held.

A start that then finds a client's game playing and no launcher to take its
line -- a window's, `--play`'s, a link's, `dxl-cli`'s -- opens no Recovery
and starts no second game: it says the game is still running and to quit it
first, and exits 5.

### Options and exit codes

The launcher's own options start with `--` (`--game=`, `--profile=`,
`--play`). Every other word is the original's command line, the player's,
which reaches the engine whole in `--cmdline`.

| Exit code | For |
|---|---|
| the game's own status | a game that ran |
| 1 | a stop at a screen |
| 2 | an option it does not know |
| 3 | a screen other than Home that is due with no window (`dxl-cli`'s, or a window that does not open) |
| 4 | no install or engine to play |
| 5 | a game still playing with no launcher to take the line |

A start that stops short says why on stderr and in `launcher.log`.
`deusex-launcher` asks SDL for a message box of the system's too, with why
its window did not open where it did not.

The package's SDL3 has none to show, its one video driver being the
firmware's SDL2
([how](../ports/portmaster/README.md#the-window-and-the-pads)):
`launcher.log` then says `no message box:` and why.

## The window

`deusex-launcher`'s window (`src/screens/`) opens only when a screen is due:
a start that plays at once opens none. It closes before the game starts, its
renderer and SDL's gamepads with it, so the game has the pads to itself. A
screen after the game, Recovery, opens it again.

### Its pages

| Page | What it has |
|---|---|
| Home | the profile's game and state, and the way to every other page (below) |
| Welcome, The game, Your profile | [the first run](#the-first-run) |
| Settings | [the settings](#settings), a tab a page |
| Profiles | [the profiles](#profiles): use one, a new one, the mods, a copy, a name, delete one |
| Mods | [the mods](#mods): one's profile used or made, another's folder shown |
| Saves | [the saves](#saves-and-screenshots): one loaded, one deleted |
| Screenshots | [the shots](#saves-and-screenshots), a gallery: one shown whole, one deleted |
| Multiplayer | [the servers](#multiplayer): the local network's, the master's and the favourites, sorted and filtered; one joined, with its password; a favourite or not; an address joined |
| Recovery | how the last run ended, and what to do about it ([Recovery](#recovery)) |
| The log | the last run's output, the run's before it, or the engine's own log, scrolled by the keys, the wheel or a pad |
| About | the launcher's version, the engine's and its features, the four folders, the libraries and fonts |

Home has:

- its buttons: Continue, Play, Multiplayer, Saves, Screenshots, Settings,
  Profiles, About, Quit;
- the profile's game, its build, a mod's profile's mod, the engine, its
  saves, its latest save and its snapshot, its last run;
- when the game, a mod's profile's mod or the engine is not there to play:
  The game's folder..., The mod's folder... or The engine... first, and why
  under it.

Graphics (`-changevideo`, and an engine's `RELAUNCH` with it) opens Settings
on its Graphics tab, whose Done is Play: off, the reason beside it, with an
engine whose `--version` refuses it. Left for Home, the next Settings is
Home's, its Done back to Home.

### Its look

The window is our own drawing on SDL3's renderer (`src/ui/`), wearing the
game's: steel panels with cut corners and lit edges, title bars in the
theme's colour, and round what has the focus the four corner brackets the
game puts round what can be used.

- **Its colours** are the player's menu theme's, as the game takes it:
  `User.ini`'s `[DeusEx.DeusExPlayer] MenuThemeName`, else Grey. They are
  the install's colours of it, from `DeusEx.u`'s `ColorThemeMenu_*`
  (`src/core/theme_colors.c`), and the default theme's, the kit's own, until
  there is an install (`src/ui/theme.c`).
- **Home wears the game's art**, read from the install at run time and never
  kept, tinted by the theme and added to what is under it, as the game draws
  it (`src/ui/art.c`):
  - its logo's "Deus Ex": `Help/Logo.bmp`, without the makers' logos or, on
    Steam's, the Game of the Year banner under the name;
  - its main menu's buttons: `DeusExUI.u`'s `MenuMainButton*` and
    `MenuMainLight_*`.

  Ours stand in for what the install lacks.
- **The game's packages** are read by our own code from their format
  (`src/core/upkg.c`).

### Its type

The window's type is in `data/fonts` (`THIRD-PARTY.md` says whose):

| Font | Holds |
|---|---|
| Barlow Semi Condensed and Share Tech Mono | Latin alone |
| Noto Sans, for what they lack, at each one's size (`src/ui/text.c`) | Cyrillic and Greek |

CJK, Arabic, emoji and the other scripts are in none of them, and draw as a
box: a font for each would add tens of megabytes. Where Noto Sans is missing
from the app the window opens all the same, Cyrillic and Greek boxes too, as
`launcher.log` says.

### Its size

The window is laid out in dp, which the display's scale makes pixels, so it
is as sharp at any size: for 1280 x 720 dp.

### The big screen

The big screen is the handhelds' only one (`src/screens/window.c`):

- **The window** is the panel's, full screen: on the Smart Pro its 1280 x
  720.
- **Its layout** is 1280 x 720 dp an eighth larger: the screen 640 dp tall,
  and no narrower than 960 dp.
- **The hints** are the pad's from the first frame, the handheld's own pad
  being the way in.
- There is no setting for it, no F11, and nothing offers it.

### Controls

| To | Keyboard | Mouse | Pad |
|---|---|---|---|
| move | the arrows or WASD; Tab and Shift-Tab step through | the pointer focuses what it moves onto | the d-pad or the left stick |
| scroll a list | Page Up and Page Down move a page along the list the focus is in | the wheel scrolls a list; a list's scroll bar drags by its thumb or pages by its track | |
| choose | Enter or Space | a click | its confirm button |
| go back | Esc or Backspace | the back button | its back button |
| change tabs | Ctrl-Tab and Ctrl-Shift-Tab | | its shoulders |
| play | F5 | | Start, on `-changevideo`'s Graphics too |

- **The pointer** does not focus what the window, coming up or changing
  size, puts under it. It hides while a pad is used.
- **A pad's direction held** moves again 350 ms after the frame that took it
  and then every 90. While one pad holds, another's presses move once, and
  its stick and its letting go end nothing.
- **A pad's confirm and back buttons** are south and east, or on a Nintendo
  pad, whose A is east, east and south.
- **A view that scrolls** (the log) takes up and down until its end, as a
  list does, the move off it going on.
- **The foot of each page** shows what to press on the device last used:
  keycaps, or the pad's own buttons as SDL names them, drawn as shapes of
  our own, no maker's logo. A hint clicked does what its key does.

### Text fields

Text (a text row, a profile's name) is edited in place as a desktop's fields
are (`src/ui/controls.c`):

- **The mouse**: a click puts the caret where it is, a drag or a Shift-click
  selects, a double click takes a word and a triple all.
- **The keys**: Shift with the arrows, Home and End selects, Ctrl moves and
  erases by words, Ctrl+A, C, X and V work the clipboard.
- **Beginning an edit**: a field with the focus takes typing at once, what
  is typed in its place -- W, A, S and D too -- and Backspace begins its
  edit. Enter begins it with the caret at the end.
- **Ending it**: Enter keeps the edit, Esc puts it back, Tab, Up and Down
  keep it and move on, a click elsewhere keeps it.
- While it is edited the pointer takes no focus and nothing scrolls.
- **An input method's composition**, where SDL leaves it to the window
  (Wayland's text-input-v3), is drawn at the caret, underlined, till it is
  committed as typed text or cancelled. One begun on a field with the focus
  begins its edit as typing does. Elsewhere the input method draws its own;
  its window and its candidates sit by the caret (`SDL_SetTextInputArea`).
- **A pad**'s confirm opens the on-screen keyboard (`src/ui/osk.c`).

### Sound

The window plays the game's own sound (`src/ui/audio.c`), at the launcher's
own volumes:

| What | From | Its volume, on Settings' Audio page |
|---|---|---|
| the game's title music, played from its first order and looped by libxmp, fading as the game starts | `Music/Title_Music.umx`'s module | The launcher's music (`launcher.ini`'s `MusicVolume`, 0.5) |
| the game's six menu sounds, for the focus moving, a choice, play, back, a value stepped and a dialog | `DeusExSounds.u`'s `Menu_*` | The launcher's sounds (`SoundVolume`, 0.7) |

With no sound output, none.

### Text that types itself in

A page's title, the help lines, a dialog's words and Recovery's advice type
themselves in, as the game's menus' text does, at 220 characters a second.
Enter, Space, Esc, the play key, Start or a click shows it whole, as each
does what it does; reduced motion turns it off.

### While it is up

- **Idle, it costs next to nothing**: it waits on its events and draws only
  while something moves or a picture is being read, VSync-paced. The title
  music, while it plays, is mixed on SDL's audio thread.
- **A second start** while it is up hands it its command line and raises it.
- **A pad connected or lost** is a note in its corner.

## Settings

Settings' tabs are its pages: Display, Graphics, Audio, Keyboard & mouse,
Controller ([the controller](#the-controller)), Gameplay & HUD, Multiplayer,
Launcher. A page's advanced rows come after its others.

Each row is the registry's (`src/core/settings_table.c`): what it is, its
help, and the places it is kept, each with the codec its reader takes
(`src/core/settings.c`).

### Where a setting is kept

- **`DeusEx.ini`**:
  - the engine's sections, `[Engine.DXEngineClient]`, `DXEngineAudioDevice`,
    `DXEngineRenderDevice`: brightness, decals, moving lights, flashes,
    detail textures, fog, the volumes and the mixer, and full screen, which
    every run sets;
  - `[DeusEx.MenuScreenJoinGame] MasterServerAddress` and
    `MasterServerTCPPort`: the Master server row's address and its port
    after a colon;
  - `[Engine.Player] ConfiguredInternetSpeed`: Multiplayer's Connection, the
    game's Player Setup's DSL or better (20,000) and a local network's
    100,000. The game's stock 2,600, its Modem, is shown as it is, with any
    other rate set by hand. DXEngine plays 2,600 as 20,000
    ([its multiplayer](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/NATIVES.md#multiplayer)).
- **`User.ini`**:
  - `[Engine.PlayerPawn]`: the field of view, the mouse;
  - `[DeusEx.DeusExPlayer]`: the gameplay and HUD rows and the colour
    themes;
  - `[DefaultPlayer] Name`;
  - `[Engine.Input]`: the keys, the controller's buttons.
- **The engine folder's `Settings.json`**:
  - the renderer, anti-aliasing, lighting, the brightness curve, contrast,
    colour and gamma, vertical sync, the render scale, the performance
    figures shown over the game (the engine's STAT panels: its frame rate,
    its frame times, everything), bloom, HDR, the textures' LOD bias,
    screenshots with the brightness;
  - the controller's dead zone, speeds, inverted looking and whether the
    game reads it.
- **`launcher.ini`, `profile.ini`**:
  - the launcher's own: the engine, reduced motion, Home after playing, its
    renderer, its volumes;
  - the profile's game, the engine's extra words.

Every run is full screen, whatever the profile's `DeusEx.ini` says
(`src/app/run.c`): the device shows a window only in its corner.

The changes are in the open files at once, and written as Settings is left,
by Done or otherwise. The launcher's volumes and reduced motion apply at
once, its renderer from the window's next opening.

### As the engine reads them

- **Which sections**: the engine reads its own sections once
  `[Engine.DXEngineAudioDevice]` has a key, else the retail ones
  (`[WinDrv.WindowsClient]`, `[Galaxy.GalaxyAudioSubsystem]`, the render
  device's), taking its built-in default for a key missing there. A row
  reads the same way, and is written to both, so the two agree.
- **A value its converters cannot read**: the engine takes its built-in
  default for it, stopping nothing. To a row such text is no value either,
  so it shows that default.
  - For a bool, that is any text but `True` or `1` and `False` or `0`, `Yes`
    and `No` among it, as the classes' import in `User.ini` reads them.
  - For a rate, any but Galaxy's seven names, `8000Hz` to `48000Hz`.
- **A float** is read from any text, 0 where it holds no number, as the
  engine and the classes' import read it.
- **The launcher's own files** take a `Yes` or a `No` too, and a float only
  from a number.
- **Writing**: a value is written as the engine writes it (`True`,
  `0.600000`, `153`, `44100Hz`), and only as the player changes it. One
  outside a slider's range, as the game's console or a hand sets it, shows
  at the slider's end and stays as it is until the slider is moved.
- **Missing keys**: before the page opens and before each run, each key of
  the engine's sections that is missing is written, so the engine reads what
  the page shows (`src/core/engine_sections.c`).
  - It is written from the retail value where there is one, read as the
    engine reads it, else the engine's default.
  - The original's config the engine keeps and has no use for (the client's
    `MipFactor`, D3DDrv's options) is among them.
- **A row's default** is what is taken with no value kept: the engine's own,
  the class's for `User.ini`'s keys, the defaults file's for `Settings.json`
  but its renderer ([the Graphics page](#the-graphics-page)).

### Back to the defaults

Back to the defaults gives a page what a new profile has:

- the install's `Default.ini` as the import makes it, and its `DefUser.ini`;
- `Settings.json`'s defaults file, with Software for the renderer where the
  probe finds no GPU driver, OpenGL ES where it finds no Vulkan or the
  display is drawn by KMSDRM, and the render scale 480 lines of the panel's,
  Graphics' and all the pages' waiting for the probe's answer;
- for a mod's profile, the mod's own ini and controls where it has them, as
  its import takes them;
- on Keyboard & mouse the keys too, on Controller its buttons.

Recovery's Defaults... does it for a page or for all.

### The Graphics page

**The presets**:

| Preset | What it is |
|---|---|
| As in 2000 | the game as its Direct3D renderer drew it: detail textures, and no multisampling or bloom |
| Enhanced | 4x multisampling, bloom, detail textures |
| Performance | less to draw, three quarters of the window's size |
| Custom | whenever the rows match none of them. A first run's engine defaults are among them on a panel taller than 480 lines; on one of 480 lines or fewer they are As in 2000 |

Detail textures, a preset's or the row's, are drawn only while the game's
own World Texture Detail is High, as the original's Render.dll hands them
over, which the row's help says.

**Renderer** offers the engine's renderers that run here
(`data/renderers.ini`):

| Renderer | What it needs |
|---|---|
| Vulkan and OpenGL ES 3.2, the TrimUI handhelds' two | the GPU's driver for it, which the probe finds |
| Software | nothing of the GPU: it draws on the CPU |

- **The probe**: `dxl-cli --probe --ini` finds the GPU's in a child process
  as the page needs them. A profile made where it finds none begins on
  Software. OpenGL ES is asked of EGL's default display, then of each DRM
  card's own (GBM), which a firmware that draws by KMSDRM alone has in its
  place; `DXL_PROBE_EGL=gbm` asks the cards alone.
- **Where Vulkan would not do**, a profile made where the probe finds OpenGL
  ES begins on that (`dxl_renderer_for_display`):
  - where it finds no Vulkan (muOS on the H700 handhelds has none);
  - where the firmware's SDL2 draws by KMSDRM (ArkOS, dArkOS, AmberELEC), on
    which the engine's Vulkan makes no surface on the R36H's Mali-G31.
- **A profile on Vulkan where it does not start** -- one made before, or
  where the probe gave no answer -- is drawn by the engine's OpenGL ES
  device in its place, and by the software renderer only where that does not
  start either
  ([which device draws](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/ENGINE.md#rendering)).
  - On the R36H that is the picture and the frame rate of a profile on
    OpenGL ES; the run, and how much longer its start is, are in the port's
    README ([verified](../ports/portmaster/README.md#verified)).
- **What is kept**: the row is `Settings.json`'s `Type`, written only as a
  renderer is chosen. Where none is, it shows the one the engine takes by
  `DeusEx.ini`'s `GameRenderDevice`: the software renderer for
  `SoftDrv.SoftwareRenderDevice`, else Vulkan.
- **A profile's renderer that does not run here** shows as it is, "(not on
  this machine)" after it.
- **With Software chosen**, the help of Anti-aliasing, Bloom, Bloom strength
  and the preset says that the software renderer draws neither multisampling
  nor bloom, which it leaves out
  ([the software device](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/NATIVES.md#the-software-device)).

### A GPU that multisamples badly

On a PowerVR, whose resolve turns partly covered pixels into speckle
(`dxl_gpu_msaa_broken`), anti-aliasing is Off:

- its row has Off alone, and its help line says why;
- Off is written for it by a preset or the defaults, and a preset is matched
  without it.

Before a game that would multisample, the launcher asks `dxl-cli --probe`,
once a run, and on such a GPU writes Off there, the file made from the
defaults file when there is none (`src/app/run.c`). A game would multisample
by the profile's `Settings.json` or, with none, by the engine's own 4x (a
profile made with no window).

### The Keyboard & mouse page

Keyboard & mouse has the game's key menu's actions, and the commands the
game's defaults bind besides (the pause menu, the belt's slots, the
augmentations' F-keys), two keys each from `User.ini`'s `[Engine.Input]`.

- **A slot** takes the next key, mouse button or wheel notch. Esc puts it
  back, as its Cancel hint clicked does; Delete takes the key away.
- **A key bound to another action** asks: that action instead, or both
  (`a|b`), the key then each one's.
- **The keys the game's own menu refuses**: Escape, F1 to F18, the digits,
  Tilde, PrintScrn and Pause, whose bindings it does not show. This page
  shows them, and takes all but Escape.

Keys are named as the engine's window names them, as the original does
(`src/core/keys.c`, DXWidgets' SDL2 window's KeyEventToInputKey):

| Key | Its name |
|---|---|
| a typing key | by the layout: AZERTY's, QWERTZ's, Dvorak's, Swedish's, ABNT's and JIS's own as Wine names them, and any other's by its US place |
| the keypad's digits and point | by Num Lock; with it off, the keys they move by (`Up`, `Insert`, 5 `Unknown0C`) |
| the ISO key | `JoyZ`, as the original names it |
| a shift, control or alt | `Shift`, `Ctrl` or `Alt`, the name of both sides, which the engine follows with its side's own (`LShift`) |

- `JoyZ` is the left trigger's axis's name too, so a Controller Layout
  chosen blanks a binding of it and its row reads Custom, and the defaults
  put back pass it over.
- A binding on a name that window never gives is marked.

### The Launcher page and the text rows

Launcher begins with the engine and the game's folder:

- **The engine**: its version, or what is wrong with it. Its choices are the
  launcher's own or another, in a folder shown by the launcher's browser,
  DXEngine in it, checked before it is taken. One that finds no
  `DXEngine.pk3` where the engine looks is said to.
- **The game's folder**: the profile's install, another chosen on The game.

A text row is edited as [the window's text](#text-fields) is. Your name
keeps what the game takes in a name, letters, digits and `[ ] ( )`, and is
`Player` when nothing of it is left.

### The next run's words

The next run's words are Launcher's advanced rows and Recovery's. They are
added to the original's command line of the run Play starts next, and of no
other:

| Words | What they ask |
|---|---|
| `-nosound` | no sound device |
| `-nohard` | the software renderer, full screen: not in the window the original's safe mode adds `-noddraw` for |
| `-nojoy` | the pad ignored |

`-defaultres` is not offered: its 640 x 480 is a size full screen here does
not take, the game covering the screen whatever size the ini names.

### How `Settings.json` is read

`Settings.json` is read as the engine reads it:

- A form feed among the blanks, a control byte in a string, a number as
  loose as `-.5` or `1e` and values nested 512 deep are read by both.
- A comma before a close, or anything after the document, makes it no JSON
  to either, the engine playing on its defaults.
- One neither can read is written anew the next time the launcher writes it,
  the old one kept beside it as `Settings.json.unreadable` and the
  launcher's log saying why.
- One the launcher cannot open or read whole (its rights, a disk's error) is
  never written over, a save of it failing with why.

Its numbers, and the inis', are read and written with a `.` for their point
whatever locale a library in the process sets. A number of 128 bytes or more
is the exception, under a locale whose point is not `.`
([LCORE.46](#known-defects)).

## The controller

The engine takes the first controller SDL has a mapping for, in the order
the system lists them as the game starts, on SDL3 and SDL2 alike. It reads
its buttons by where they are, whoever made it:

| `User.ini`'s key | The control |
|---|---|
| `Joy1` | the bottom face button |
| `Joy2` | the right |
| `Joy3` | the left |
| `Joy4` | the top |
| `Joy5` and `Joy6` | the shoulders |
| `Joy7` and `Joy8` | the middle two |
| `Joy9` and `Joy10` | the stick clicks |
| `Joy11` and `Joy12` | the triggers |
| `JoyPovUp` to `JoyPovRight` | the d-pad |

In the game's menus they have uses of their own
([the gamepad](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/ENGINE.md#running-on-our-devices)).

The Smart Pro's sticks do not click:

- no preset binds `Joy9` or `Joy10`, and the Controller page has no row for
  them;
- Modern and its swap put the laser sight on `Joy7`, the left middle button
  (`ToggleLaser`, the game's one way to turn it on), and keep the pause menu
  on `Joy8`, the right.

### The Controller page

Settings' Controller page (`src/screens/controller.c`) has the controller
shown on its left and its rows on its right.

**On its left**:

- **The model**: one of the controller's family, of our own shapes, no
  maker's -- an Xbox pad's, a PlayStation pad's, a Nintendo pad's, any
  other's (`src/ui/padmesh.c`). It is drawn in 3D in the theme's colour and
  live, a button held sinking and lit, a stick tilting, a trigger pulled
  (`src/ui/pad3d.c`). Dragged, or turned by the right stick, it turns.
- **Its lines**: a line from each control names what it does, the chosen
  row's lit; where a side's do not fit, the chosen one's alone.
- **Under it**, each stick and trigger as the engine takes it, through the
  dead zone, the curve and the look speeds (`src/core/padcurve.c`), so a
  change of those is seen before it is played.
- **With several controllers**, the one shown is chosen above the model. The
  line under it says how it is joined, its battery, whose mapping SDL has
  for it -- the launcher's, Steam's, SDL's own -- and whether the game takes
  it.
- **The one the game takes** is the first in the order the launcher met
  them. That order is the game's too, but for one plugged in again while the
  launcher is open: last here, it may be first for the game, the system
  giving it back its old place.

**On its right**, the rows:

- DXController ([below](#dxcontroller));
- Layout, a preset -- Modern, Modern with the sticks swapped, Original Deus
  Ex, the game's own -- or Custom once a button is changed by itself
  (`src/core/bindings.c`);
- Test the controller...;
- Find a button: the next button pressed or trigger pulled, then its row, as
  a click on the model's is;
- a row for each of the fourteen buttons, named as the controller's maker
  names it (the bottom face button A on an Xbox pad, Cross on a PlayStation
  pad, B on a Nintendo pad), whose choice is Keyboard & mouse's actions;
- the dead zone, the look speeds, inverted looking, the pointer's speed in
  the game's menus and, advanced, whether the game reads the controller at
  all, `Settings.json`'s `Gamepad`;
- Map this controller....

### Testing a controller

**Test the controller...** shows the controller's model larger. While it is
up every pad's input drives the model alone, none of the window:

- each control pressed is lit, and its line's label with it;
- the sticks do not turn the view;
- the triggers rumble the controller as far as they are pulled, each its own
  motor.

Its back button held a second ends it, as do Esc, Stop testing and the
controller going.

### Mapping a controller

**Map this controller...** learns a controller SDL has no mapping for, or
one it maps wrongly (`src/screens/padwizard.c`):

- **Its steps**: each of SDL's controls is asked for in turn -- the face
  buttons, the shoulders, the triggers, the middle buttons and the maker's,
  the stick clicks, the d-pad, each stick's two ways -- and pressed or
  moved, the model showing which.
- **Skip, Back and Cancel**: Skip for one the controller lacks, Back for a
  step again, and Cancel, by the keyboard or the mouse, or from the
  controller itself. From the controller, a face button it has given is held
  a second, a bar filling as it is held: the bottom one Skip, the left one
  Back, the right one Cancel. No step takes a control given.
  - On the Smart Pro, which has no keyboard or mouse, its sticks' clicks,
    which it lacks, are skipped so.
- **Its start**: it begins once the controller is let go of, at rest as SDL
  first read it, or as it has then been still a second. While it is up, the
  controller moves nothing of the window.

Its mapping, SDL's text for it (`src/core/padmap.c`), is given to SDL at
once and kept in `gamecontrollerdb.txt`, a line a controller, by its GUID.
The window loads that file as it opens its pads. Each line names the system
it was made on, SDL's name for it, as SDL reads a file's lines of its own
system alone. With nothing mapped, nothing is kept.

### The mappings the engine is given

- The value of `SDL_GAMECONTROLLERCONFIG` the launcher was started with, as
  Steam sets it, is SDL's but for its lines of a controller the launcher
  maps, which SDL would take over the launcher's.
- The engine is given that, then the file (`src/app/run.c`).
- Each mapping goes with a copy of it for an SDL2 before 2.26, whose GUIDs
  have no CRC of the pad's name: its GUID without the CRC, and a `crc:`
  field naming it, which a newer SDL reads, so that the copy maps the pad of
  that name alone.

## DXController

[DXController](https://github.com/dsgls/DXController) is a mod by dsgls (the
GNU GPL, version 3 or later) that gives the game full controller support: a
weapon and augmentation wheel, the pad in every menu, conversation and
in-world device, an on-screen keyboard
([`THIRD-PARTY.md`](../THIRD-PARTY.md#dxcontroller)).

It is the mod's scripts, `DXController.u`, and the game's `DeusEx.u` with
the mod's hooks in it, which DXEngine plays with its pad in a mode of the
mod's own.

### What ships

In the app's `data/dxcontroller/`:

| File | What it is |
|---|---|
| `DXController.u` | release v1.6.1 with gamepad navigation for the game's multiplayer screens, Port Ex Machina's fork's build ([v1.6.1-pem.1](https://github.com/JuggyMcNutty/DXController/releases/tag/v1.6.1-pem.1)) |
| `DeusEx-v1.6.1.dxlpatch` | the launcher's patch from the stock `DeusEx.u` to release v1.6.1's |
| `COPYING` | the GPL's text |
| `README` | what the folder is and where its source is |

- `DXController.u` is taken from the fork's release zip as the app is built
  (`cmake/dxcontroller.cmake`, the zip pinned by `cmake/deps.lock`). Its
  `DeusEx.u` is v1.6.1's, unchanged.
- The patch goes from the stock `DeusEx.u` of the GOG and Steam editions
  (5,386,972 bytes, SHA-1 `f32766c053ba1cc6ed408bcebe065470e4487574`) to
  release v1.6.1's (5,420,652 bytes, SHA-1
  `7158c266040dc2e98f3f460eba7d3508d7279d77`).
- No `DeusEx.u` ships.

### What is made on the player's machine

The changed `DeusEx.u` is made from the player's own stock one by the patch,
in `$XDG_DATA_HOME/dxlauncher/dxcontroller/<source>-<result>/`, each the
first 12 digits of its SHA-1, so that another stock file or patch has a
folder of its own.

A start makes it where it is missing or not the patch's result, its SHA-1
read each start: an app moved or updated, a game folder changed or the file
deleted mend themselves.

### The patch

The patch is read by `src/core/patch.c` and made by `tools/dxpatch.py`,
Python's standard library alone. It is:

- **a header**: `DXLPATCH`, its version 1, the source's size and SHA-1, the
  result's size and SHA-1, the numbers little-endian;
- **then operations** to the file's end, each a LEB128 number whose low two
  bits are its kind and the rest its length:

| Kind | What it does |
|---|---|
| 0 | adds that many bytes, which follow |
| 1 | copies that many from the source where the last copy ended plus the bytes added since |
| 2 | the same from a distance off that place, a second LEB128 number, zigzag-signed |

It applies only to a source of exactly that size and SHA-1, each operation
checked against both files before a byte is copied. The result is built in
memory and written only if its SHA-1 is the header's, whole or not at all
(`dxl_path_write_atomic`): a kill or a full disk leaves the old file or
none.

### The option

The option, `DXController` in `profile.ini`'s `[Profile]`, is the Controller
page's first row, on for a new profile. It can be on only:

- for a profile of the game itself, not a mod's (the mod is made for the
  game alone);
- with an engine whose `--version` names `dxcontroller-pad`;
- with the app's two files there;
- with the install's `DeusEx.u` the stock one the patch is for (a
  translation's or another mod's is not).

Where it cannot be, the row shows it off, held so, and its help line says
why.

While it is on, the page says that the game's own Settings, Controller holds
the pad's settings. It shows its row, the test and the mapping wizard alone,
the model naming each control's role under the mod: the layout, the buttons
and the tuning wait. A controller's mapping is still the launcher's
(`SDL_GAMECONTROLLERCONFIG`, [above](#the-mappings-the-engine-is-given)).

### A start with it on

A start with it on and able does this, in order (`src/core/dxcontroller.c`):

1. The changed `DeusEx.u` is made where it must be.
2. `profile.ini` keeps, in `[DXController.Undo]` and `[DXController.Input]`,
   the player's `[Engine.Engine]` `Console` and `Root` and the player's own
   bindings of the pad's keys, written before anything else.
3. The profile's `DeusEx.ini` gets, the paths and the console in that one
   file, written together:
   - the changed `DeusEx.u`'s folder and the app's `data/dxcontroller` first
     in `[Core.System]` `Paths` (the first package of a name found is the
     one loaded);
   - `Console=DXController.ControllerConsole` and
     `Root=DXController.ControllerRootWindow`.
4. `User.ini`'s `[Engine.Input]` gets the mod's own bindings, below.
5. Once the inis are saved, `Settings.json` gets `Gamepad.DXController`
   true, the engine's pad in the mod's mode. Inis that cannot be saved leave
   it in its own.

The mod's own bindings:

| Key | Bound to |
|---|---|
| `Joy1` | Jump |
| `Joy2` | ReloadWeapon |
| `Joy3` | ParseRightClick |
| `Joy4` | SwitchAmmo |
| `Joy7` | TogglePlayerMenuWindow |
| `Joy8` | ShowMainMenu |
| the d-pad | `ActivateBelt` 1 to 4 |
| `JoyX` and `JoyY` | moving, with no `Speed` |
| `JoyU` and `JoyV` | looking, with no `Speed` |
| the other pad keys | none: the mod's console takes them itself |

**Putting it back.** After the game, as the launcher starts, and at a start
with it off or unable, all of it is put back from what `profile.ini` kept,
then `Settings.json`, then `profile.ini` forgets it. A kill at any step
leaves a profile that starts, the next start mending it.

- A binding of one of the pad's keys that the game wrote while it was on is
  put back too, `launcher.log` naming the key, the binding dropped and the
  one put back.
- A `Console` or `Root` of the mod's with nothing kept is given the game's
  own back.

**A changed `DeusEx.u` that cannot be made** (the stock file changed under
it, no room) turns it off for that start, said in `launcher.log` and on the
Controller page, as `[Profile]` `DXControllerProblem` keeps it until a start
that makes it.

### The right stick of a new profile

The right stick of a new profile of the game begins at half the mod's own
speed: `StickScaleRight=0.200000` in its `DeusEx.ini`'s
`[DXController.ControllerSettings]`.

- **When it is written**: as the profile is made, by the first run's pages
  or with no window (`dxl-cli --import`), where the game's own ini names no
  number for it that the engine reads (`dxl_dxc_begin_stick`).
  `launcher.log` says so.
- **Why half**: a handheld's sticks are short and its frames few. The mod's
  is 0.4, at which the stick held at its end turns the view five and a half
  times round a second
  ([the pad](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/NATIVES.md#the-pad)),
  and DXEngine turns it half as fast at 0.2, measured (LPORT.42,
  [below](#known-defects)).
- **Where it is read and changed**: the engine's pad reads the key there in
  the mod's mode, and the game's Settings, Controller shows and changes it.
- **Other profiles**: one made before has the mod's, or the player's; a
  mod's profile, which plays without the mod, none.

### Sticks that do not click

On the Smart Pro the sticks do not click, so the two controls the mod gives
the stick clicks -- crouch, and dropping an item in the inventory -- have
none; the page's help line says so. A device with fewer sticks has them
under its shift ([below](#a-pad-with-fewer-sticks)).

### A pad with fewer sticks

Where the package's script says the device has one stick or none, a start
writes the mod's layout reshaped for it in place of the mod's own. The
script says it in `DXL_PAD_STICKS`, from PortMaster's `ANALOG_STICKS`: `0`
or `1`; unset or anything else, two.

**The left trigger is a shift**, which the engine reads from the profile's
`DeusEx.ini` (`[DXEngine.GamepadShift]`,
[the engine's section](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/ENGINE.md#the-pads-dxcontroller-mode)).
Under it:

| Control | Under the shift |
|---|---|
| the d-pad | `F13` to `F16` |
| A | the left stick's click (`Joy9`: crouch; in the inventory, change ammo) |
| B | the right stick's click (`Joy10`: in the inventory, drop) |
| X | `F17` |
| Y | `F18` |
| the shoulders | `F19` and `F20` |
| Start | `F22` |

While a shoulder holds one of the mod's wheels open, the d-pad picks its
slot.

**What moves and what looks**:

| Sticks | As it is | Under the shift |
|---|---|---|
| none | the d-pad moves forward and back and turns | the d-pad looks up and down and strafes |
| one | the stick moves, and the d-pad looks and turns | the d-pad chooses belt slots 1 to 4 |

**Both layouts**:

- bind `F17` `ToggleScope`, `F18` `ToggleLaser`, `F19` and `F20` `LeanLeft`
  and `LeanRight`, and `F22` `QuickSave`;
- ramp the d-pad's turn and look, so that a tap moves the view a little and
  a hold fast (the engine's `Ramp=`): the turn from a fifth of `Speed=180`
  to all of it over 0.5 s, some 25 to 125 degrees a second; the look from
  0.3 of `Speed=100` over 0.4 s;
- have the game's Toggle Crouch on while they play (`User.ini`'s
  `[DeusEx.DeusExPlayer]` `bToggleCrouch`), crouching taking the shift and A
  together.

**Putting it back.** `profile.ini` keeps the layout's name
(`[DXController.Undo]` `Layout=sticks0` or `sticks1`) and the player's own
Toggle Crouch. After the game the section, the bindings, the player's own of
`F13` to `F22` among them, and the Toggle Crouch are put back as the mod's
are.

The Controller page's model names each control's role and, after it, its
role under the shift.

### DXController and multiplayer

A start that joins a server (the server browser, a link) or hosts one
(`-server`, a `?listen` URL) runs without it, whatever the option says, and
`launcher.log` says so. The changed `DeusEx.u` is not the stock one to a
server, which refuses a client whose packages differ.

**A join from the game's own Multiplayer menu**, with it on:

- A server of the stock `DeusEx.u` refuses the game, which hands the join
  back. The engine, whose `--version` names `join-handback` and which the
  start gives `DXL_LAUNCHER_JOIN=1`, says `join <host:port>` and ends.
- The launcher starts the game again at once on that server without the mod.
  Home is not shown between, but a page saying it joins the server without
  DXController, up until the game takes the screen (`launcher.log`:
  `play: joining <host>, handed back by the game, without DXController`).
- A word handed back that is no server's address, with no option but
  `?password=`, is not joined.
- A server of DXController's own `DeusEx.u` joins in place, the mod on.

**Where it is always on** (`DXL_DXC_ALWAYS`: the Xbox 360's and Android's
ports; not here, where it is an option), a multiplayer game has the mod's
layout on the engine's own pad, the stock game's commands in place of its
wheels and menu:

- A `Jump`, B `ReloadWeapon`, X `ParseRightClick` (use, pick up), Y
  `SwitchAmmo`;
- the shoulders `PrevBeltItem` and `NextBeltItem`;
- Back `ShowInventoryWindow`, Start `ShowMainMenu`;
- the stick clicks `Duck` and `ToggleLaser`;
- the left trigger `ToggleScope`, the right `ParseLeftClick|Fire`;
- the d-pad `ActivateBelt` 1 to 4.

The player's own bindings of those keys are kept in `[DXController.Input]`
and put back after the game as the mod's are (`[DXController.Undo]`
`Layout=multiplayer`).

### Saves with it on and off

Saves made with it on load with it off, the player's variables the mod adds
dropped as the engine meets them. Saves made with it off load with it on,
those variables at their defaults. A save names nothing of `DXController.u`.

## The game and the launcher

The engine is the launcher's child, started by its words, with no shell
between them (`src/core/engine_args.c`, `src/platform/posix/process.c`):

```
<app>/DXEngine --no-launcher <game> --ini=<profile>/DeusEx.ini
    --userini=<profile>/User.ini --userdir=<profile>/engine
    [--url=<url>] [profile.ini's EngineArgs] [DXL_ENGINE_ARGS's words]
    --cmdline=<the original's command line>
```

- It runs in the game's `System` folder, its output into the profile's
  `last-run.log`.
- A start URL goes in `--url`, a save's `?loadgame=N` for Continue and Load
  ([saves](#saves-and-screenshots)): in `--cmdline` the engine takes one
  only with `-hax0r` or `-server`.
- `dxl-cli --print-command` shows the command for a profile.

### What the engine is given

Its environment has:

| Variable | What it holds |
|---|---|
| `DXE_DISPLAY_BACKEND` | the SDL window the port's engine is built with, the one with the pad, unless the environment names a backend |
| `SDL_GAMECONTROLLERCONFIG` | the controllers the launcher has mapped ([the controller](#the-controller)) |
| `DXL_LAUNCHER_FD` | the engine's end of a socket pair, the line between the two |
| `DXL_LAUNCHER_MARK_FD` | the launcher's mark ([one start](#one-start)), where the engine's `--version` has `launcher-mark`; DXEngine keeps it from what it starts in turn |
| `DXL_LAUNCHER_JOIN=1` | with DXController on, for an engine whose `--version` names `join-handback`: a join it cannot make is handed back ([DXController](#dxcontroller-and-multiplayer)) |

Of the launcher's descriptors the engine is given the line's and the mark's
alone. The rest, the window's fonts among them, close as it starts, as for
every program the launcher runs.

### The line between them

| Who | Says | For |
|---|---|---|
| the engine | `hello` | its start |
| the engine | `ready` | its first map in |
| the engine | `relaunch <line>` | the original's `RELAUNCH` |
| the engine | `join <host:port>` | a join handed back ([DXController](#dxcontroller-and-multiplayer)) |
| the launcher | `TakeFocus` and `Open <url>` | a line a second start forwards, once the engine is ready (`src/app/play.c`) |
| the launcher | `OpenLink <host:port>` | a `deusex://` link in that line, which the engine opens only from a game on a server ([links](#a-link-to-a-server)) |

### Waiting and stopping

The launcher waits on the line and its own socket, waking once a second
besides.

- Stopped (SIGINT, SIGTERM, SIGHUP), it passes SIGTERM on, and SIGKILL 5 s
  later to an engine still running. DXEngine quits on SIGTERM at its next
  frame, so only a stuck one is killed.
- A stop sent to the launcher and the engine at once (a logout's, a
  shutdown's) reaches the engine twice, which takes the two for one stop.

### The governors and clocks at a game's start

As a game starts, `launcher.log` says how the system holds its clocks
(`governors:`, read from sysfs by `src/platform/posix/governors.c`;
`DXL_SYSFS` names a stand-in of it, the tests'):

- the cores online, of those there when some are off;
- the cpufreq policies by their first cores, each with its governor, its
  clock, the range the governor may use and the CPU's top;
- then the devfreq devices, the GPU's first, the same;
- of each the first four, the rest counted.

A firmware's power mode for a port is in it by the governor's name (dArkOS)
or by the range alone (muOS's scripts, as read, hold the GPU's floor at its
top), which a player's report of a slow game cannot name (LPORT.41,
[below](#known-defects)).

The clocks are read before the engine is started, so under a governor on
demand they are an idle system's: its name and its range are what tell.

The R36H's files as a port plays there:

```
governors: cores 0-3; cpu0 performance 1248 MHz, 408-1248 of 1296; ff400000.gpu performance 520 MHz, 200-520 of 520; dmc performance 666 MHz, 194-666 of 666
```

## Recovery

Recovery is the page that follows a run that did not end cleanly. It goes by
two files in the profile's state folder: `Running.ini`, which a run that
does not end cleanly leaves, and `LastRun.ini`, which says how the last run
ended.

### The crash sentinel

`Running.ini` is the original's crash sentinel:

- **Made** before the game, the folder with it where it is gone.
- **Taken away** at a clean end and at one with no game -- a quit on a
  screen, `-consolecommand=`, `-testrendev=`, a stop before the game, which
  starts none -- as the original's at every end but a crash and its CD
  prompt. At one with no game it is not taken away while another launcher
  runs, whose it may be.
- **Left** by a screen no one answered, which is no quit: one whose window
  does not open, or that a signal closes. A stop after a run that was not
  clean opens no Recovery, the next start's to open.

### How the last run ended

Beside it, `LastRun.ini` (`src/core/lastrun.c`) says how the last run ended:

- its exit code or signal;
- the engine's error line (`DXEngine error: ...`);
- its line where no GPU renderer started and the software one drew in their
  place: the one chosen and, after Vulkan, the GL renderer the engine tries
  next
  ([which device draws](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/ENGINE.md#rendering));
- its line where its audio device did not start and the game played silent;
- whether it was ever ready;
- whether the launcher stopped it (`Stopped`, and `Killed` where it took no
  notice and was killed);
- the save it started on.

It is written as the run ends, and the run before's is taken away as
`Running.ini` is made:

- A launcher killed while the game plays, or a power cut, leaves none.
  Recovery, Home and `dxl-cli` then say how that run ended is not known,
  never the run before's end.
- A launcher killed alone leaves its game playing, which no launcher sees
  end. The start after that end finds `Running.ini` and no record, and opens
  Recovery so, the end of `last-run.log` the game's own to its last line.

### When the page opens

The window opens on Recovery after a run that was not clean, and at the next
start that finds `Running.ini`. With no window (`dxl-cli`), that start says
so with the end of the run's log, and exits 3.

### What the page says

The page says what to do about the run's end (`src/core/advice.c`). For a
crash, and for the errors it knows, it says the likely cause, and has its
fix as a button:

| The run's end | Its fix |
|---|---|
| a crash | another renderer, of those that run here |
| a package not found | the game's folder |
| a folder the engine finds no game in | the game's folder |
| the engine's `.pk3` not found | none: it asks for a stage or install of DXLauncher again |
| a file or folder by its path it could not open or make | none |
| a native the engine does not have | none: a mod with native code of its own, which does not play (a script error's reason read with its line) |
| a save it started on that did not load | Saves |

Other ends have words of their own:

- **A run the launcher itself stopped** -- its window closed, a signal, a
  logout -- is said to be no fault of the game's, though its settings and
  last save may not have been written.
- **A run killed from outside**, by a `SIGKILL` the launcher did not send
  (the system's out-of-memory killer, a Force Quit), is said to be that, its
  log silent on why, its settings and the game since its last save not
  written.
- **A run the engine drew with its software renderer**, no GPU renderer
  having started, ends cleanly. Home says so of the last run, and the page,
  opened by `-safe`, has the engine's line and its fix, another renderer.
- **A run the game played silent**, its audio device not started
  (`Audio device not started: ...`, OpenAL's error, which the engine logs
  and plays on), ends cleanly too. Home says so, and the page has its line,
  its fix a run without sound.

The page has:

- how the last run ended and when, the engine's error, its line where the
  software renderer drew, and the engine where it does not start;
- what to do about it, above;
- the end of the log, where it fits;
- the [next run's words](#the-next-runs-words);
- Play, the fix, the log, the defaults of a page or of all, Home, Quit.

Home, or the back button, goes to Home with the run as it was: its Play
plays, as Recovery's does. With an engine whose `--version` refuses it, the
page says why, as Home does, and Play is off: Home's The engine... chooses
another.

## dxl-cli

`dxl-cli` is the launcher with no window. Its modes:

| Mode | What it does |
|---|---|
| `--dry-run` | what the start would decide, make and run; nothing is written |
| `--print-command` | the engine's command line for the profile, a shell's (Windows' launcher prints cmd.exe's); nothing is run |
| `--import --game=<dir>` | a profile made from the install, nothing run; with `--mod=<dir>`, a mod's ([Mods](#mods)), named by `--profile=<id>` |
| `--play` | the start, with no Home |
| `--probe` | what this machine's GPU offers; with `--ini`, as an ini, as the window reads it |
| `--find` | the installs the first run's finder finds here, but `launcher.ini`'s: each folder, where it was found, its build or what is wrong with it |
| `--mods` | the mods Mods lists, of the install `--game=<dir>` names, else the profile's |
| `--servers[=<master>]` | the servers the master lists (333networks' when none is named) |
| `--unpack=<exe> --game=<dir>` | the game unpacked from GOG's offline installer, `setup_deus_ex_*.exe`, into `<dir>` |
| `--lan` | the servers on the local network |

What each of the longer ones prints:

- **`--probe`**: the Vulkan, OpenGL ES and OpenGL this machine offers
  (`src/platform/posix/gpu_probe.c`).
- **`--mods`**: each mod with where it is, its settings and controls, and
  the profiles that play it. With an engine that has `audit-natives`, its
  natives as the engine's audit finds them, a mod with native code of its
  own "does not play" ([Mods](#mods)).
- **`--servers`**: each server asked as Multiplayer asks it and printed as
  it answers: its name (its address where it gives none), map, game,
  players, ping and address; then those that gave none. Their text and a
  master's refusal, here and in `launcher.log`, have each control character
  a terminal acts on (C0's, DEL, C1's CSI and OSC) as `?`.
- **`--unpack`**: `<dir>` is made where it is not there, and the game
  unpacked as the first run's GOG's installer unpacks it
  ([The first run](#the-first-run)), how far it is on one line. Refused,
  stopped (Ctrl+C) or failed, nothing of the game is left.
- **`--lan`**: the servers found and asked as Multiplayer finds and asks
  them, each LAN, printed as `--servers` prints them.
  `DXL_LAN=<host>[:<port>]` asks that one place's beacons, from that port,
  in place of the network's, and `DXL_LAN=none` no beacon (Multiplayer's
  too).

## How it is tested

`scripts/dx.sh test portmaster` runs the host tests side by side, headless,
with no display.

- **Each has a runtime folder of its own** (`XDG_RUNTIME_DIR`, set in
  `tests/test.h`), removed as it ends: a test's launchers leave no lock or
  channel in the user's.
- **A skip is never an "ok"**: a test, or a part of one (`SKIP_PART`), that
  this machine cannot run exits 77, a skip ctest shows, never an "ok" that
  ran less than it names, and only once its other checks pass. `dx.sh test`
  fails on a skip but those it is told of.

### Tests of the files and the command line

- `test_ini`: an ini loaded and saved in the game's format byte for byte.
  - CR LF, blank lines, repeated keys;
  - 8-bit text Latin-1 and UTF-16 kept, as the engine reads and writes them,
    and a path past Latin-1 written UTF-16;
  - the text to its first NUL, and each line read as the original's reader
    takes it;
  - a read-only file left as it is;
  - a link written where it leads, made there when it is not there yet.
- `test_json`: `Settings.json`, the members it does not know kept in their
  order.
- `test_cmdline`: the original's three parsers, which differ.
- `test_argv` and `test_engine_args`: the game's words and the engine's, a
  quoted word whole.
- `test_policy`: the original's entry matrix, its first match winning
  ([`wizard.md`](https://github.com/JuggyMcNutty/dx-reverse-info/blob/main/wizard.md)).
- `test_config`: the system ini as the launcher keeps it, FirstRun only
  raised but under `-firstrun`, which writes 1100 over a higher one, an
  empty `User.ini` where there is no `DefUser.ini`, and `INI=`'s folders
  found in any case.
- `test_xdg`: the XDG folders, the spec's defaults where none is set.
- `test_lastrun`: a run's end, written and read back.
- `test_runtime`: the crash sentinel, the state folder, every launcher's
  mark of running, and each client's channel of its own, a line going to the
  newest.
- `test_advice`: the advice.

### Tests of the game, its installs and its packages

- `test_gamedb`: SHA1 by FIPS 180's examples, the engine's builds and
  1112fm's packages.
- `test_install`: what makes an install, in the odd cases a copy leaves, an
  unknown exe beside 1112fm's packages, others' and none, and a file of 2
  GiB and more there, its size whole.
- `test_vdf`: Steam's KeyValues files, blocks nested past 32 refused.
- `test_finder`: each of the finder's places, in homes it makes up, and a
  copy of an unknown exe listed by its packages.
- `test_upkg`: the game's packages, on packages it writes itself and the
  same broken a thousand ways, read at a page's end so that a read past them
  faults, and a header's GUID of both layouts.
- `test_saves`: a profile's saves and shots, the saves' infos written as the
  game writes them (`tests/upkg_writer.h`), a snapshot read only when asked
  for.
- `test_mods`: on mods it makes up, which folders are mods, their settings
  and where they are found, their profiles' paths, settings and saves, the
  paths of a mod or a game's folder moved, and the engine's audit of a mod's
  natives read.
- `test_profile`: imports from a fake install made read-only, which it
  leaves as it was, and makes, lists and copies profiles. Then an import
  that fails on a save it cannot read, one cancelled, one after another
  killed half-way and a profile whose `profile.ini` cannot be written, the
  player's own links kept through each.
  - A home that has moved: the profile's paths into the old one written for
    the new, a `SavePath` of the player's own elsewhere left as it is.

### Tests of GOG's installer

- `test_decode`: LZMA, LZMA2 and zlib as Inno Setup's installers carry them,
  in pieces of any size, damage refused.
- `test_inno`: installers of every layout the reader takes, written by
  `tests/inno_writer.h`, which carries no byte of Inno Setup's or GOG's,
  read whole, the x86 call filter undone alike in pieces of any size.
- `test_inno_corpus`: Inno Setup's own installers, one of each layout and
  6.4's, refused (`cmake/deps.lock` pins them, linux-x86_64's `port_deps`
  fetches them but on CI, where the test is skipped).
- `test_installer`: GOG's installer of a stand-in game unpacked, refused,
  stopped, damaged and its move up failing halfway, nothing left of a game
  not whole, the room asked and the folder another gives.
- `test_installer_gog`: GOG's own, the owner's, in `reference/` beside the
  repositories, linked in as `gamefiles/` is (a skip where none is, CI's).

### Tests of the settings and the controller

- `test_settings`: the registry's rows through each codec, both generations
  of the system ini, the next run's words, `Settings.json` and the renderer
  where it names none, the presets and a new profile's defaults.
- `test_engine_settings`: the engine's `Settings.json`, a file it cannot
  read replaced, and the render scale a profile begins with: 480 lines on a
  taller panel, the panel's own on one of 480 or fewer.
- `test_engine_sections`: the keys written, each as the engine reads its
  retail one.
- `test_renderers`: the renderers the probe and the engine's build offer,
  the probe's answer through its ini and back, the PowerVR's anti-aliasing
  lock, and the renderer a profile begins on where Vulkan would not do.
- `test_keys`: the key names, bindings and their reset.
- `test_bindings`: the controller's layouts, labels and actions, Modern's
  laser sight on the left middle button among them.
- `test_padcurve`: its sticks and triggers as the engine takes them.
- `test_padmap`: SDL's mappings, `gamecontrollerdb.txt`, read back by SDL,
  and what the engine is given, SDL held to its pad's make and model as
  `test_ui_input` is to its virtual pads'.
- `test_dxcontroller`: DXController's patches on made-up files, and its
  start on a scratch profile.
  - The patches: a wrong source refused, a result not the patch's never
    given, a patch cut anywhere or reaching past either file refused, a
    write that fails leaving what was there or nothing.
  - The start: every key set, a second start changing nothing, every key put
    back, a multiplayer start, a start cut short, an app moved, each reason
    it cannot be on, a patched file that cannot be made, the pad's mode only
    after the inis' save, a binding the game wrote said as it is dropped.
  - The right stick's beginning: written where the ini names none, a
    player's kept.
  - A pad with fewer sticks: what `DXL_PAD_STICKS` says, the layout
    reshaped, the engine's shift and Toggle Crouch with it, the player's own
    bindings and Toggle Crouch kept and put back.
- `test_dxcontroller_always`: the same test built as the ports where it is
  always on build it (`DXL_DXC_ALWAYS`), its multiplayer layout on the
  engine's own pad.

### Tests of the screens, with no window

- `test_shell_pick`: a list's choice found again in it, two of its labels
  alike, and an answer whose control is gone dropped.
- `test_shell_choose`: a profile pointed at another install or mod.
  - A repoint whose save fails, the profile's install left as it was, in
    memory too.
  - A mod's profile pointed at its mod moved, a mod of another name asked
    about first, or at its place in the game's folder chosen, its own
    System's elsewhere given the new game's folder, and one not written left
    as it was.
- `test_shell_mods`: Mods' audit of each mod's natives by the stand-in
  engine, a mod lacking some made no profile, each asked once for an engine
  and a game, an engine that fails, answers in part or lacks the feature
  marking nothing, and the window's worker handed the engine's words.
- `test_shell_make`: the worker's import handed to Your profile, made,
  cancelled and failed, and the profile begun with the right stick's speed
  in its ini, a mod's without.
- `test_shell_unpack`: Another folder... taking the game into an empty
  folder or into a `Deus Ex` in a full one, the installer in `--game`'s
  folder unpacked there and no other, and Back to the page that offered it.
- `test_shell_browse`: the master server Multiplayer asks, at the profile's
  port.
- `test_shell_folders`: the folder browser's list, read at once or handed to
  the window's worker, an answer for a folder left since dropped.
- `test_shell_profiles`: Profiles' rows past the most it lists, the first by
  id and the one in use always among them.
- `test_shell_cuts`: text the screens cut to a length, a profile's name past
  it, cut at a whole UTF-8 character.

### Tests of the network

- `test_gamespy`: the master's and the servers' words, the challenge's
  answer against the original's own.
- `test_servers`: a server's answer, the sort, the filters (on this network
  among them), the join URL and the favourites.
- `test_cli`: `dxl-cli`'s look, each server printed as it answers, and
  others' text, there and in the log, with no control character a terminal
  acts on. And a profile `--import` makes: begun with the right stick's half
  and no `Settings.json`, and made all the same where its beginning fails, a
  warning in the log.
- `test_browser`: a look at a master and servers of its own on this machine.
  - One of the servers silent, one losing a packet of its first answer.
  - Beacons of its own (`DXL_LAN`): the game's, its server asked and handed
    over as LAN, another game's passed over, a second given them, their
    answers read past a master slower than that, none asked with `none`.
  - Behind a master that greets and then sends nothing, a LAN server and a
    favourite each shown as it answers.
  - A master that lists more than a look asks, the favourite asked, the rest
    passed over and the look ended of itself.

### Tests of the system

- `test_governors`: the line of a game's start that names the system's
  governors and clocks, from stand-ins of sysfs: the R36H's files, cores
  switched off, a kernel with no policy folders, clusters, limits a kernel
  leaves unset, more policies or devices than it says, and none.
- `test_delete`: a folder deleted, its link not followed; a profile whose
  data folder cannot all go, its settings kept.
- `test_pmscript`: PortMaster's entry, `Deus Ex.sh`, run as PortMaster runs
  it, against a stand-in PortMaster folder and launcher.
  - The game missing, found, found in lower case, and GOG's installer of it
    alone, in any case.
  - The device's sticks, handed to the launcher as PortMaster says them.
  - The file's own rules, busybox's `find` among them.

### The stand-in engine and the game's files

The stand-in engine `tests/stub_engine.c` answers `--version` -- or fails it
as a loader that cannot start it does -- and `--audit-natives`. It talks on
the line as the engine does, or crashes, fails, relaunches, prints its words
or never ends. `test_process`, which has the engine's refusals and its
choice too, and `test_play` run it.

`test_gamefiles` runs on a real install in `gamefiles/`:

- It applies DXController's patch to its `DeusEx.u` where that is the stock
  one.
- It reads every asset the window takes from it: the menu themes, the art,
  the menu sounds, the title music. `test_gamefiles_saves` reads its saves'
  infos and snapshots, skipped where it has none.
- It plays the stub from a scratch home through:
  - a first run;
  - a crash with the profile's state folder gone and the Recovery that
    follows;
  - a launcher killed while it plays;
  - a dedicated server, started so or relaunched to, that takes no second
    start's line;
  - ends with no game after a crash: Recovery quit, `-consolecommand=` and
    `-testrendev=`, which take `Running.ini` away; Recovery not answered,
    which leaves it; a stop before the game, which starts none.
- It finds a launcher started beside another live once that one has ended,
  its `Running.ini` no crash, and hands it a later start's line.
- It checks that nothing in the game's folder changed over them all, no file
  or folder made, written or taken away, but the IDA databases beside the
  game's binaries.

### Tests of the window's kit

The window's kit is tested on SDL's software renderer and a surface:

| Test | What it checks |
|---|---|
| `test_ui_focus` | focus and navigation, and what the d-pad's moves reach |
| `test_ui_text` | text: Cyrillic and Greek in every role drawn by the fallback, not as boxes; the window's fonts opened without it |
| `test_ui_input` | the keyboard, the mouse and virtual pads with an Xbox's, a DualSense's and a Switch Pro's ids |
| `test_ui_controls` | the controls and the on-screen keyboard, an input method's composition drawn at a field's caret and a toggle held as it is among them |
| `test_ui_audio` | the sound, on SDL's dummy output |
| `test_ui_thumbs` | the thumbnails |

### Every page drawn

`dxl-shots` (`tools/shots.c`) draws every page and dialog, each settings
page too, from states it makes up in a scratch home:

- on the big screen at the Smart Pro's 1280x720, the Brick's 1024x768 and
  PortMaster's commonest 640x480;
- with the keyboard, the mouse and four virtual pads.

It fails on any diagnostic of the kit's: a label cut short, focusables on
one another or off the window (`test_ui_shots_1280x720big`,
`test_ui_shots_1024x768big`, `test_ui_shots_640x480big`). It fails too on an
`--only=<text>[+<text>...]` that no shot's name holds each part of. With
`--out=<dir>` it writes them as PNGs for review.

### Scripts of input

`DXL_UI_SCRIPT=<file>` gives the window a script, through its own event
queue (`src/screens/uiscript.h`):

- **What a script holds**: keys, text, controls found by their labels,
  virtual controllers, page checks and shots.
  - A control found is given the focus where the arrows, a pad's d-pad,
    reach it, FAILED where they do not.
  - A page check waits up to 10 s for its page, a frame at a time.
- **The run's input is the script's alone**: the desk's keys, mouse, fingers
  and pads are dropped, which would press the launcher's buttons under a
  script.
- **Its end**: `ui script: done` once its last line has run, FAILED for a
  line that fails or one never run. A script that cannot be read ends the
  launcher at once, failed.

A first run from a fresh home to the game and its clean end, a crash into
Recovery, and a second start handed over are run that way. `test_play` hands
a second start's lines over too, from a thread.

`test_ui_scripts` runs `tests/ui/`'s, each to its end and the launcher's
exit, whose status it checks, and reads what they changed:

- **Headless**, on SDL's offscreen window (its OpenGL by Mesa's surfaceless
  EGL, llvmpipe on a runner), each script's window opened and drawn as on a
  desk. The desk's display is used only for `DXL_UI_ON_DESK=1`, to watch
  one.
- **In groups** ctest runs side by side (`tests/CMakeLists.txt`'s
  `DXL_UI_GROUPS`, checked to name each of its tests once). Each window is
  full screen beside the others, none holding the screen, as a script takes
  no input but its own.
- **On a profile made from `gamefiles/`** in a scratch home. Where
  `gamefiles/` has no game, as on CI's runners (or for `DXL_UI_STAND_IN=1`),
  it is a stand-in install made of `tests/fixtures/install/`: 1112fm's
  packages by their GUIDs and the stub engine's `game-by-packages`, with no
  art, music or menu themes, which Home's checks then find said as missing.
- **Apart from the machine**: `HOME` is an empty folder of its own, so the
  finder meets nothing of the machine's; the stub is the engine; no beacon
  is asked (`DXL_LAN=none`).
- **Its controllers**: SDL takes in each only controllers of the virtual
  ones' makes and models (`SDL_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT`), so a
  pad of another plugged in moves nothing of a run. A real one of those
  models takes no part either, the run's input its own.
- **It runs everywhere**: no display, no install wanted.

The scripts, by the page they drive:

| Script | What it does, and what the test then finds |
|---|---|
| `first_run`, `first_run_defaults` | make a profile from nothing, a controller connected, with Your profile's choices made and as they come, DXController's right stick at the port's speed in its ini |
| `make_waits` | Make the profile pressed before the GPU's probe answered, then Back, which leaves the press behind: one profile made, as it comes, the game's own buttons with no controller connected |
| `unpack` | finds GOG's installer of a stand-in game in `~/Downloads`, unpacks the game beside it, into `Deus Ex`, and makes the profile from it |
| `unpack_given` | the installer alone in `--game`'s folder: the focus stays on it as the finder lists the folder, and the game is unpacked into that folder |
| `settings_roundtrip` | changes a row of each kind on each page, and finds each in its file as its reader takes it, a value outside its slider's range as it was, no renderer named where none was chosen, and the next run's words on that run |
| `settings_kept` | leaves Settings on a `Settings.json` edited by hand that neither reads, a comma before a close, and finds it kept beside the new one, and said |
| `defaults_wait` | takes Graphics back to the defaults before the probe has answered, a probe that finds no GPU driver, and finds the software renderer in `Settings.json` |
| `recovery` | goes from a crash to Recovery's log, the next run on Software and another renderer, the probe's answer a machine of Vulkan and OpenGL ES, whatever this one is; finds those on the next run alone, the renderer another than the profile's |
| `engine_and_game` | starts with an engine this system cannot start, puts another in its place from Home, and the game's folder from Settings |
| `recovery_engine`, `graphics_engine` | start with such an engine at Recovery, after a run's `Running.ini`, and at `-changevideo`'s Graphics, whose play key and Play start nothing |
| `graphics_then_home` | leaves that Graphics by Esc for Home and opens Settings from there, its Done, not Play, which that Graphics alone has |
| `graphics_play` | plays that Graphics by F5 |
| `remap_pad` | binds three buttons of a virtual Xbox pad, two found by pressing or pulling them, and finds the bindings in `User.ini` |
| `remap_pad` too | maps that pad with the wizard its own confirm opened, and a controller SDL has no mapping for, its trigger resting at the top and first read before it was; finds the mappings in `gamecontrollerdb.txt` and in the engine's environment |
| `padwizard_pad_only` | maps a controller SDL has no mapping for from the controller alone, a step skipped and gone back to and the sticks skipped by face buttons held, cancels another so, and finds the mapping in `gamecontrollerdb.txt` |
| `pad_test` | tries a virtual pad, whose buttons move nothing of the window until its back is held |
| `profiles` | makes a profile, duplicates one, renames and deletes the copy, and uses the first again |
| `mods` | makes a made-up mod's profile from Mods, and finds its paths, its settings and its save in it |
| `continue` | starts the game on the latest save from Home, the save's URL on the engine's command line; and once more for the governors' line of its start in `launcher.log`, read from a stand-in of sysfs |
| `saves_load` | starts it on a save from Saves, likewise |
| `saves_delete` | deletes one, of the saves the test writes alone, none of the install's, found gone |
| `shots` | shows a shot whole and deletes it, found gone |
| `multiplayer` | joins the server a master on this machine lists |
| `multiplayer_pad` | goes from Sort to Refresh by a pad's d-pad and asks again |
| `multiplayer_address` | leaves an address half typed by a Tab, which joins nothing, then types and joins it |
| `multiplayer_link` | joins the server of a start's `deusex://` link, once asked |
| `multiplayer_handover_edit` | joins one a second start hands over while a name is edited: the start made once the name is typed, the question asked once the edit is kept, the name kept |
| `multiplayer_password` | joins a server that asks for a password, the engine's and not the log's |

Each server joined is found in the engine's `--url`. Which files the reader
of `Settings.json` refuses is `test_engine_settings`' and `test_json`'s, not
`settings_kept`'s.

## What it changes from the original

This is what DXLauncher keeps of the original `DeusEx.exe` and what it does
another way. The original's behaviour is recorded in
[`launcher.md`](https://github.com/JuggyMcNutty/dx-reverse-info/blob/main/launcher.md).

### Kept as the original does it

- The decision's order: `-safe`, the `FirstRun` gates, `-changevideo`,
  `Running.ini`.
- `Running.ini` made after the screens and taken away at a clean end or one
  with no game.
- `FirstRun` raised to 1100 (one above it kept, but under `-firstrun`).
- The three command-line parsers (`ParseParam` stricter, as `main`'s).
- The second start's hand-over. Its line goes to a launcher that keeps it
  whatever the install, and to the newest client past a server started after
  it, as `main`'s, where the original asks the newest copy's log window
  alone and, a server's, starts a second game.

### Changed

| Original | DXLauncher | Why |
|---|---|---|
| `System/DeusEx.exe`, in the game's folder, its settings in the game's `DeusEx.ini` and `User.ini` | An app of its own; the settings, saves and shots in a profile under the home's XDG folders | Nothing written to the game's folder but an ini the line names; more than one way to play one install |
| The launcher and the engine one process, which stays for the game's run | The engine a child, started by its words, which the launcher waits on, marked running to its end | The engine is a program of its own; started by its words, a quoted word in the command line arrives whole |
| The CD check | Dropped; an install is checked by `DeusEx.exe`'s build and the files the engine needs | No disc to wait for |
| The setup wizard's pages, Win32 dialogs of a fixed size | A window of pages of its own, laid out in dp, for the keyboard, the mouse and a pad | The handhelds' screens, from 640 x 480 to 1280 x 720, and their pads |
| The renderer page, the first run's and `-changevideo`'s: the drivers installed | Settings' Graphics page: the engine's renderers that run here, and its other drawing settings; `-changevideo` opens it, and its Done plays | The engine's renderers are its own; the probe says which run on this machine |
| Safe mode's eight flags, for a relaunch | Three of them, `-nosound`, `-nohard` (without `-noddraw`'s window, which the device does not show) and `-nojoy`, for the run Play starts next | Of the others, `-no3dsound` and the processor box (MMX, KNI, K6) name what the engine does not use; `-nohard -noddraw`'s window the device does not show, nor does full screen take `-defaultres`'s 640 x 480, and Reset, which deletes the ini and is no flag, is not offered |
| The save migration below FirstRun 220; the Detail page | Not carried | The saves are 1112fm's; the Detail page's keys the engine reads are listed below |
| No server browser: the game's menus have one | Multiplayer: the local network's servers, the master's and the favourites, one joined as the game starts; `deusex://` links | A server chosen before the game, with a pad or from a link |
| A mod started by a shortcut of its own, `INI=` and `USERINI=` naming its inis; its `.int` files in the game's `System` | Mods: a profile of its own for each, its folders first in its paths by their absolute paths; its text read from its folders | A mod in a folder of its own, anywhere, with the game's folder left as it is |

Of the Detail page's keys the engine reads:

- `TextureDetail` and `SkinDetail`, each texture's mip. `TextureDetail` also
  leaves the detail textures out below High, as the Detail textures row
  does;
- `MinDesiredFrameRate`;
- the viewport sizes;
- the sound's: `OutputRate`, `UseReverb`, `LowSoundQuality`. `UseFilter` is
  read and, as the original's, inert.

## Known defects

Each is open in Port Ex Machina's
[`bugs.md`](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/bugs.md),
by its ID:

- **LPORT.36**: Select+Start, PortMaster's exit combo, kills the engine:
  Recovery follows, and the settings changed in that run are lost.
- **LPORT.37**: spruceOS's shutdown kills the engine as it kills any port's
  game: that run's settings are lost, Recovery opens at the next start; the
  game's saves are kept.
- **LPORT.38**: on a Smart Pro that had the spruceOS app, its game folder
  `Roms/PORTS/DeusEx` is the package's `deusex/` on the exFAT card, and
  uninstalling Deus Ex in PortMaster deletes it whole.
- **LPORT.40**: the game's picture tears, VSync being off by default;
  Display's Vertical sync on gives a whole picture, the game then held to 30
  or 20 frames a second.
- **LPORT.41**: on a tester's RG40XX-H under muOS the game runs at 8 to 15
  frames a second by the tester's eye; which renderer drew there, and at
  what clocks, is not known.
  - On the R36H, which has the same GPU, no setting brings Liberty Island's
    start to 30 frames a second, and its governors on demand or the software
    renderer take it lower
    ([the R36H on OpenGL ES](../ports/portmaster/README.md#the-r36h-on-opengl-es)).
  - For the tester's next run: a profile on Vulkan where it does not start
    is drawn by the engine's OpenGL ES device ([Settings](#settings)), and
    `launcher.log` names the governors and the clocks at a game's start
    ([the game and the launcher](#the-game-and-the-launcher)).
- **LPORT.42**: on that handheld the right stick turns the view too fast for
  the tester: at the mod's own speed if DXController played that run, which
  is not known. A new profile begins at half the mod's, and the game's
  Settings, Controller changes it ([DXController](#dxcontroller)). Not yet
  judged by the tester, nor at 30 frames a second.
- **LUI.26**: on a 640x480 panel (the R36H's) the big screen's pages, laid
  out in 960x640 units, draw at two thirds of a pixel a unit, their text
  small; drawing them bigger wants the pages reflowed for 640x480.
- **LCORE.46**: under a locale whose decimal point is not `.`, a number of
  128 bytes or more in an ini is read by its first 127 bytes alone. No ini
  of the game's or of a player's holds one.
