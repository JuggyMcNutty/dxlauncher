# PortMaster handhelds, aarch64 -- sourced by scripts/dx.sh. See README.md.
PORT_DESC="PortMaster handhelds, aarch64 (cross-built): the package deusex"
PORT_ENGINE=1

# The device to deploy to: the Smart Pro's address and spruceOS's login by
# default; DEVICE, DEVICE_USER and DEVICE_PASS name another. DEVICE_PORTS is
# its ports folder, found over SSH when not given (pm_ports).
DEVICE="${DEVICE:-192.168.1.211}"
DEVICE_USER="${DEVICE_USER:-spruce}"
DEVICE_PASS="${DEVICE_PASS:-happygaming}"
DEVICE_PORTS="${DEVICE_PORTS:-}"

# One toolchain for the launcher and the engine: linux-aarch64's, Godot's
# Buildroot SDK, GCC 13.2 on glibc 2.28, pinned by our own SHA256 (its
# release publishes none).
A64_SDK=aarch64-godot-linux-gnu_sdk-buildroot-2023.08.x-4
A64_SDK_URL=https://github.com/godotengine/buildroot/releases/download/godot-2023.08.x-4/aarch64-godot-linux-gnu_sdk-buildroot.tar.bz2
A64_SDK_SHA256=d7b673823e8078ac70ffa202b4471356eca360b80960c6d1a722af0c03aea29d

# The game's folders a player copies into gamedata, as Android's port sends them.
PM_GAME_FOLDERS="Help Maps Music Sounds System Textures"

port_deps() {
    dx_fetch_buildroot "$A64_SDK" "$A64_SDK_URL" "$A64_SDK_SHA256" 2.28
    dx_fetch_src "$SRC/cmake/deps.lock" sdl3 freetype sdl3_ttf xmp_lite sqlite dxcontroller
    "$PORT_DIR/fetch-sysroot.sh" "$@"
}

# pm_tree <out>: the package as PortMaster installs it, from the staged app
# ($APP): <out>/Deus Ex.sh, and <out>/deusex/ with the launcher as
# deusex.aarch64 (PortMaster's name for a port's program), the engine and
# dxl-cli under their own (the launcher starts them by name), package/'s
# port.json, gameinfo.xml and screenshot, its README.md as deusex.md (as
# PortMaster's published packages have it), and licenses/.
pm_tree() {
    local out="$1" d="$1/deusex" pkg="$PORT_DIR/package" f
    rm -rf "$out"
    mkdir -p "$d"
    cp -a "$APP/." "$d/"
    mv "$d/deusex-launcher" "$d/deusex.aarch64"
    cp "$pkg/Deus Ex.sh" "$out/"
    cp "$pkg/port.json" "$pkg/gameinfo.xml" "$d/"
    cp "$pkg/README.md" "$d/deusex.md"
    for f in screenshot.jpg cover.jpg; do
        [ ! -f "$pkg/$f" ] || cp "$pkg/$f" "$d/"
    done
    pm_licenses "$d/licenses"
}

# pm_licenses <dir>: one LICENSE.<part>.txt for each part shipped, each from
# its upstream source, as PortMaster-New asks.
pm_licenses() {
    local l="$1" lock="$SRC/cmake/deps.lock" src="$DX_DEPS/cache/src" file f
    lic() {   # <deps.lock name> <file in its archive> <part>
        file="$(awk -v n="$1" '$1 == n { print $3 }' "$lock")"
        tar -xOf "$src/$file" "${file%.tar.*}/$2" > "$l/LICENSE.$3.txt"
    }
    mkdir -p "$l"
    cp "$SRC/LICENSE" "$l/LICENSE.DXLauncher.txt"
    cp "$DX_ENGINE/LICENSE.md" "$l/LICENSE.DXEngine.txt"
    lic sdl3     LICENSE.txt  SDL3
    lic sdl3_ttf LICENSE.txt  SDL3_ttf
    lic freetype LICENSE.TXT  FreeType
    lic freetype docs/FTL.TXT FreeType-FTL
    lic xmp_lite README       libxmp-lite
    # SQLite is in the public domain: its blessing, as sqlite3.h opens with it
    file="$(awk '$1 == "sqlite" { print $3 }' "$lock")"
    unzip -p "$src/$file" "${file%.zip}/sqlite3.h" | sed -n '1,/^\*\{10,\}/p' > "$l/LICENSE.SQLite.txt"
    cp "$APP/data/dxcontroller/COPYING" "$l/LICENSE.DXController.txt"
    for f in "$APP"/data/fonts/OFL-*.txt; do
        cp "$f" "$l/LICENSE.$(basename "$f" .txt | sed 's/^OFL-//').txt"
    done
}

# pm_ports: the device's ports folder, DEVICE_PORTS or the first of the
# firmwares' that is there (spruceOS's; ArkOS's and dArkOS's; ROCKNIX's and
# AmberELEC's; Knulli's).
pm_ports() {
    if [ -n "$DEVICE_PORTS" ]; then echo "$DEVICE_PORTS"; return 0; fi
    dx_ssh 'for d in /mnt/SDCARD/Roms/PORTS /roms/ports /storage/roms/ports /userdata/roms/ports; do
                [ -d "$d" ] && { echo "$d"; exit 0; }
            done; exit 1' || die "no ports folder found on $DEVICE: give it, DEVICE_PORTS=<folder>"
}

# pm_game_tree <out>: the game's own folders (PM_GAME_FOLDERS) from the
# gamefiles/ beside the repositories, as hard links, as Android's deploy
# makes them: not the IDA databases, logs or the engine's own inis there.
pm_game_tree() {
    local out="$1" g="$DX_ROOT/gamefiles" d
    [ -f "$g/System/DeusEx.u" ] || die "no Deus Ex in $g (no System/DeusEx.u)"
    rm -rf "$out"
    for d in $PM_GAME_FOLDERS; do
        mkdir -p "$out/$d"
        find "$g/$d" -maxdepth 1 -type f ! -name '*.i64' ! -name '*.id[012]' ! -name '*.nam' \
            ! -name '*.til' ! -name '*.log' ! -name 'DXE-*.ini' ! -name '*.crash-*' \
            -exec cp -l {} "$out/$d/" \;
    done
}

#   scripts/dx.sh deploy portmaster [--no-engine] [--game]
#
# Lays the package out (pm_tree) and sends deusex/ with dx_ssh_sync into the
# device's ports folder -- changed files only, the device's earlier copies
# kept in deusex/.prev-<date-time>, every file verified -- and Deus Ex.sh
# beside it. --game sends the game's folders too, into deusex/gamedata
# (pm_game_tree: some 750 MB the first time). The player's conf/ is never
# touched. Start it from the device's Ports list.
port_deploy() {
    local game=0 skip=() ports
    while [ $# -gt 0 ]; do
        case "$1" in
            --no-engine) skip+=(./DXEngine ./DXEngine.pk3); shift ;;
            --game)      game=1; shift ;;
            *)           die "unknown option: $1" ;;
        esac
    done
    ports="$(pm_ports)"
    pm_tree "$BUILD/pm"
    say "deploying to $DEVICE_USER@$DEVICE:$ports ..."
    dx_ssh_sync "$BUILD/pm/deusex" "$ports/deusex" ${skip[@]+"${skip[@]}"}
    dx_ssh "cat > '$ports/Deus Ex.sh'" < "$BUILD/pm/Deus Ex.sh"
    if [ "$game" = 1 ]; then
        pm_game_tree "$BUILD/game-push"
        dx_ssh_sync "$BUILD/game-push" "$ports/deusex/gamedata"
        rm -rf "$BUILD/game-push"
    fi
    say "done: start Deus Ex from the device's Ports list; its log is $ports/deusex/log.txt"
}

# scripts/ci.sh package portmaster: the package laid out (pm_tree), checked
# against PortMaster-New's rules (tools/pm-check.sh), and zipped as
# PortMaster's own packages are, Deus Ex.sh and deusex/ at its top.
port_package() {
    local zip="$BUILD/DX-portmaster.zip"
    pm_tree "$BUILD/pm"
    "$PORT_DIR/tools/pm-check.sh" "$BUILD/pm" || return 1
    rm -f "$zip"
    (cd "$BUILD/pm" && cmake -E tar cf "$zip" --format=zip "Deus Ex.sh" deusex)
    printf '%s\n' "$zip"
}

#   scripts/dx.sh profile portmaster [seconds] [label] [turn] [map]
#
# The Smart Pro's alone: runs tools/profile-map.sh on it (its arguments; the
# engine there must be a `tools/perf/perf.sh on` build) and prints its
# summary. The script is copied over every time: the device's /tmp does not
# survive a reboot. The whole log comes back as
# build/portmaster/profile/perf-<label>.log. SHOT, SAMPLE and DXE_PERF_DETAIL
# pass through; with SHOT the screen comes back as fb-<label>.png beside it
# (needs ImageMagick), with SAMPLE=1 the CPU samples as samples-<label> and
# samples-<label>.maps, for tools/perf/sample-report.py, with the engine that
# made them as samples-<label>.engine: a sample is an address in one
# particular build.
port_profile() {
    local label="${2:-run}" out="$BUILD/profile" game
    game="$(pm_ports)/deusex"
    mkdir -p "$out"
    dx_ssh "mkdir -p /tmp/dxl-test && cat > /tmp/dxl-test/profile-map.sh && chmod +x /tmp/dxl-test/profile-map.sh" \
        < "$PORT_DIR/tools/profile-map.sh"
    dx_ssh "SHOT='${SHOT:-}' SAMPLE='${SAMPLE:-}' DXE_PERF_DETAIL='${DXE_PERF_DETAIL:-}' /tmp/dxl-test/profile-map.sh $*"
    dx_ssh "cat /tmp/dxl-test/perf-$label.log" > "$out/perf-$label.log" && say "log: $out/perf-$label.log"
    if [ "${SAMPLE:-}" = 1 ]; then
        dx_ssh "cat /tmp/dxl-test/samples-$label" > "$out/samples-$label" &&
            dx_ssh "cat /tmp/dxl-test/samples-$label.maps" > "$out/samples-$label.maps" &&
            say "samples: $out/samples-$label (tools/perf/sample-report.py)"
        local ran staged
        ran=$(dx_ssh "md5sum '$game/DXEngine'" | awk '{ print $1 }')
        staged=$(md5sum "$APP/DXEngine" | awk '{ print $1 }')
        if [ -n "$ran" ] && [ "$ran" = "$staged" ]; then
            cp "$APP/DXEngine" "$out/samples-$label.engine" && say "engine that ran: $out/samples-$label.engine"
        else
            say "warning: the device's engine is not the staged build -- symbolise with the build that ran"
        fi
    fi
    if [ -n "${SHOT:-}" ]; then
        dx_ssh "cat /tmp/dxl-test/fb-$label.gz" | gunzip -c 2>/dev/null | head -c $((1280 * 720 * 4)) > "$out/fb-$label.bgra" || true
        if command -v magick >/dev/null; then
            magick -size 1280x720 -depth 8 "bgra:$out/fb-$label.bgra" -alpha off "$out/fb-$label.png" &&
                rm -f "$out/fb-$label.bgra" && say "screen: $out/fb-$label.png"
        else
            say "screen (raw BGRA, 1280x720): $out/fb-$label.bgra"
        fi
    fi
}
