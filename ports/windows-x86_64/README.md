# Port: Windows x86_64

DXLauncher and the engine for Windows 10 (1903) or newer on x86_64. They
are built by llvm-mingw on the Linux PC the other ports are built on, and
run there under Proton's wine and on Windows 11 in a virtual machine.

## Status

The launcher is DXLauncher, linux-x86_64's on Windows' own calls
([`docs/LAUNCHER.md`](../../docs/LAUNCHER.md)), the engine DXEngine's
Windows build beside it. Both build warning-free and play the game on
Windows and under Wine ([verified](#verified)).

## Build and run

On the build machine, with the tools linux-x86_64's build needs:

```sh
scripts/dx.sh deps  windows-x86_64   # llvm-mingw, the sources, SDL3, the Wine prefix
scripts/dx.sh build windows-x86_64   # launcher, then engine
scripts/dx.sh test  windows-x86_64   # the host build's tests, then Windows' under Wine
scripts/dx.sh stage windows-x86_64   # build/windows-x86_64/app, and the same as a zip beside it
scripts/dx.sh run   windows-x86_64 [--fresh] [-- <the launcher's words>]
```

- **`run`** starts the staged `deusex-launcher.exe` under Proton's wine,
  in the port's own prefix (`build/windows-x86_64/prefix`). The game is
  the `gamefiles/` beside the repositories, by Wine's name for them
  (`Z:\...`): nothing is copied into the game's folder.
- **`--fresh`** gives it a scratch home instead,
  `build/windows-x86_64/fresh-home`, emptied first.
- **On Windows**, the zip's one folder, `DXLauncher`, goes wherever the
  user may write. Nothing is installed, and About's button puts it in the
  Start menu ([the app menu](../../docs/LAUNCHER.md#the-app-menu)).

## What differs from linux-x86_64

The port's files, each Windows':

- **`toolchain.cmake`**: llvm-mingw 20261006 (Clang and LLD 23.1.3,
  mingw-w64 on the UCRT), its pin and SHA256 in `port.sh`.
  - It links statically, so the programs need none of its DLLs.
  - The PE headers say Windows 10 as the OS version and 6.0 as the
    subsystem's. Windows starts no program whose subsystem version is
    above 6.2, and `scripts/check-abi.sh` refuses one.
  - The tests' emulator is Port Ex Machina's `scripts/wine.sh`.
- **`port.cmake`**:
  - The floor, Windows 10 1903 (`DXL_PORT_WINDOWS_MIN`). After each build
    `scripts/check-abi.sh --windows` holds the programs to Windows 10 by
    their PE headers, and to the DLLs they may import, by name: Windows'
    own, the UCRT's and the engine's `OpenAL32.dll`. It does not check
    the functions imported; 1903 is the manifest's UTF-8 code page.
  - SDL3, FreeType, SDL3_ttf and libxmp-lite, built in from
    `cmake/deps.lock`'s sources.
  - Each program's resources (`win32/`).
- **`engine.cmake`**: the engine, with
  - its SDL3 window, static, the one the launcher asks for, and Windows'
    own beside it;
  - its Vulkan, OpenGL, D3D11 and software devices;
  - OpenAL Soft as `OpenAL32.dll`.
- **`port.sh`**:
  - `deps` fetches llvm-mingw, checked by a C and a C++ program that must
    import none of its DLLs, then the sources of what is built in and
    DXController's release zip. It builds the engine's SDL3, the
    launcher's version, static, into `deps/prefix/windows-x86_64`, and
    makes the Wine prefix.
  - `stage` adds the notices the programs' runtimes and OpenAL Soft ask
    for, in `licenses/`, and zips the app.
  - `run` and `test` go under Wine.
- **`win32/`**:
  - the programs' manifest: run as the user, Windows 10's, the UTF-8 code
    page, each monitor's own DPI, long paths;
  - their resource scripts, with their versions;
  - the launcher's icon, `DXLauncher.ico`, which `dxl-icon` makes again
    when the drawing changes
    ([the app menu](../../docs/LAUNCHER.md#the-app-menu)).

**The UTF-8 code page** lets the C library's narrow calls take UTF-8, as
every path above the platform is kept: it is what needs 1903.

**The renderers offered** are Vulkan, OpenGL and Software
([the renderers](../../docs/LAUNCHER.md#settings)):

- The engine's D3D11 device is built but not offered.
- Nor are linux-x86_64's renderers on Mesa's CPU drivers, lavapipe and
  llvmpipe. The probe takes them for no GPU, as the engine does, so a
  machine with only them begins on Software.

## Verified

What is run, and on what: under Wine on the build machine, and on Windows
11 in a virtual machine.

### Under Wine

Proton-CachyOS 11.0's wine (`wine-11.0 (CachyOS)`), in the development
container on Arch Linux, on the desktop's Xwayland (KDE Plasma on
Wayland), AMD Radeon 780M under Mesa's RADV and radeonsi:

- `scripts/dx.sh test windows-x86_64`: the tests under Wine, Windows' own
  among them, on an Xvfb of their own
  ([how it is tested](../../docs/LAUNCHER.md#how-it-is-tested)).
- The window, driven by a UI script from a fresh home: the first run on
  `gamefiles/` to Home, and Play, the engine on Vulkan to a clean end.
- `dxl-cli`:
  - a profile imported and played to `ready`;
  - a second start's map forwarded and opened by the engine;
  - Ctrl+C a `Quit` on the line and a clean end, `LastRun.ini` clean;
  - the engine ended by `taskkill /F`, its run not clean, and the next
    start at Recovery.
- The engine, by the harness's proving runs
  ([a Windows build](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/DEVELOPMENT.md#a-windows-build)):
  - Liberty Island on Vulkan, its shots within 0.16% of linux-x86_64's
    build by RMSE on the same device, on OpenGL within 0.09%, in its SDL3
    window and in Windows' own;
  - D3D11 through Proton's DXVK, in both, its HLSL compiled by Wine's own
    `d3dcompiler_47`;
  - a dedicated server's `RELAUNCH` started again by the engine itself.
- `dxl-cli --probe`: Vulkan (RADV) and OpenGL found.

### On Windows 11

Microsoft's evaluation image, 10.0.26300, in a virtual machine under KVM
([the machine](https://github.com/JuggyMcNutty/port-ex-machina/blob/main/docs/DEVELOPMENT.md#dependencies)).
It has no GPU, so the engine draws with the software device:

- The programs start: `deusex-launcher.exe`, `dxl-cli.exe` and
  `DXEngine.exe` each answer `--version`.
- Play starts the game, its sound following the system's default output
  as that is switched during play.
- A sign-out and a restart during play: the run recorded as stopped, no
  `Running.ini` left, the next start at Home.
- A launcher run as administrator and a second start that is not: the
  second goes on beside it, `launcher.log` saying why, no Recovery.
- A profile deleted where the Recycle Bin does not take it -- the drive's
  bin off, by its own setting or the policy, or a folder bigger than the
  bin: the launcher's question names each such folder, and its yes
  deletes those for good, the rest to the bin.
- The window moved between displays at 200% and 100%: fitted to each,
  about its centre, within the work area.
- The engine started from Explorer without its `DXEngine.pk3`: the error
  in a message box. `DXEngine.exe --help` at a `cmd` prompt: the options
  printed there.
- GOG's offline installer of the game, 1.112fm, in the user's
  `Downloads`, by a UI script: The game lists it; Unpack the game puts
  its 290 files in `Deus Ex` beside it on NTFS in 5 s, each the same
  bytes as linux-x86_64's unpack of it; the profile is made from them.

### Untried on Windows itself

- Windows' own Vulkan and OpenGL drivers, the virtual machine having no
  GPU.
- D3D11 on a real `d3dcompiler_47`.
- The timer's resolution the engine asks for (`timeBeginPeriod`).
- Sharing violations on a rename.
- SmartScreen and Defender on unsigned programs.
- A restore from the Recycle Bin.
- Paths past `MAX_PATH`.
- A second start bringing the window or the game to the front past
  Windows' foreground lock.
- A real Steam's, GOG's or installer's registry keys.
- A refused connect on Windows 10 1903 and 1909, the port's floor, before
  WSAPoll's fix in 2004 (the tests' Wine answers either way).
- The console's code page put back, which needs the console a cmd.exe
  gives, where under Wine the tests have none.

## Gotchas

What Wine does on the build machine, and how the port's scripts meet it:

- **Wine on Wayland**: the programs run on Xwayland, `WAYLAND_DISPLAY`
  unset (Port Ex Machina's `dx_wine_run`). The prefix is the port's own,
  made by `dx_wine_ready` with no Mono or Gecko and vkd3d's libraries
  copied in, which Proton's wined3d needs and a bare prefix lacks.
- **Wine's Recycle Bin is the desktop's trash**:
  - The tests' goes to a scratch one (`XDG_DATA_HOME`, `port.sh`'s
    `port_test`), named by the same path as the prefix (`DX_WINEPREFIX`).
  - Wine moves a folder into the trash by a rename, which fails between
    two mounts of one disk (a container's `/home` and
    `/run/host/var/home`). Its shell then asks whether to delete the
    folder outright, and `test_trash_win32` waits for ever on that
    question.
- **Several Wine programs started at once** can race to start Wine's
  server and the prefix's services, and a test then waits for ever.
  `port_test` starts them first, keeps the server up through the tests
  and takes it down after (`wineserver -k`), as a pipe from the tests,
  CI's log among them, would wait for them for ever.
- **Wine's crash dialog** holds a program that crashed until someone
  closes it. The tests' prefix has it off (`WineDbg`'s `ShowCrashDialog`
  0), so a test that crashes fails with its output, and ctest gives none
  more than ten minutes.
- **`wine` leaves a program it started running when killed**
  ([`start.exe`](https://github.com/JuggyMcNutty/DXEngine/blob/main/docs/DEVELOPMENT.md#a-windows-build)):
  kill the program itself.
- **Proton-CachyOS Latest moves** when Proton updates; `DX_PROTON` names
  another build.
