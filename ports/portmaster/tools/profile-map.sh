#!/bin/sh
# Frame-time profile of one map, on a PortMaster device (APPDIR, the package's
# folder there: dx.sh profile gives it; spruceOS's where unset).
#
# Needs an engine built with DXEngine's tools/perf/perf-instrumentation.patch
# applied (the hooks are temporary and never committed -- see the patch header
# comments). From the Port Ex Machina workspace's root:
#
#   ../DXEngine/tools/perf/perf.sh on
#   scripts/dx.sh deploy portmaster      (builds and stages it too)
#   scripts/dx.sh profile portmaster [seconds] [label] [turn] [map]
#   ../DXEngine/tools/perf/perf.sh off
#   scripts/dx.sh deploy portmaster
#
# dx.sh profile copies this script to the device's /tmp/dxl-test (a reboot
# clears it) and runs it there:
#
#   profile-map.sh [seconds] [label] [turn] [map]
#
#   seconds  how long to run (default 60)
#   label    names the log: /tmp/dxl-test/perf-<label>.log
#   turn     aBaseX to turn the player on the spot (3000 = keyboard turn speed),
#            so an unattended run still brings new surfaces into view
#   map      default 01_NYC_UNATCOIsland.dx (Liberty Island). The engine takes
#            --url=<map> (or -u=<map>); "-u <map>" silently loads the default map.
#
# The CPU is left as it is found, the log's cpu: line saying what the run had:
# over SSH on spruceOS that is the menu's power-save, not the Ports' CPU mode a
# game started from its list gets (ports/portmaster/README.md, Measuring).
#
# The engine runs as the launcher starts it for the profile in use, its
# command line dxl-cli --print-command's (the profile's inis, its engine
# folder's Settings.json), with --url=<map> added; the log's settings: line
# records that Settings.json's render scale.
#
# DXE_PERF_DETAIL=1 in the environment adds tick by actor class and script
# functions by self time; those hooks slow what they measure. SAMPLE=1 samples
# the main thread's CPU (asked for every millisecond; the device's
# tick gives one every 4 ms) into /tmp/dxl-test/samples-<label>
# (and .maps), for tools/perf/sample-report.py on the PC. SHOT=<seconds>
# (a multiple of 5) saves the screen at that point to
# /tmp/dxl-test/fb-<label>.gz -- the page of the framebuffer on screen, BGRA,
# gzipped, its size in fb-<label>.size (magick -size <that> -depth 8
# bgra:fb -alpha off out.png).
#
# The spruceOS menu is paused while the engine runs (two programs drawing to
# one framebuffer fight) and resumed on exit; with PAUSED=1 the caller has
# paused it (profile-maps.sh) and it is left alone. The engine is stopped with
# SIGKILL, at once, not at its next frame; started without the launcher, it
# leaves no Running.ini.
SECS=${1:-60}; LABEL=${2:-run}; TURN=${3:-0}; MAP=${4:-01_NYC_UNATCOIsland.dx}
APPDIR=${APPDIR:-/mnt/SDCARD/Roms/PORTS/deusex}
export DXL_HOME=$APPDIR/conf
INI=$DXL_HOME/config/dxlauncher/launcher.ini
OUT=/tmp/dxl-test/perf-$LABEL.log
mkdir -p /tmp/dxl-test
: > $OUT
# The package's libraries, then the firmware's (the TrimUI devices' vendor
# folder where there is one), as PortMaster's environment has them
LD_LIBRARY_PATH=$APPDIR/libs.aarch64
[ -d /usr/trimui/lib ] && LD_LIBRARY_PATH=$LD_LIBRARY_PATH:/usr/trimui/lib
export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:/usr/lib:/lib
# fbshot <file>: the framebuffer's page on screen (fb0's pan line on, the
# mode's height), BGRA, gzipped into <file>.gz, its size in <file>.size
fbshot() {
    F=/sys/class/graphics/fb0
    S=$(cat $F/stride); Y=$(cut -d, -f2 $F/pan)
    H=$(sed -n '1s/^[^:]*:[0-9]*x\([0-9]*\).*/\1/p' $F/modes 2>/dev/null)
    [ -n "$H" ] || H=$(cut -d, -f2 $F/virtual_size)
    dd if=/dev/fb0 bs="$S" skip="$Y" count="$H" 2>/dev/null | gzip -1 > "$1.gz"
    echo "$((S / 4))x$H" > "$1.size"
}
CMD=$(cd $APPDIR && DXL_ENGINE_ARGS="--url=$MAP" ./dxl-cli --print-command 2>>$OUT | head -n 1)
case "$CMD" in
    cd\ *) ;;
    *) echo "no profile to play: start the launcher once (dxl-cli --print-command said: $CMD)" | tee -a $OUT; exit 1 ;;
esac
M=
[ "${PAUSED:-}" = 1 ] || M=$(pidof MainUI)
[ -n "$M" ] && kill -STOP $M
restore() { [ -n "$M" ] && kill -CONT $M; }
# A signal (a dropped SSH session's HUP, a kill) ends the run, the engine
# with it, and says so in the log; a trap alone would resume MainUI while
# the engine played on to SECS.
# shellcheck disable=SC2046
on_signal() { echo "stopped by a signal" >> $OUT; kill -9 $(pidof DXEngine) 2>/dev/null; restore; trap - EXIT; exit 1; }
trap on_signal INT TERM HUP
trap restore EXIT
C=/sys/devices/system/cpu
echo "cpu: online=$(cat $C/online) gov=$(cat $C/cpu0/cpufreq/scaling_governor) max=$(cat $C/cpu0/cpufreq/scaling_max_freq) map=$MAP" >> $OUT
# The profile in use's Settings.json and DeusEx.ini, as the engine reads them:
# what changes the frame (a graphics preset's values among them).
PROFILE=$(sed -n 's/^[[:space:]]*Profile[[:space:]]*=[[:space:]]*//p' "$INI" 2>/dev/null | tr -d '\r' | head -n 1)
PDIR=$DXL_HOME/config/dxlauncher/profiles/${PROFILE:-default}
JSON=$PDIR/engine/Settings.json
echo "settings: $(grep -E '"(RenderScale|Type|Antialias|Bloom|UseVSync)"' "$JSON" | tr -d ' ",' | tr '\n' ' ')$(awk -F= '
    /^\[/ { s = ($0 ~ /^\[Engine\.DXEngine(RenderDevice|Client)\]/) }
    s && $1 ~ /^(DetailTextures|VolumetricLighting|NoDynamicLights)$/ { printf " %s:%s", $1, $2 }' "$PDIR/DeusEx.ini" | tr -d '\r')" >> $OUT
export DXE_PERF_LOG=1 DXE_PERF_TURN=$TURN
rm -f /tmp/dxl-test/samples-$LABEL /tmp/dxl-test/samples-$LABEL.maps
[ "${SAMPLE:-}" = 1 ] && export DXE_PERF_SAMPLE=/tmp/dxl-test/samples-$LABEL
setsid sh -c "$CMD" </dev/null >>$OUT 2>&1 &
i=0
while [ $i -lt "$SECS" ]; do
    sleep 5; i=$((i + 5))
    echo "t=$i cpu: $(cat $C/cpu0/cpufreq/scaling_cur_freq) load: $(cat /proc/loadavg)" >> $OUT
    [ "$i" = "${SHOT:-}" ] && fbshot /tmp/dxl-test/fb-$LABEL
done
# shellcheck disable=SC2046
kill -9 $(pidof DXEngine) 2>/dev/null
sleep 1
echo "engines left: $(pidof DXEngine | wc -w)" >> $OUT
grep -E "^cpu|^settings|^perf:|engines left" $OUT
