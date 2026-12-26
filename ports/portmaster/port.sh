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
    dx_fetch_src "$SRC/cmake/deps.lock" sdl3 freetype sdl3_ttf xmp_lite sqlite dxcontroller lzma_sdk zlib
    "$PORT_DIR/fetch-sysroot.sh" "$@"
}

# pm_tree <out>: the package as PortMaster installs it, from the staged app
# ($APP): <out>/Deus Ex.sh, and <out>/deusex/ with the launcher as
# deusex.aarch64 (PortMaster's name for a port's program), the engine and
# dxl-cli under their own (the launcher starts them by name), package/'s
# port.json, gameinfo.xml, screenshot and README.md (its name in a testing zip:
# PortMaster-New's own build renames it deusex.md), and licenses/.
pm_tree() {
    local out="$1" d="$1/deusex" pkg="$PORT_DIR/package" f
    rm -rf "$out"
    mkdir -p "$d"
    cp -a "$APP/." "$d/"
    mv "$d/deusex-launcher" "$d/deusex.aarch64"
    cp "$pkg/Deus Ex.sh" "$out/"
    cp "$pkg/port.json" "$pkg/gameinfo.xml" "$pkg/README.md" "$d/"
    # Its sources by commit: the trees built, the mod's release (deps.lock)
    local launcher engine dxc
    launcher="$(git -C "$SRC" rev-parse --short=8 HEAD)"
    [ -z "$(git -C "$SRC" status --porcelain --untracked-files=no)" ] || launcher="$launcher-dirty"
    engine="$(git -C "$DX_ENGINE" rev-parse --short=8 HEAD)"
    [ -z "$(git -C "$DX_ENGINE" status --porcelain --untracked-files=no)" ] || engine="$engine-dirty"
    dxc="v$(awk '$1 == "dxcontroller" { print $2 }' "$SRC/cmake/deps.lock")"
    sed -i -e "s/{{LAUNCHER}}/$launcher/g" -e "s/{{ENGINE}}/$engine/g" -e "s/{{DXCONTROLLER}}/$dxc/g" "$d/README.md"
    for f in screenshot.jpg cover.jpg; do
        [ ! -f "$pkg/$f" ] || cp "$pkg/$f" "$d/"
    done
    # The folder the player copies the game into, with a note of what goes in
    # it, port.json's inst: PortMaster-New's repository, git's, keeps no empty
    # folder, and PortMaster's checker names the note so (pmcheck,
    # files.data-folder). Without it a player takes data/, DXLauncher's, for it
    mkdir -p "$d/gamedata"
    python3 -c 'import json, sys, textwrap; print(textwrap.fill(json.load(open(sys.argv[1]))["attr"]["inst"], 78))' \
        "$pkg/port.json" > "$d/gamedata/PUT_GAME_FILES_HERE.txt"
    pm_licenses "$d/licenses"
    # Every notice in licenses/, as PortMaster-New asks: the engine's, split
    # there by part, and the launcher's list of what it builds in
    rm -f "$d/DXEngine-LICENSE.md"
    mv "$d/THIRD-PARTY.md" "$d/licenses/THIRD-PARTY.DXLauncher.md"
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
    # DXEngine's LICENSE.md, a "## License for <path>" section for each part
    # it builds in: one file each, named by the path's last word
    awk -v l="$l" '
        /^## License for / {
            name = $0; sub(/^## License for /, "", name); sub(/ .*/, "", name)
            n = split(name, p, "/"); out = l "/LICENSE." p[n] ".txt"; blank = 0; started = 0; next
        }
        !out { next }
        /^[[:space:]]*$/ { if (started) blank++; next }
        { while (blank > 0) { print "" > out; blank-- } print > out; started = 1 }
    ' "$DX_ENGINE/LICENSE.md"
    # The fonts in DXEngine.pk3: Noto Sans under the OFL, its text beside it;
    # Nerik, Surreal Engine's, whose file names no licence
    cp "$DX_ENGINE/Resources/noto/OFL.txt" "$l/LICENSE.NotoSans-DXEngine.txt"
    cat > "$l/LICENSE.Nerik.txt" <<'EOF'
Nerik-normal.ttf, the font "Nerik" in DXEngine.pk3 (nerik/), comes from Surreal Engine's
repository (https://github.com/dpjudas/SurrealEngine, Resources/nerik), where Magnus
Norddahl, Surreal Engine's author, added it. The font file carries no copyright notice or
licence of its own. Surreal Engine's licence is in LICENSE.SurrealEngine.txt.
EOF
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
    dx_ssh_script <<'EOS' || die "no ports folder found on $DEVICE: give it, DEVICE_PORTS=<folder>"
for d in /mnt/SDCARD/Roms/PORTS /roms/ports /storage/roms/ports /userdata/roms/ports; do
    [ -d "$d" ] && { echo "$d"; exit 0; }
done
exit 1
EOS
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
    # By tar, the name's blank inside the archive: a command's words carry none
    # where the SSH gives no shell (dx_ssh_script)
    (cd "$BUILD/pm" && tar -cf - "Deus Ex.sh") | dx_ssh tar -C "$ports" -xf -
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

# dx.sh profile portmaster maps [seconds] [turn] [preset ...]: every map of the
# game under each graphics set, on the device as a game from its list plays it
# (tools/profile-maps.sh, detached: hours for every map). The sets: the profile
# in use as it is ("base"), and each of Graphics' presets named (default: all),
# written into copies of its files by tools/preset-files.py as the launcher
# writes them, anti-aliasing held at Off on a PowerVR as the launcher holds it
# (dxl_gpu_msaa_broken). MAPS="<map.dx> ..." plays those maps alone; CPU_KHZ
# is the clock (default 1800000, spruceOS's Performance on the A133P
# devices). Needs the engine with the frame-time hooks, as profile does.
# The sweep's folder here is build/portmaster/profile/maps-<date>, maps-latest
# the last; dx.sh profile portmaster maps-report brings its logs back.
pm_profile_maps() {
    local secs="${1:-30}" turn="${2:-3000}"
    shift $(( $# < 2 ? $# : 2 ))
    local game dev=/tmp/dxl-test/maps out state prof pdir probe nomsaa="" maps n_sets n_maps
    game="$(pm_ports)/deusex"
    [[ "$game" =~ ^[A-Za-z0-9/._+-]+$ ]] || die "the package's folder has a character a command's word cannot carry: $game"
    state="$(printf 'cd %s 2>/dev/null || exit 0\n[ -f pid ] && kill -0 "$(cat pid)" 2>/dev/null && echo "running: $(cat progress)"\nexit 0\n' \
        "$(dx_sq "$dev")" | dx_ssh_script)" || die "cannot reach $DEVICE_USER@$DEVICE"
    [ -z "$state" ] || die "a sweep is under way on the device ($state): dx.sh profile portmaster maps-report, or kill its pid ($dev/pid)"

    prof="$(printf 'sed -n "s/^[[:space:]]*Profile[[:space:]]*=[[:space:]]*//p" %s 2>/dev/null | tr -d "\\r" | head -n 1\n' \
        "$(dx_sq "$game/conf/config/dxlauncher/launcher.ini")" | dx_ssh_script)"
    pdir="$game/conf/config/dxlauncher/profiles/${prof:-default}"
    out="$BUILD/profile/maps-$(date +%Y%m%d-%H%M)"
    mkdir -p "$out/base" "$out/send"
    dx_ssh cat "$pdir/DeusEx.ini" > "$out/base/DeusEx.ini" &&
        dx_ssh cat "$pdir/engine/Settings.json" > "$out/base/Settings.json" ||
        die "no profile with its files on the device ($pdir): start the game from the launcher once"
    probe="$(printf 'cd %s || exit 1\nL=$PWD/libs.aarch64; [ -d /usr/trimui/lib ] && L=$L:/usr/trimui/lib\nLD_LIBRARY_PATH=$L:/usr/lib:/lib DXL_HOME=$PWD/conf ./dxl-cli --probe --ini\n' \
        "$(dx_sq "$game")" | dx_ssh_script)" || true
    printf '%s\n' "$probe" > "$out/probe.ini"
    # The launcher's rule (src/core/renderers.c, dxl_gpu_msaa_broken)
    grep -q "PowerVR" "$out/probe.ini" && nomsaa=--no-msaa
    python3 "$PORT_DIR/tools/preset-files.py" $nomsaa "$SRC/src/core/settings_table.c" "$out/base" "$out/send/sets" "$@" ||
        die "the sets were not written"
    mv "$out/send/sets/sets.txt" "$out/send/sets.txt"
    if [ -n "${MAPS:-}" ]; then
        maps="$MAPS"
    else
        maps="$(dx_ssh ls "$game/gamedata/Maps" | grep -i '\.dx$')" || die "no maps in $game/gamedata/Maps"
    fi
    # shellcheck disable=SC2086
    printf '%s\n' $maps > "$out/send/maps.txt"
    cp "$PORT_DIR/tools/profile-maps.sh" "$PORT_DIR/tools/profile-map.sh" "$out/send/"
    ln -sfn "$(basename "$out")" "$BUILD/profile/maps-latest"

    printf 'rm -rf %s && mkdir -p %s\n' "$(dx_sq "$dev")" "$(dx_sq "$dev")" | dx_ssh_script
    (cd "$out/send" && tar -cf - .) | dx_ssh tar -C "$dev" -xf -
    printf 'cd %s || exit 1\nAPPDIR=%s setsid sh ./profile-maps.sh %s %s %s </dev/null >job.log 2>&1 &\n' \
        "$(dx_sq "$dev")" "$(dx_sq "$game")" "$secs" "$turn" "${CPU_KHZ:-1800000}" | dx_ssh_script
    n_maps=$(grep -c . "$out/send/maps.txt"); n_sets=$(grep -c . "$out/send/sets.txt")
    say "started on the device: $n_maps maps x $n_sets sets ($(tr '\n' ' ' < "$out/send/sets.txt")), $secs s each:" \
        "some $(( n_maps * n_sets * (secs + 8) / 60 )) minutes"
    say "the sets' changes: $out/send/sets/*/changes.txt; then: scripts/dx.sh profile portmaster maps-report"
}

# dx.sh profile portmaster maps-report [sweep folder]: the device's sweep's
# state, its logs back into the sweep's folder (default the last's), and the
# table of every map under each set (tools/maps-report.py) into report.md.
pm_profile_maps_report() {
    local out="${1:-$BUILD/profile/maps-latest}" dev=/tmp/dxl-test/maps state
    [ -d "$out" ] || die "no sweep started from here ($out): scripts/dx.sh profile portmaster maps"
    state="$(printf 'cd %s 2>/dev/null || { echo "none on the device (rebooted?)"; exit 0; }\nif [ -f pid ] && kill -0 "$(cat pid)" 2>/dev/null; then echo "running: $(cat progress)"; else cat done 2>/dev/null || echo "stopped with no end written: $(cat progress 2>/dev/null)"; fi\n' \
        "$(dx_sq "$dev")" | dx_ssh_script)" || die "cannot reach $DEVICE_USER@$DEVICE"
    say "the device's sweep: $state"
    dx_ssh tar -C "$dev" -cf - logs job.log 2>/dev/null | tar -C "$out" -xf - || say "no logs on the device"
    python3 "$PORT_DIR/tools/maps-report.py" "$out" > "$out/report.md" && cat "$out/report.md"
}

port_profile() {
    case "${1:-}" in
        maps) shift; pm_profile_maps "$@"; return ;;
        maps-report) shift; pm_profile_maps_report "$@"; return ;;
    esac
    local label="${2:-run}" out="$BUILD/profile" game
    game="$(pm_ports)/deusex"
    mkdir -p "$out"
    dx_ssh mkdir -p /tmp/dxl-test
    (cd "$PORT_DIR/tools" && tar -cf - profile-map.sh) | dx_ssh tar -C /tmp/dxl-test -xf -
    printf 'APPDIR=%s SHOT=%s SAMPLE=%s DXE_PERF_DETAIL=%s sh /tmp/dxl-test/profile-map.sh %s\n' \
        "$(dx_sq "$game")" "$(dx_sq "${SHOT:-}")" "$(dx_sq "${SAMPLE:-}")" "$(dx_sq "${DXE_PERF_DETAIL:-}")" "$*" |
        dx_ssh_script
    dx_ssh cat "/tmp/dxl-test/perf-$label.log" > "$out/perf-$label.log" && say "log: $out/perf-$label.log"
    if [ "${SAMPLE:-}" = 1 ]; then
        dx_ssh cat "/tmp/dxl-test/samples-$label" > "$out/samples-$label" &&
            dx_ssh cat "/tmp/dxl-test/samples-$label.maps" > "$out/samples-$label.maps" &&
            say "samples: $out/samples-$label (tools/perf/sample-report.py)"
        local ran staged
        ran=$(dx_ssh md5sum "$game/DXEngine" | awk '{ print $1 }')
        staged=$(md5sum "$APP/DXEngine" | awk '{ print $1 }')
        if [ -n "$ran" ] && [ "$ran" = "$staged" ]; then
            cp "$APP/DXEngine" "$out/samples-$label.engine" && say "engine that ran: $out/samples-$label.engine"
        else
            say "warning: the device's engine is not the staged build -- symbolise with the build that ran"
        fi
    fi
    if [ -n "${SHOT:-}" ]; then
        # The page on screen, as profile-map.sh cut it: its size beside it
        local size
        size="$(dx_ssh cat "/tmp/dxl-test/fb-$label.size")"
        dx_ssh cat "/tmp/dxl-test/fb-$label.gz" | gunzip -c 2>/dev/null > "$out/fb-$label.bgra" || true
        if command -v magick >/dev/null && [ -n "$size" ]; then
            magick -size "$size" -depth 8 "bgra:$out/fb-$label.bgra" -alpha off "$out/fb-$label.png" &&
                rm -f "$out/fb-$label.bgra" && say "screen: $out/fb-$label.png"
        else
            say "screen (raw BGRA, ${size:-its size unknown}): $out/fb-$label.bgra"
        fi
    fi
}
