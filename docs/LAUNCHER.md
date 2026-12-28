# DXLauncher

DXLauncher is the desktop's launcher for Deus Ex: an app of its own, outside
the game's folder. It finds the game, keeps the player's settings and saves
in a profile, starts
[DXEngine](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/ENGINE.md)
and stays with it.

It is two programs, in C11, the core with no SDL:

- `deusex-launcher.exe`, the launcher. Its screens are a window of its own,
  drawn with SDL3 and SDL3_ttf: Home, the first run, Settings, Profiles,
  Mods, Saves, Screenshots, Multiplayer, Recovery, the log, About
  ([the window](#the-window)).
- `dxl-cli.exe`, the same with no window, for scripts and for looking
  ([dxl-cli](#dxl-cli)).

It keeps part of the original, which `main` recreates
([what it changes](#what-it-changes-from-the-original)).

This is windows-x86_64's: linux-x86_64's launcher on Windows' own calls
(`src/platform/win32/`). Its commits come over from there by a cherry-pick
([the branches](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/PORTING.md#the-branches)).

| To read about | Sections |
|---|---|
| The files and the game | [Where everything lives](#where-everything-lives), [An install](#an-install) |
| A profile and what it holds | [The first run](#the-first-run), [Profiles](#profiles), [Mods](#mods), [Saves and screenshots](#saves-and-screenshots) |
| Playing | [Multiplayer](#multiplayer), [One start](#one-start), [The game and the launcher](#the-game-and-the-launcher), [Recovery](#recovery) |
| The window | [The window](#the-window), [Settings](#settings), [The controller](#the-controller), [DXController](#dxcontroller), [The app menu](#the-app-menu) |
| Scripts, tests and the original | [dxl-cli](#dxl-cli), [How it is tested](#how-it-is-tested), [What it changes from the original](#what-it-changes-from-the-original), [Known defects](#known-defects) |

## Where everything lives

The launcher keeps its files in the user's own folders, Windows' Known
Folders (`src/platform/win32/folders.c`):

- **`%LOCALAPPDATA%\DXLauncher`**, not the roaming folder, as its inis name
  this machine's paths: its config, state and cache folders.
- **`Saved Games\DXLauncher`**, the player's own: its data folder. Saved
  Games is made where it is missing.
  - A `data` folder in `%LOCALAPPDATA%\DXLauncher`, where a build that fell
    back to it without Saved Games left one, is the data folder while Saved
    Games holds no `DXLauncher`: its profiles name it as their `SavePath`.
  - A Saved Games that cannot be had, moved to a drive that is not there,
    stops the start with a box that says so.

`DXL_HOME=<dir>` puts all four under one folder, a scratch home, each with a
`dxlauncher` folder in it, as on every platform (`src/core/xdg.h`); a
relative one is taken from the working folder.

Nothing is written to the game's folder, but for one ini: the one a line's
`INI=` or `USERINI=` names, the original's words. That one is in `System`,
and the engine and the launcher read and write it.

| Folder | What is in it |
|---|---|
| `%LOCALAPPDATA%\DXLauncher\config\` | `launcher.ini` |
| `%LOCALAPPDATA%\DXLauncher\config\profiles\<id>\` | a profile's `profile.ini`, `DeusEx.ini`, `User.ini` and `engine` folder |
| `Saved Games\DXLauncher\` | `gamecontrollerdb.txt`, `mods`, `dxcontroller` |
| `Saved Games\DXLauncher\profiles\<id>\` | a profile's `Save` and `Screenshots` |
| `%LOCALAPPDATA%\DXLauncher\state\` | `launcher.log`; in `profiles\<id>\`, each profile's `Running.ini`, `LastRun.ini` and `logs` |
| `%LOCALAPPDATA%\DXLauncher\cache\profiles\<id>\Cache\` | the inis' `CachePath`: a net game's downloads |
| `%LOCALAPPDATA%\DXLauncher\` | the Start menu's icon |
| the Recycle Bin | what the launcher deletes of the player's |

### The launcher's own files

`launcher.ini` keeps:

| Key | What it holds |
|---|---|
| `[Launcher] Profile` | the active profile |
| `Engine` | the engine chosen |
| `UIScale`, `BigScreen`, `ReducedMotion`, `ReturnAfterPlaying`, `RenderDriver`, `MusicVolume`, `SoundVolume` | the launcher's own settings ([Settings](#settings)) |
| `BigScreenOffered` | whether the big screen has been offered |
| `[Install.<id>]` `Path`, `Version`, `SHA1` | each install met |
| `[Window]` `Width`, `Height`, `Maximized` | the window as it last closed out of the big screen |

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

`%LOCALAPPDATA%\DXLauncher` itself holds the Start menu's icon,
`DXLauncher.ico`, and the pictures it is made of
([the app menu](#the-app-menu)).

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
  `Screenshots` where Windows lets the user make one, in its developer mode.
  Else that folder is the shots folder itself.
- Before a run, `last-run.log` becomes `previous-run.log`. One that cannot
  be moved there, held open by another program, is emptied for the run, with
  a warning in `launcher.log`.

### The Recycle Bin

A deleted profile's four folders, a save and a screenshot go to the Recycle
Bin, each by its own name, to be restored from it ([profiles](#profiles),
[saves and screenshots](#saves-and-screenshots)).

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

The engine never touches its own folder, `%LOCALAPPDATA%\DXEngine`: an
engine whose `--version` lacks `userdir` is refused.

### How a file is written

A file the launcher writes is written whole or not at all, the icon's PNGs
too (`dxl_path_write_atomic`, `MoveFileExW`):

- **To a new file beside it**, flushed, then moved over it. One that a write
  killed before its move left there is swept by the file's next write, once
  a minute old.
- **A symbolic link is written through**: the file it leads to is replaced,
  or made there when it is not there yet, and the link is kept.
- **No mode is kept**: Windows' files have none to keep.
- **One file's failure stops no other's save**: `User.ini` is written
  whatever `DeusEx.ini`'s save did, the profile's file whatever
  `launcher.ini`'s did. Settings says which file was not written: the game
  reads the files, and a change that is in none is not kept.

A file it copies is copied in place, not flushed: Duplicate's engine files
([Profiles](#profiles)). The import's saves and shots are each copied whole
or not at all ([the first run](#the-first-run)).

### The launcher's own folder

The launcher's own folder is where `deusex-launcher.exe` is. It holds:

- the engine beside it: `DXEngine.exe`, its `.pk3` and OpenAL Soft's
  `OpenAL32.dll`;
- `THIRD-PARTY.md`, with the notices it names (`DXEngine-LICENSE.md`,
  `licenses/`);
- `data/`: the window's type (`data/fonts`), the engine's renderers and what
  each needs of the machine (`renderers.ini`), `Settings.json`'s defaults
  (`engine-settings.json.default`) and DXController's files
  (`data/dxcontroller/`, [DXController](#dxcontroller)).

That engine is the one played with unless another is chosen, on Settings'
Launcher page or Home's The engine..., `launcher.ini`'s `[Launcher] Engine`.
`DXL_ENGINE=<path>` names one over both.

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

The game lists what the finder finds (`src/core/finder.c`, Windows' places
in `src/core/finder_places_win32.c`), in a worker of the window's, each
folder once and checked, as it is found:

1. the folder `--game=<dir>` names, and the installs `launcher.ini` lists;
2. the libraries of the Steam the registry names, as its
   `libraryfolders.vdf` lists them, the game where its
   `appmanifest_6910.acf` puts it;
3. GOG's games, by their keys, GOG Galaxy's and its installers';
4. where the original installer put the game, its key under
   `Unreal Technology\Installed Apps`, the CD's and the Steam and GOG
   releases';
5. Heroic's GOG games, the `installed.json` of its `gog_store` in
   `%APPDATA%\heroic`, and each folder in `%USERPROFILE%\Games\Heroic`;
6. each fixed or removable drive, where Windows' installers put the game:
   - `DeusEx`, the CD's folder;
   - each folder in `GOG Games`, GOG Galaxy's `Games` and `Games`;
   - Steam's library.

No folder is walked down blindly: a drive's is too deep to.

### A folder shown

An install the finder misses is shown by the launcher's folder browser,
which a pad works, or by the system's folder dialog. A game's `System`
folder, shown or named, is taken for the game it is in.

The browser reads each folder in a worker of the window's, saying it reads
until it is done. A network mount that does not answer so holds the worker
alone: the folder above, Home folder and Cancel go on working, and Use this
folder waits for the folder's list.

### GOG's installer

GOG's offline installer of the game (`setup_deus_ex_*.exe`, as GOG names it)
stands in for the game where a player has no PC to run it on.

**Where it is offered.** The game lists those in the user's `Downloads`,
`Download` and home folders (`%USERPROFILE%`) and the folder `--game=<dir>`
names, after the installs. A folder shown, by the browser or the system's
dialog, that holds no game but holds one gives it.

The page's focus is on the first install that plays or, with none, on the
first installer, not on a folder listed that holds no game (`--game`'s).

**Its page.** Chosen, it is read (`src/core/inno.c`), and its page, GOG's
installer, says what it is, how many files it has and where the game goes:

- into `Deus Ex` beside it;
- into another folder, which Another folder... chooses: the game into it
  when it is empty, else into a `Deus Ex` in it;
- into the folder `--game` names and no other, when the installer is in it
  (a PortMaster port's `gamedata`).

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
  the installer, a PortMaster port's `gamedata` -- is left as it is.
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
- **Full screen** at the desktop's size (`FullscreenViewportX` and `Y` 0),
  where the install's size would switch the display's mode. One chosen
  after, in the game's Screen Resolution or Settings' Full screen size, is
  kept.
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
  - The copy is not synced: Windows has no call that syncs a volume's whole
    without the administrator's rights. A power cut soon after can leave a
    save's files empty.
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
- **Delete...**: the chosen one's four folders to the Recycle Bin, all or
  none, each by its own name (`src/platform/win32/trash.c`). Never the one
  in use.

### A folder the Recycle Bin does not take

A folder the Recycle Bin does not take goes for good alone on a second
question's yes, which names it and why. Without that yes nothing goes. It
does not take a folder:

- on a drive with no Recycle Bin;
- whose Recycle Bin is off, by its own setting or by the policy that turns
  it off for every drive: there Windows deletes for good, asking nothing;
- bigger than its drive's Recycle Bin.

A Recycle Bin that stops part way, at a folder taken in use after the
launcher's check, is said as such: how many went, and the first that stays.

A box of the Recycle Bin's own stands in front of the launcher's window.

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
- each of the launcher's mods folder, `Saved Games\DXLauncher\mods`;
- the profiles' mods.

A folder with no `System` of its own, or no packages in it, is no mod, nor
is a copy of the game (its `System/DeusEx.exe`).

Its buttons:

- **Use its profile**, or the row of a mod that has one: that profile played
  from now on, as Profiles uses one.
- **Make its profile...**, or the row of a mod that has none: Your profile,
  as a new profile's, on the game the profile in use plays, named after the
  mod. Back leaves the one in use as it was. Made, it is the one in use.
- **Browse...** and **The system's dialog...**: a mod's folder anywhere
  else, listed while the launcher runs, and by its profile from then on. Its
  `System` folder shown instead is taken for the mod's, by either.
- **The mods folder**: the launcher's, in Explorer.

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
launcher's browser, from the nearest folder there is of the one the mod had,
or the system's dialog. The folder chosen, checked as Mods checks a mod (its
`System` folder taken for it), is the profile's mod from then on
(`dxl_run_set_mod`, `src/app/run.c`):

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
  it had been played, its map and folder.
  - Load, or Enter or a click on its row, starts the game on it.
  - Delete... puts its folder in the Recycle Bin. One the Recycle Bin does
    not take, as a profile's folder
    ([Profiles](#a-folder-the-recycle-bin-does-not-take)), is not deleted,
    the message saying why.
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
    stepping through them. Open the folder opens it in Explorer. Delete...
    puts it in the Recycle Bin, as a save's.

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

A `deusex://host:port` link, of which the launcher is the handler, opens
Multiplayer asking whether to join its server:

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
   - one this system cannot start, a DLL it needs not found or one built for
     another machine: the end Windows' loader gave it, by its name;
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
     on and the launcher was not stopped.
   - One that is not clean leaves `Running.ini`, and says how the run ended,
     but at a session's end on Windows
     ([the game and the launcher](#the-game-and-the-launcher)).

### A second start

Every launcher of a home marks itself running for its whole run with a mutex
of its own, named after its config folder and a number, as the original's
every instance keeps its `DeusExIsRunning`. A start so finds one started
beside another live after that one has ended, its `Running.ini` no crash.

**Who takes the line.** The line is a named pipe, each client's own,
numbered as its mark (`src/platform/win32/instance.c`), as the original
marks every client's log window `IsBrowser`. A start's line is read whenever
it comes, before the launcher's first wait for it too.

It goes to the newest, as the original's to the log window it finds first,
each mark taking the number past every one held:

- One started beside another by a bypass word takes a later start's line,
  and still does once the other has ended.
- One the game relaunches takes a mark and a pipe anew, the newest, as the
  original's relaunched copy is a new instance.
- One playing a dedicated server (`-server`, started so or relaunched to it
  by the game) takes none, as the original's server, whose log window is
  never `IsBrowser`. A second start, finding no pipe, so plays beside it at
  once with a pipe of its own, as the original's client, and a third start
  hands its command line to that one.

**A launcher run as administrator** refuses its pipe to one that is not,
though not its mark: Windows 11 opens the mark to a start of the same
user's, and a mark refused would be held all the same.

- The second start plays beside it, or ends as below while that launcher's
  client's game plays.
- `launcher.log` says in both that the one running was started as
  administrator.

**A game whose launcher is gone.** The game, an engine whose `--version` has
`launcher-mark`, holds a handle of its launcher's mark for its whole run, as
the original's mutex is the game's process's. A client's game holds one of a
second mutex too, its launcher's mark of a game playing.

- A launcher ended alone while its game plays (Task Manager's End task, a
  crash of its own) so leaves both held.
- A start that then finds a client's game playing and no launcher to take
  its line -- a window's, `--play`'s, a link's, `dxl-cli`'s -- opens no
  Recovery and starts no second game: it says the game is still running and
  to quit it first, and exits 5.
- A dedicated server's game holds the mark alone, and a start plays beside
  it.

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
`deusex-launcher` says it in a message box of the system's too, with why its
window did not open where it did not, for a player who started it from the
desktop.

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
| Mods | [the mods](#mods): one's profile used or made, another's folder shown, the mods folder opened |
| Saves | [the saves](#saves-and-screenshots): one loaded, one deleted |
| Screenshots | [the shots](#saves-and-screenshots), a gallery: one shown whole, their folder opened, one deleted |
| Multiplayer | [the servers](#multiplayer): the local network's, the master's and the favourites, sorted and filtered; one joined, with its password; a favourite or not; an address joined |
| Recovery | how the last run ended, and what to do about it ([Recovery](#recovery)) |
| The log | the last run's output, the run's before it, or the engine's own log, scrolled by the keys, the wheel or a pad; the file opened |
| About | the launcher's version, the engine's and its features, the four folders, the libraries and fonts; the app menu's entry, the settings folder opened |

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
is as sharp at any size: for 1280 x 720 dp, and no smaller than 960 x 600.

- It opens at 1280 x 720, or as it last closed, within the display's work
  area and the window's frame.
- Where 960 x 600 dp and the frame do not fit the work area (a short screen,
  a large display scale or launcher size), the dp is made smaller until they
  do.
- On a display of another scale or work area its smallest is worked out
  again, and the window keeps its size in dp within the work area: resized
  about its centre, its frame held on the work area (`dxl_ui_refit_window`
  in `src/ui/kit.c`). A minimized window is fitted as it comes back.

The display and the scale are Windows': the display that holds most of the
window, and the DPI Windows gives the window from it.

- The DPI comes in `WM_DPICHANGED`, as half of the window crosses, not once
  80% of it has, where SDL's own display for it changes.
- The window is fitted once SDL has handled the message, which puts it at
  the top-left Windows suggests.

### The big screen

The big screen is for a television or a handheld (`src/core/bigscreen.h`):
the window full screen, its layout 1280 x 720 dp an eighth larger -- the
screen 640 dp tall, and no narrower than 960 dp -- and the hints a pad's
when one is there as it opens. Its size is the screen's, not kept as the
window's.

Settings' Launcher page has it Always, Never, or Automatic, the default.
Automatic is the big screen:

- under Steam's Big Picture (`SteamTenfoot` or `SteamGamepadUI` set to 1);
- on a Steam Deck (`SteamDeck=1`);
- in gamescope (`GAMESCOPE_WAYLAND_DISPLAY`).

What else switches it:

- `--big-screen`, as the big screen's shortcut, asks for it whatever the
  setting.
- F11 switches it while the window is up.
- A second start's `--big-screen` -- the big screen's shortcut with the
  launcher up -- puts it on.
- The desktop taking the window out of full screen ends it.
- In a window, Home and Welcome offer it once, as a pad is first pressed
  there, the press the question's. Switched to, it is Always.

### Controls

| To | Keyboard | Mouse | Pad |
|---|---|---|---|
| move | the arrows or WASD; Tab and Shift-Tab step through | the pointer focuses what it moves onto | the d-pad or the left stick |
| scroll a list | Page Up and Page Down move a page along the list the focus is in | the wheel scrolls a list; a list's scroll bar drags by its thumb or pages by its track | |
| choose | Enter or Space | a click | its confirm button |
| go back | Esc or Backspace | the back button | its back button |
| change tabs | Ctrl-Tab and Ctrl-Shift-Tab | | its shoulders |
| play | F5 | | Start, on `-changevideo`'s Graphics too |
| switch the big screen | F11 | | |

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

Each row is the settings table's (`src/core/settings_table.c`): what it is,
its help, and the places it is kept, each with the codec its reader takes
(`src/core/settings.c`).

### Where a setting is kept

- **`DeusEx.ini`**:
  - the engine's sections, `[Engine.DXEngineClient]`, `DXEngineAudioDevice`,
    `DXEngineRenderDevice`: full screen and its size (the desktop's, `0x0`,
    or the display's nearest mode to one), the window's size, brightness,
    decals, moving lights, flashes, detail textures, fog, the volumes and
    the mixer;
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
  - the launcher's own: the engine, its size, the big screen, reduced
    motion, Home after playing, its renderer, its volumes;
  - the profile's game, the engine's extra words.

The changes are in the open files at once, and written as Settings is left,
by Done or otherwise. The launcher's size, volumes, the big screen and
reduced motion apply at once, its renderer from the window's next opening.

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
- `Settings.json`'s defaults file, and Software for the renderer where the
  probe finds no GPU driver, Graphics' and all the pages' waiting for its
  answer;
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
| Custom | whenever the rows match none of them, a first run's engine defaults among them |

Detail textures, a preset's or the row's, are drawn only while the game's
own World Texture Detail is High, as the original's Render.dll hands them
over, which the row's help says.

**Renderer** offers the engine's renderers that run here
(`data/renderers.ini`):

| Renderer | What it needs |
|---|---|
| Vulkan, OpenGL 4.2 | the GPU's driver for it, which the probe finds |
| Software | nothing of the GPU: it draws on the CPU |

- **The probe**: `dxl-cli --probe --ini` finds the GPU's in a child process,
  as the page needs them. A profile made where it finds none begins on
  Software.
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

**GPU**, the page's last row, is the GPU the Vulkan renderer draws on:

- Its choices are Automatic, the engine's own choice, a discrete GPU before
  an integrated one, then each GPU the probe names by its Vulkan device.
- It is written as `Settings.json`'s `Device` (none for Automatic), a part
  of whose name the engine matches
  ([which device draws](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/ENGINE.md#rendering)).
- It offers Automatic alone where the engine's `--version` lacks
  `vulkan-device`, the help line saying so. A play with a GPU named to such
  an engine is logged, the engine taking its own.
- A profile's GPU that is none of those listed shows as it is, "(not on this
  machine)" after it once the probe has looked, unless it is a part of a
  listed GPU's name, which the engine takes.
- With another renderer chosen, its help says it is the Vulkan renderer's
  alone.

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
first run's engine defaults).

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
(`src/core/keys.c`, DXWidgets' SDL3 window's KeyEventToInputKey):

| Key | Its name |
|---|---|
| a typing key | by the layout: AZERTY's, QWERTZ's, Dvorak's, Swedish's, ABNT's and JIS's own as Wine names them, and any other's by its US place; on Windows the code Windows' layout gives it |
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
  launcher's own or another, in a folder shown by the launcher's browser or
  the system's dialog, DXEngine in it, checked before it is taken. One that
  finds no `DXEngine.pk3` where the engine looks is said to.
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
| `-nohard -noddraw` | the software renderer, in a window |
| `-defaultres` | 640 x 480 |
| `-nojoy` | the pad ignored |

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
- a row for each of the sixteen buttons, named as the controller's maker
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
in `Saved Games\DXLauncher\dxcontroller\<source>-<result>\`, each the first
12 digits of its SHA-1, so that another stock file or patch has a folder of
its own.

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

## The app menu

`deusex-launcher --install-desktop`, or About's button, puts the launcher in
Windows' Start menu (`src/platform/win32/desktop.c`):

- **The shortcuts**: `DXLauncher.lnk` and `DXLauncher (big screen).lnk`, in
  the user's Programs folder. The second starts it with `--big-screen`.
- **Their icon**: `DXLauncher.ico` in `%LOCALAPPDATA%\DXLauncher`, our own
  drawing at 16 to 256 px (`src/ui/icon.c`).
- **The handler of `deusex://` links**: the launcher, under
  `HKEY_CURRENT_USER\Software\Classes\deusex`.

`--remove-desktop`, or the button again, takes them away; nothing else
writes them. A shortcut whose target is another program (a copy of the app
moved, deleted or unpacked again elsewhere) is not this copy's: About's
button then updates it to this one.

**The programs' own icon.** `deusex-launcher.exe` carries the same drawing
as its own icon, for Explorer, a taskbar pin and Task Manager:

- It is `ports/windows-x86_64/win32/DXLauncher.ico`, packed as the Start
  menu's is (`src/core/ico.c`), and committed.
- `dxl-icon` (`tools/icon.c`, the host build's) makes it again when the
  drawing changes, `test_icon` failing until it is.
- DXEngine carries a copy of it.
- `dxl-cli.exe`, a console tool, has none.

## The game and the launcher

The engine is the launcher's child, started by its words, with no shell
between them (`src/core/engine_args.c`, `src/platform/win32/process.c`):

```
<app>/DXEngine.exe --no-launcher <game> --ini=<profile>/DeusEx.ini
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
| `DXL_LAUNCHER_FD` | the value of the handle of the engine's end of a named pipe, `\\.\pipe\dxl-line-<pid>-<n>`, the line between the two, whose other end the launcher keeps |
| `DXL_LAUNCHER_MARK_FD` | the values of the handles of the launcher's marks ([one start](#one-start)), `<mark>` or `<mark>,<playing>`, where the engine's `--version` has `launcher-mark`; DXEngine keeps them from what it starts in turn |
| `DXL_LAUNCHER_JOIN=1` | with DXController on, for an engine whose `--version` names `join-handback`: a join it cannot make is handed back ([DXController](#dxcontroller-and-multiplayer)) |

Of the launcher's handles the engine is given the line's, its output's and
the marks' alone, by the list `CreateProcessW` is given, as every program
the launcher runs is. Its words are quoted as `CommandLineToArgvW`, the
engine's, splits them.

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

The launcher waits on the line, a second start's pipe and the engine's
process, waking once a second besides.

**A stop** is `dxl-cli`'s console's Ctrl+C, Ctrl+Break or its closing
(`src/platform/win32/startup.c`):

- At its closing, the console's handler waits for the stop, as Windows ends
  the process when it returns.
- The GUI launcher says what its start says on the console it was started
  from, then lets go of it, its own as a GUI program started from cmd is.

Stopped, the launcher asks the engine to quit: `Quit` on the line, and
`WM_CLOSE` to its windows. It ends one still running 5 s later
(`TerminateProcess`, its code 0x40010004, which Recovery calls the
launcher's). DXEngine quits at its next frame, so only a stuck one is ended.

**A session's end** -- a sign-out, a shutdown or an update's restart -- is a
stop too:

- Windows gives their console events to no program that loads user32, as
  both of the launcher's do, but tells every top-level window. Each program
  keeps a hidden one, on a thread of its own, for the program's life
  (`src/platform/win32/startup.c`).
- It never holds the session up (`WM_QUERYENDSESSION` answered yes).
- At `WM_ENDSESSION` it stops the game and waits for the run's end, inside
  the 5 s Windows gives a program with no visible window before it ends it.
  A game that takes no notice is ended 2 s after the stop.
- Windows may end the game first, whose window takes no notice of the
  session's end. The run is recorded as the launcher's stop all the same,
  and `Running.ini` taken away, so the next start opens Home, not Recovery
  ([Recovery](#recovery)).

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
- **Taken away too** at a session's end on Windows, however the game ended
  (the owner's choice).
- **Left** by a screen no one answered, which is no quit: one whose window
  does not open. A stop after a run that was not clean opens no Recovery,
  the next start's to open.

### How the last run ended

Beside it, `LastRun.ini` (`src/core/lastrun.c`) says how the last run ended:

- its exit code, or what ended it: an exception's code by its name
  (0xC0000005, an access violation);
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
`Running.ini` is made. A launcher killed while the game plays, or a power
cut, leaves none: Recovery, Home and `dxl-cli` then say how that run ended
is not known, never the run before's end.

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

- **A run the launcher itself stopped** -- its window closed, the console's
  Ctrl+C or closing -- is said to be no fault of the game's, though its
  settings and last save may not have been written.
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
| `--print-command` | the engine's command line for the profile, as cmd.exe's lines: the folder, each variable set, the command as `CreateProcessW` is given it; nothing is run |
| `--import --game=<dir>` | a profile made from the install, nothing run; with `--mod=<dir>`, a mod's ([Mods](#mods)), named by `--profile=<id>` |
| `--play` | the start, with no Home |
| `--probe` | what this machine's GPU offers; with `--ini`, as an ini, as the window reads it |
| `--find` | the installs the first run's finder finds here, but `launcher.ini`'s: each folder, where it was found, its build or what is wrong with it |
| `--mods` | the mods Mods lists, of the install `--game=<dir>` names, else the profile's |
| `--servers[=<master>]` | the servers the master lists (333networks' when none is named) |
| `--unpack=<exe> --game=<dir>` | the game unpacked from GOG's offline installer, `setup_deus_ex_*.exe`, into `<dir>` |
| `--lan` | the servers on the local network |

What each of the longer ones prints:

- **`--probe`**: the Vulkan and OpenGL this machine offers, every GPU's
  Vulkan device by name, Windows having no OpenGL ES
  (`src/platform/win32/gpu_probe.c`: `vulkan-1.dll`, and WGL on a hidden
  window, on a thread a driver that hangs is left behind on).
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

`scripts/dx.sh test windows-x86_64` runs two sets of tests, each side by
side:

1. **The host build's tests**, headless, with no display, as linux-x86_64
   has them but for what is desktop Linux's alone: Lutris' database in the
   finder, and the GPU probe of Mesa's CPU drivers and its `test_gpu_probe`,
   which no Windows build has.
2. **The same cross-built for Windows**, under Proton's wine (Port Ex
   Machina's `scripts/wine.sh`, CMake's emulator), on an Xvfb of their own:
   `ports/windows-x86_64/port.sh`'s `port_test` starts it and ends it, on
   the development machine and on CI's runner alike. Wine maps windows as
   the tests run, one of them to see (`test_trash_win32`'s), and none opens
   on the display the shell has.

- **Each of the host's has a runtime folder of its own** (`XDG_RUNTIME_DIR`,
  set in `tests/test.h`), removed as it ends: a test's launchers leave no
  lock or channel in the user's.
- **A skip is never an "ok"**: a test, or a part of one (`SKIP_PART`), that
  this machine cannot run exits 77, a skip ctest shows, never an "ok" that
  ran less than it names, and only once its other checks pass. `dx.sh test`
  fails on a skip but those it is told of.

### Tests under Wine

Under Wine run all of them but the POSIX ones: `test_xdg`, `test_icon`,
`test_finder`, `test_desktop`, `test_desktop_mime_cache`, `test_trash` and
`test_ui_scripts`. Three differ there:

- `test_gamefiles`: without its four that fork a launcher -- one killed
  mid-game, one killed alone while its game plays, a link while it plays, a
  dedicated server that takes no hand-over -- and with two of Windows' own:
  - a sign-out while the game plays, told to the hidden window: the run
    recorded as stopped, `Running.ini` taken away;
  - `dxl-cli` ended alone by `TerminateProcess` while its game plays: each
    start exits 5, no second game, and once the game ends Recovery.
- `test_play`: with the handles of the marks the game is given in place of
  its two of POSIX's alone (the mark's descriptor, a helper that outlives
  the game).
- `test_cli`: without its two of POSIX's alone (a master's refusal, a
  server's lines caught as it answers).

Windows' own run there besides:

- `test_folders_win32`: the Known Folders, Saved Games made where it is
  missing, and `DXL_HOME`'s.
- `test_finder_win32`: the finder's Windows places, with a home given and
  the registry's, read from a key of the test's own in theirs
  (`DXL_FINDER_KEYS`).
- `test_desktop_win32`: the Start menu's shortcuts and their icon in a
  folder of its own (`DXL_START_MENU`) and `deusex://`, each gone again.
- `test_trash_win32`: the Recycle Bin, several at once all or none, one that
  stops part way said, its question's owner the window, and the Recycle Bin
  off by the policy or by the drive's own setting, or smaller than what is
  to go, taking nothing, what is there deleted for good on a yes alone.
- `test_instance_win32`: the hand-over's pipe: a line while it waits and
  after one, a start that says nothing, one come and gone before its first
  wait, a mark and a pipe that refuse the start.

### Tests of the files and the command line

- `test_ini`: an ini loaded and saved in the game's format byte for byte.
  - CR LF, blank lines, repeated keys;
  - 8-bit text Latin-1 and UTF-16 kept, as the engine reads and writes them,
    and a path past Latin-1 written UTF-16;
  - the text to its first NUL, and each line read as the original's reader
    takes it;
  - a symbolic link written where it leads, made there when it is not there
    yet, where Windows lets the test make one, in its developer mode.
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
- `test_bigscreen`: when the big screen is wanted, by the setting, the
  environment and `--big-screen`.

### Tests of the game, its installs and its packages

- `test_gamedb`: SHA1 by FIPS 180's examples, the engine's builds and
  1112fm's packages.
- `test_install`: what makes an install, in the odd cases a copy leaves, an
  unknown exe beside 1112fm's packages, others' and none, and a file of 2
  GiB and more there, its size whole.
- `test_vdf`: Steam's KeyValues files, blocks nested past 32 refused.
- `test_finder`: the host's places, desktop Linux's, in homes it makes up,
  and a copy of an unknown exe listed by its packages.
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
- `test_profile`: imports from a fake install, read-only on POSIX, which it
  leaves as it was, and makes, lists and copies profiles. Then an import
  that fails on a save it cannot read (on POSIX), one cancelled, one after
  another killed half-way and a profile whose `profile.ini` cannot be
  written.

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

- `test_settings`: the settings table's rows through each codec, both
  generations of the system ini, the sizes, the next run's words,
  `Settings.json` and the renderer where it names none, the GPU row, the
  presets and a new profile's defaults.
- `test_engine_settings`: the engine's `Settings.json`, a file it cannot
  read replaced, a `Device` written only as one is chosen.
- `test_engine_sections`: the keys written, each as the engine reads its
  retail one.
- `test_renderers`: the renderers the probe and the engine's build offer,
  the probe's answer through its ini and back, every GPU's name in it, and
  the PowerVR's anti-aliasing lock.
- `test_keys`: the key names, bindings and their reset.
- `test_bindings`: the controller's layouts, labels and actions.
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
  cancelled and failed.
- `test_shell_unpack`: GOG's installer in a folder the system's dialog
  shows.
  - Its page, the game unpacked beside it and Your profile next, and a
    folder with neither no game.
  - Another folder... taking the game into an empty folder or into a
    `Deus Ex` in a full one, the installer in `--game`'s folder unpacked
    there and no other, and Back to the page that offered it.
- `test_shell_browse`: the master server Multiplayer asks, at the profile's
  port.
- `test_shell_folders`: the folder browser's list, read at once or handed to
  the window's worker, an answer for a folder left since dropped.
- `test_shell_profiles`: Profiles' rows past the most it lists, the first by
  id and the one in use always among them; a delete asked again where no
  trash can be made, its yes deleting that folder for good (on POSIX).
- `test_shell_cuts`: text the screens cut to a length, a profile's name past
  it, cut at a whole UTF-8 character.

### Tests of the network

- `test_gamespy`: the master's and the servers' words, the challenge's
  answer against the original's own.
- `test_servers`: a server's answer, the sort, the filters (on this network
  among them), the join URL and the favourites.
- `test_cli`: `dxl-cli`'s look, each server printed as it answers, and
  others' text, there and in the log, with no control character a terminal
  acts on.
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

- `test_desktop`: the app menu's entry, its `Exec` quoted as the spec has
  it, and the `deusex://` links it takes.
- `test_desktop_mime_cache`: those links in the MimeType cache, skipped
  where the desktop has no `update-desktop-database`.
- `test_trash`: folders put in a scratch trash.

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
| `test_ui_text` too | the window's fit to its display: its smallest within the room; moved to a display of another scale, its size in dp, about its centre and within the work area, on a window of SDL's offscreen driver |
| `test_ui_input` | the keyboard, the mouse and virtual pads with an Xbox's, a DualSense's and a Switch Pro's ids |
| `test_ui_controls` | the controls and the on-screen keyboard, an input method's composition drawn at a field's caret and a toggle held as it is among them |
| `test_ui_audio` | the sound, on SDL's dummy output |
| `test_ui_thumbs` | the thumbnails |
| `test_icon`, on the host | the Windows programs' icon file against the drawing: its pixels, not the bytes of SDL's PNG encoder |

### Every page drawn

`dxl-shots` (`tools/shots.c`) draws every page and dialog, each settings
page too, from states it makes up in a scratch home:

- at 1280x720, 1280x800, 1920x1080, 2560x1440 at 1.5, 3840x2160 at 2 and
  960x600, and on the big screen at 1920x1080 and 1280x800;
- with the keyboard, the mouse and four virtual pads. 3840x2160's test the
  keyboard's alone, the same pages as 1920x1080's at four times the pixels.

It fails on any diagnostic of the kit's: a label cut short, focusables on
one another or off the window (`test_ui_shots_*`). It fails too on an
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
Recovery, and a second start handed over are run that way.

`test_ui_scripts` runs `tests/ui/`'s, each to its end and the launcher's
exit, whose status it checks, and reads what they changed:

- **Headless**, on SDL's offscreen window (its OpenGL by Mesa's surfaceless
  EGL, llvmpipe on a runner), each script's window opened and drawn as on a
  desk. The desk's display is used only for `DXL_UI_ON_DESK=1`, to watch
  one.
- **In groups** ctest runs side by side (`tests/CMakeLists.txt`'s
  `DXL_UI_GROUPS`, checked to name each of its tests once). The big screen's
  alone holds the screen.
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
| `first_run`, `first_run_defaults` | make a profile from nothing, a controller connected, with Your profile's choices made and as they come |
| `make_waits` | Make the profile pressed before the GPU's probe answered, then Back, which leaves the press behind: one profile made, as it comes, the game's own buttons with no controller connected |
| `unpack` | finds GOG's installer of a stand-in game in `~/Downloads`, unpacks the game beside it, into `Deus Ex`, and makes the profile from it |
| `unpack_given` | the installer alone in `--game`'s folder: the focus stays on it as the finder lists the folder, and the game is unpacked into that folder |
| `settings_roundtrip` | changes a row of each kind on each page, and finds each in its file as its reader takes it, a value outside its slider's range as it was, no renderer named where none was chosen, and the next run's words on that run |
| `settings_kept` | leaves Settings on a `Settings.json` edited by hand that neither reads, a comma before a close, and finds it kept beside the new one, and said |
| `defaults_wait` | takes Graphics back to the defaults before the probe has answered, a probe that finds no GPU driver, and finds the software renderer in `Settings.json` |
| `recovery` | goes from a crash to Recovery's log, the next run in a window and another renderer, the probe's answer a machine of Vulkan and OpenGL ES, whatever this one is; finds those on the next run alone, the renderer another than the profile's |
| `engine_and_game` | starts with an engine this system cannot start, puts another in its place from Home, and the game's folder from Settings |
| `recovery_engine`, `graphics_engine` | start with such an engine at Recovery, after a run's `Running.ini`, and at `-changevideo`'s Graphics, whose play key and Play start nothing |
| `graphics_then_home` | leaves that Graphics by Esc for Home and opens Settings from there, its Done, not Play, which that Graphics alone has |
| `graphics_play` | plays that Graphics by F5 |
| `remap_pad` | binds three buttons of a virtual Xbox pad, two found by pressing or pulling them, and finds the bindings in `User.ini` |
| `remap_pad` too | maps that pad with the wizard its own confirm opened, and a controller SDL has no mapping for, its trigger resting at the top and first read before it was; finds the mappings in `gamecontrollerdb.txt` and in the engine's environment |
| `padwizard_pad_only` | maps a controller SDL has no mapping for from the controller alone, a step skipped and gone back to and the sticks skipped by face buttons held, cancels another so, and finds the mapping in `gamecontrollerdb.txt` |
| `pad_test` | tries a virtual pad, whose buttons move nothing of the window until its back is held |
| `profiles` | makes a profile, duplicates one, renames and deletes the copy to the trash, and uses the first again |
| `mods` | makes a made-up mod's profile from Mods, and finds its paths, its settings and its save in it |
| `continue` | starts the game on the latest save from Home, the save's URL on the engine's command line |
| `saves_load` | starts it on a save from Saves, likewise |
| `saves_delete` | deletes one, of the saves the test writes alone, none of the install's, found in the trash |
| `shots` | shows a shot whole and deletes it, found in the trash |
| `big_screen` | is offered the big screen on a pad's first press, an A that does not play, and stays as it is; switches it by F11; then has it Always on Settings' Launcher page, and finds the two in `launcher.ini` |
| `big_screen_switch` | is offered it and switches to it |
| `big_screen_handover` | is put on it by a second start, made once the script has run its `big off` |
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
| `System/DeusEx.exe`, in the game's folder, its settings in the game's `DeusEx.ini` and `User.ini` | An app of its own; the settings, saves and shots in a profile in the user's own folders | Nothing written to the game's folder but an ini the line names; more than one way to play one install |
| The launcher and the engine one process, which stays for the game's run | The engine a child, started by its words, which the launcher waits on, marked running to its end | The engine is a program of its own; started by its words, a quoted word in the command line arrives whole |
| The CD check | Dropped; an install is checked by `DeusEx.exe`'s build and the files the engine needs | No disc to wait for |
| The setup wizard's pages, Win32 dialogs of a fixed size | A window of pages of its own, laid out in dp, for the keyboard, the mouse and a pad | The desktop's screens, from a laptop's to a television's, and pads |
| The renderer page, the first run's and `-changevideo`'s: the drivers installed | Settings' Graphics page: the engine's renderers that run here, and its other drawing settings; `-changevideo` opens it, and its Done plays | The engine's renderers are its own; the probe says which run on this machine |
| Safe mode's eight flags, for a relaunch | Four of them, `-nosound`, `-nohard -noddraw`, `-defaultres` and `-nojoy`, for the run Play starts next | Of the others, `-no3dsound` and the processor box (MMX, KNI, K6) name what the engine does not use; `-nohard` alone, which the engine takes (its software device), and Reset, which deletes the ini and is no flag, are not offered |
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

- **LCORE.46**: under a locale whose decimal point is not `.`, a number of
  128 bytes or more in an ini is read by its first 127 bytes alone. No ini
  of the game's or of a player's holds one.
