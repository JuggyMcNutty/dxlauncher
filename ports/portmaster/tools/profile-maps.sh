#!/bin/sh
# Every map's frame rate under each of a set of graphics settings, on a
# PortMaster device, as a game started from the firmware's list gets it: the
# CPU in its mode for a game, the menu paused. dx.sh profile portmaster maps
# sends this folder to /tmp/dxl-test/maps (a reboot clears it) and starts it
# detached:
#
#   profile-maps.sh <seconds> <turn> <khz>
#
#   seconds  each run's length, its map's loading in it (profile-map.sh)
#   turn     aBaseX, the player turned on the spot (profile-map.sh)
#   khz      the CPU's clock for the runs, as the firmware's mode for a game
#            sets it: every core online, the performance governor, its
#            minimum and maximum this clock (spruceOS's Performance, the
#            Ports' default: 1800000 on the A133P devices)
#
# APPDIR is the package's folder. The folder holds sets/<set>/Settings.json
# and DeusEx.ini, each set's files (tools/preset-files.py), sets.txt their
# order and maps.txt the maps, one a line. For each map in turn, each set's
# files go into the profile in use and profile-map.sh plays it, its log
# logs/<map>.<set>.log, with the CPU's temperature at its start. pid holds
# the job's pid while it runs, progress the run under way, done its end. At
# the end, or at a signal, the profile's own files, the CPU and the menu are
# put back, and the files checked against what they were.
SECS=${1:-35}; TURN=${2:-3000}; KHZ=${3:-1800000}
D=$(cd "$(dirname "$0")" && pwd)
APPDIR=${APPDIR:-/mnt/SDCARD/Roms/PORTS/deusex}
CONF=$APPDIR/conf/config/dxlauncher
PROFILE=$(sed -n 's/^[[:space:]]*Profile[[:space:]]*=[[:space:]]*//p' "$CONF/launcher.ini" 2>/dev/null | tr -d '\r' | head -n 1)
PDIR=$CONF/profiles/${PROFILE:-default}
C=/sys/devices/system/cpu
mkdir -p "$D/logs" "$D/own"
rm -f "$D/done"

if [ ! -f "$PDIR/DeusEx.ini" ] || [ ! -f "$PDIR/engine/Settings.json" ]; then
    echo "$(date) no profile in use with its files: $PDIR" > "$D/done"; exit 1
fi
case " $(cat $C/cpu0/cpufreq/scaling_available_frequencies 2>/dev/null) " in
    *" $KHZ "*) ;;
    *) echo "$(date) $KHZ is not a clock this CPU has: $(cat $C/cpu0/cpufreq/scaling_available_frequencies 2>/dev/null)" > "$D/done"; exit 1 ;;
esac

# The profile's own files, and the CPU as the menu left it, in the order it
# is put back: the minimum clock down first, so that the maximum may follow,
# the governor, then each core's online; and their modes (spruceOS locks
# them).
cp -p "$PDIR/DeusEx.ini" "$D/own/DeusEx.ini"
cp -p "$PDIR/engine/Settings.json" "$D/own/Settings.json"
OWN=$(cd "$D/own" && md5sum DeusEx.ini Settings.json)
CPUFILES="$C/cpu0/cpufreq/scaling_min_freq $C/cpu0/cpufreq/scaling_max_freq $C/cpu0/cpufreq/scaling_governor"
for f in $C/cpu[1-9]*/online; do [ -f "$f" ] && CPUFILES="$CPUFILES $f"; done
: > "$D/own/cpu"
for f in $CPUFILES; do
    echo "$f $(cat "$f") $(busybox stat -c %a "$f" 2>/dev/null)" >> "$D/own/cpu"
done

# put <file> <value>: written whatever its mode
put() { chmod a+w "$1" 2>/dev/null; echo "$2" > "$1"; }

MENU=$(pgrep -f '[p]rincipal.sh'; pidof MainUI)
RESTORED=; CHILD=
restore() {
    [ -n "$RESTORED" ] && return
    RESTORED=1
    [ -n "$CHILD" ] && kill "$CHILD" 2>/dev/null
    # shellcheck disable=SC2046
    kill -9 $(pidof DXEngine) 2>/dev/null
    sleep 1
    cp -p "$D/own/DeusEx.ini" "$PDIR/DeusEx.ini"
    cp -p "$D/own/Settings.json" "$PDIR/engine/Settings.json"
    while read -r f v m; do
        put "$f" "$v"; [ -n "$m" ] && chmod "$m" "$f"
    done < "$D/own/cpu"
    for p in $MENU; do kill -CONT "$p" 2>/dev/null; done
    NOW=$(cd "$PDIR" && md5sum DeusEx.ini engine/Settings.json | sed 's#engine/##')
    if [ "$NOW" = "$OWN" ]; then files="the profile's files put back"
    else files="THE PROFILE'S FILES DIFFER FROM WHAT THEY WERE: $D/own has them"; fi
    rm -f "$D/pid"
    echo "$(date) $1; $files; cpu: online=$(cat $C/online) gov=$(cat $C/cpu0/cpufreq/scaling_governor)" > "$D/done"
}
trap 'restore "stopped by a signal"; exit 1' INT TERM HUP
trap 'restore finished' EXIT

echo $$ > "$D/pid"
for p in $MENU; do kill -STOP "$p"; done
for f in $C/cpu[1-9]*/online; do [ -f "$f" ] && put "$f" 1; done
put $C/cpu0/cpufreq/scaling_governor performance
# The maximum first where the minimum rises past it, then the minimum
put $C/cpu0/cpufreq/scaling_max_freq "$KHZ"
put $C/cpu0/cpufreq/scaling_min_freq "$KHZ"

total=$(( $(grep -c . "$D/maps.txt") * $(grep -c . "$D/sets.txt") ))
n=0
while read -r map; do
    [ -n "$map" ] || continue
    m=${map%.dx}
    while read -r set; do
        [ -n "$set" ] || continue
        n=$((n + 1))
        # Unplugged and low, the job stops where it is (the device would
        # sleep, then power off)
        B=/sys/class/power_supply/battery
        if [ "$(cat $B/status 2>/dev/null)" = Discharging ] && [ "$(cat $B/capacity 2>/dev/null || echo 100)" -lt 20 ]; then
            echo "battery at $(cat $B/capacity)%: stopped before $m $set" > "$D/progress"
            exit 1
        fi
        echo "$n/$total $m $set $(date +%H:%M:%S)" > "$D/progress"
        cp "$D/sets/$set/Settings.json" "$PDIR/engine/Settings.json"
        cp "$D/sets/$set/DeusEx.ini" "$PDIR/DeusEx.ini"
        temp=$(cat /sys/class/thermal/thermal_zone0/temp 2>/dev/null)
        PAUSED=1 APPDIR=$APPDIR sh "$D/profile-map.sh" "$SECS" "$m.$set" "$TURN" "$map" </dev/null >/dev/null 2>&1 &
        CHILD=$!
        wait "$CHILD"
        CHILD=
        { echo "set: $set temp: $temp"; cat "/tmp/dxl-test/perf-$m.$set.log"; } > "$D/logs/$m.$set.log" 2>/dev/null
        rm -f "/tmp/dxl-test/perf-$m.$set.log"
    done < "$D/sets.txt"
done < "$D/maps.txt"
