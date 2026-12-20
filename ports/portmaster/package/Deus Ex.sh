#!/bin/bash

XDG_DATA_HOME=${XDG_DATA_HOME:-$HOME/.local/share}

if [ -d "/opt/system/Tools/PortMaster/" ]; then
  controlfolder="/opt/system/Tools/PortMaster"
elif [ -d "/opt/tools/PortMaster/" ]; then
  controlfolder="/opt/tools/PortMaster"
elif [ -d "$XDG_DATA_HOME/PortMaster/" ]; then
  controlfolder="$XDG_DATA_HOME/PortMaster"
else
  controlfolder="/roms/ports/PortMaster"
fi

source "$controlfolder/control.txt"
[ -f "${controlfolder}/mod_${CFW_NAME}.txt" ] && source "${controlfolder}/mod_${CFW_NAME}.txt"
get_controls

GAMEDIR="/$directory/ports/deusex"
DATADIR="$GAMEDIR/gamedata"

cd "$GAMEDIR"
> "$GAMEDIR/log.txt" && exec > >(tee "$GAMEDIR/log.txt") 2>&1

if [ -z "$(find "$DATADIR" -maxdepth 2 -ipath "$DATADIR/system/deusex.u" 2>/dev/null)" ] &&
  [ -z "$(find "$DATADIR" -maxdepth 1 -ipath "$DATADIR/setup_deus_ex*.exe" 2>/dev/null)" ]; then
  pm_message "Game data is missing. Copy the System, Maps, Music, Sounds, Textures and Help folders of Deus Ex (GOG) into ports/deusex/gamedata, or GOG's installer of it, setup_deus_ex_*.exe, for DXLauncher to unpack there."
  exit 1
fi

# DXLauncher's profiles, saves and logs; the device's sticks, for the
# controller layout of a pad with fewer than two
export DXL_HOME="$GAMEDIR/conf"
export DXL_PAD_STICKS="${ANALOG_STICKS:-2}"
export LD_LIBRARY_PATH="$GAMEDIR/libs.aarch64${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"

chmod +x "$GAMEDIR/deusex.aarch64" "$GAMEDIR/DXEngine" "$GAMEDIR/dxl-cli"

$GPTOKEYB2 "DXEngine" &
pm_platform_helper "$GAMEDIR/deusex.aarch64" >/dev/null

./deusex.aarch64 --game="$DATADIR"

pm_finish
