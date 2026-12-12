#!/usr/bin/env bash
# devicecap.sh: a scripted run of DXEngine on the Android device, as
# DXEngine's tools/dxcap.sh dxe makes one on the desktop and the Xbox 360's
# consolecap.sh on the console: a console class of the DXCapture package
# drives the game, and its log and shots come back here, for the desktop's
# run of the same console to be compared with (DXEngine's
# docs/DEVELOPMENT.md, scripted runs of both engines).
#
#   ports/android/tools/devicecap.sh <console> <map> [<secs>]
#
# A <console> of - keeps the stock console, a <map> of - gives the engine no
# URL: its own start.
#
# The package is DXEngine's, built into build/dxcap/System by its
# tools/dxcap.sh compile. The run's ini is the game's DeusEx.ini as
# dxcap.sh makes a dxe run's: the console class, the package's folder among
# the paths, no uplink to any master server, FirstRun 1100, D3DDrv's
# settings for the render device (the engine's device is Settings.json's),
# full screen. Its User.ini is the game's.
#
#   DXCAP_CONFIG="<key>=<value> ..."  the console's keys, as dxcap.sh's
#   DXCAP_INI="<Section>:<Key>=<Value> ..."
#                                     keys of the run's ini, as dxcap.sh's
#   DXCAP_USERINI=<file>              the run's User.ini, in the game's place
#   DXCAP_SETTINGS=<file>             the engine's Settings.json (default:
#                                     devicecap-settings.json, dxcap's Vulkan
#                                     one, no MSAA, its shots gamma-corrected:
#                                     without, they are patterned, bugs.md
#                                     REN.104)
#   DXCAP_TIMELINE=<file>             its lines the run's timeline, before
#                                     the run's end at <secs>
#   DXCAP_FLAGS="<flags>"             the original's flags, by --cmdline
#   DXCAP_ENV="<NAME>=<VALUE> ..."    --env= words
#   DXCAP_SAVES=1                     the run's saves its own: SavePath the
#                                     run's folder, brought back as its Save
#   DXCAP_PUT="<local>=<path> ..."    a file or folder put at <path> under
#                                     the run's folder before the run (a
#                                     save into Save/ with DXCAP_SAVES=1)
#
# The run's files go to the game's dxcap/ folder on the device, the run's
# own in dxcap/run, taken away after; the engine runs from the app
# (scripts/dx.sh deploy android). Its log, its shots (as PNGs too), its inis
# as it left them (ini-after.ini, userini-after.ini) and, with DXCAP_SAVES,
# its Save land in build/dxcap/runs/android-<console>-<time>, and the log's
# DXCapture lines, errors and Unimplemented natives are printed.
set -euo pipefail

say() { printf '%s\n' "$*" >&2; }
die() { printf 'error: %s\n' "$*" >&2; exit 1; }
usage() { sed -n '2,/^set -euo/p' "${BASH_SOURCE[0]}" | sed '$d; s/^# \{0,1\}//'; exit 2; }

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DX_ROOT="${DX_ROOT:-$(cd "$HERE/../../../../.." && pwd)}"
GAME="$DX_ROOT/gamefiles"
CAP="$DX_ROOT/build/dxcap"
port_sh="$HERE/../port.sh"
DEVICE="${DEVICE:-$(sed -n 's/^DEVICE=\${DEVICE:-\(.*\)}$/\1/p' "$port_sh")}"
APP_ID="$(sed -n 's/^ANDROID_APP_ID=\(.*\)$/\1/p' "$port_sh")"
GAMEDIR="$(sed -n 's/^AND_GAME_DIR=\(.*\)$/\1/p' "$port_sh")"
[ -n "$DEVICE" ] && [ -n "$APP_ID" ] && [ -n "$GAMEDIR" ] || die "no DEVICE, ANDROID_APP_ID or AND_GAME_DIR in $port_sh"
ADB="$DX_ROOT/deps/toolchains/android-sdk/platform-tools/adb"
[ -x "$ADB" ] || die "no adb: scripts/dx.sh deps android"
RUNDIR="$GAMEDIR/dxcap/run"

a() { "$ADB" -s "$DEVICE" "$@"; }

console="${1:-}"
map="${2:-}"
secs="${3:-120}"
[ -n "$console" ] && [ -n "$map" ] || usage
[[ "$secs" =~ ^[0-9]+$ ]] || die "<secs> is a number of seconds, not $secs"
[ -f "$CAP/System/DXCapture.u" ] || die "no $CAP/System/DXCapture.u: DXEngine's tools/dxcap.sh compile"
[ -f "$GAME/System/DeusEx.ini" ] || die "no game at $GAME"
settings="${DXCAP_SETTINGS:-$HERE/devicecap-settings.json}"
[ -f "$settings" ] || die "no settings file $settings"
userini="${DXCAP_USERINI:-$GAME/System/User.ini}"
[ -f "$userini" ] || die "no user ini $userini"
[ -z "${DXCAP_TIMELINE:-}" ] || [ -f "$DXCAP_TIMELINE" ] || die "no timeline $DXCAP_TIMELINE"

"$ADB" connect "$DEVICE" >/dev/null 2>&1 || true
a shell pm path "$APP_ID" >/dev/null 2>&1 || die "no $APP_ID on the device: scripts/dx.sh deploy android"

name="$console"
[ "$console" != - ] || name=stock
run="$CAP/runs/android-$name-$(date +%Y%m%d-%H%M%S)"
mkdir -p "$run/run"

# The run's ini: the game's, as dxcap.sh's make_ini makes a dxe run's, by
# the device's paths
DXCAP_RUNDIR="$RUNDIR" DXCAP_CAPDIR="$GAMEDIR/dxcap/System" python3 -I - "$GAME/System/DeusEx.ini" "$run/run/DeusEx.ini" "$console" <<'EOF'
import os, re, sys
src, out, console = sys.argv[1:]
s = open(src, encoding='latin1', newline='').read()
nl = '\r\n' if '\r\n' in s else '\n'
def put(key, value):
    global s
    s, n = re.subn(r'^%s=.*$' % re.escape(key), lambda m: '%s=%s' % (key, value), s, count=1, flags=re.M)
    if n != 1:
        sys.exit('no %s= in %s' % (key, src))
if console != '-':
    put('Console', 'DXCapture.' + console)
cap = os.environ['DXCAP_CAPDIR']
s, n = re.subn(r'^(Paths=\.\.\\System\\\*\.u)\r?$', lambda m: m.group(1) + nl + 'Paths=' + cap + '/*.u', s,
              count=1, flags=re.M)
if n != 1:
    sys.exit('no Paths=..\\System\\*.u in ' + src)
put('MasterServerAddress', 'master.333networks.com')
s, n = re.subn(r'^ServerActors=IpServer\.UdpServerUplink.*\r?\n', '', s, flags=re.M)
if n == 0:
    sys.exit('no ServerActors=IpServer.UdpServerUplink in ' + src)
put('FirstRun', '1100')
put('GameRenderDevice', 'D3DDrv.D3DRenderDevice')
put('StartupFullscreen', 'True')
if os.environ.get('DXCAP_SAVES') == '1':
    put('SavePath', os.environ['DXCAP_RUNDIR'] + '/Save')
for item in os.environ.get('DXCAP_INI', '').split():
    sect, _, kv = item.partition(':')
    key, eq, value = kv.partition('=')
    if not sect or not key or not eq:
        sys.exit('DXCAP_INI: %s is not <Section>:<Key>=<Value>' % item)
    m = re.search(r'^\[%s\]\r?$' % re.escape(sect), s, flags=re.M | re.I)
    if not m:
        s = s.rstrip('\r\n') + nl + nl + '[%s]%s%s=%s%s' % (sect, nl, key, value, nl)
        continue
    start = m.end()
    nxt = re.search(r'^\[', s[start:], flags=re.M)
    end = start + nxt.start() if nxt else len(s)
    body, n = re.subn(r'^%s=.*?(?=\r?$)' % re.escape(key), lambda _: '%s=%s' % (key, value), s[start:end], count=1,
                      flags=re.M | re.I)
    if n == 0:
        body = body.rstrip('\r\n') + nl + '%s=%s%s' % (key, value, nl) + (nl if nxt else '')
    s = s[:start] + body + s[end:]
open(out, 'w', encoding='latin1', newline='').write(s)
EOF
if [ -n "${DXCAP_CONFIG:-}" ] && [ "$console" != - ]; then
    {
        printf '\r\n[DXCapture.%s]\r\n' "$console"
        for kv in $DXCAP_CONFIG; do
            [[ "$kv" == ?*=* ]] || die "DXCAP_CONFIG is \"<key>=<value> ...\", not $kv"
            printf '%s\r\n' "$kv"
        done
    } >> "$run/run/DeusEx.ini"
fi
cp "$userini" "$run/run/User.ini"
mkdir -p "$run/run/engine"
cp "$settings" "$run/run/engine/Settings.json"
{
    [ -z "${DXCAP_TIMELINE:-}" ] || sed -e 's/\r$//' -e '$a\' "$DXCAP_TIMELINE"
    printf 'start %s exit\n' "$secs"
} > "$run/run/timeline.txt"
mkdir -p "$run/run/Save"
for kv in ${DXCAP_PUT:-}; do
    [[ "$kv" == ?*=?* ]] || die "DXCAP_PUT is \"<local>=<path> ...\", not $kv"
    l="${kv%%=*}" p="${kv#*=}"
    [ -e "$l" ] || die "no $l to put"
    case "$p" in /*|*..*) die "DXCAP_PUT: $p is not a path under the run's folder" ;; esac
    mkdir -p "$run/run/$(dirname "$p")"
    cp -a "$l" "$run/run/$p"
done

# The engine's words, a comma between each, as am start's --esa takes them
words=(--no-launcher "--ini=$RUNDIR/DeusEx.ini" "--userini=$RUNDIR/User.ini" "--userdir=$RUNDIR/engine"
    "--timeline=$RUNDIR/timeline.txt")
[ -z "${DXCAP_FLAGS:-}" ] || words+=("--cmdline=$DXCAP_FLAGS")
for kv in ${DXCAP_ENV:-}; do words+=("--env=$kv"); done
[ "$map" = - ] || words+=("--url=$map")
words+=("$GAMEDIR")
joined=""
for w in "${words[@]}"; do
    case "$w" in *,*) die "a word with a comma does not pass through am start: '$w'" ;; esac
    joined="${joined:+$joined,}$w"
done

say "== the run's files to the device"
a shell rm -rf "$GAMEDIR/dxcap"
a shell mkdir -p "$GAMEDIR/dxcap/System"
for f in DXCapture.u DXCapTwin.u; do
    [ ! -f "$CAP/System/$f" ] || a push "$CAP/System/$f" "$GAMEDIR/dxcap/System/$f" >/dev/null
done
a push "$run/run" "$GAMEDIR/dxcap/" >/dev/null

finish() {
    local rc=$?
    trap - EXIT
    a shell am force-stop "$APP_ID" >/dev/null 2>&1 || true
    a shell rm -rf "$GAMEDIR/dxcap" >/dev/null 2>&1 || say "warning: $GAMEDIR/dxcap not taken away"
    exit "$rc"
}
trap finish EXIT

say "== $name on $map, $secs s at most"
a shell am force-stop "$APP_ID"
a logcat -c
a shell am start -W -n "$APP_ID/io.github.juggymcnutty.dx.DXActivity" --esa args "$joined" >/dev/null
pid=""
for _ in $(seq 1 20); do
    pid="$(a shell pidof "$APP_ID:game" 2>/dev/null | tr -d '\r' || true)"
    [ -z "$pid" ] || break
    sleep 0.5
done
[ -n "$pid" ] || die "the app did not start"
end=$((SECONDS + secs + 120))
while [ "$(a shell pidof "$APP_ID:game" 2>/dev/null | tr -d '\r')" = "$pid" ] &&
    ! a logcat -d --pid="$pid" -s SDL 2>/dev/null | grep -q 'Finished main function'; do
    [ "$SECONDS" -lt "$end" ] || { say "warning: the engine still ran $((secs + 120)) s after its start: stopped"; break; }
    sleep 3
done
a logcat -d --pid="$pid" -s DEBUG AndroidRuntime libc > "$run/crash.txt" 2>/dev/null || true
[ -s "$run/crash.txt" ] && grep -q 'Fatal signal\|FATAL EXCEPTION' "$run/crash.txt" || rm -f "$run/crash.txt"

say "== its log, shots and files"
a pull "$RUNDIR/engine" "$run/engine-after" >/dev/null 2>&1 || say "warning: the run's engine folder not brought back"
a pull "$RUNDIR/DeusEx.ini" "$run/ini-after.ini" >/dev/null 2>&1 || true
a pull "$RUNDIR/User.ini" "$run/userini-after.ini" >/dev/null 2>&1 || true
[ "${DXCAP_SAVES:-0}" != 1 ] || a pull "$RUNDIR/Save" "$run/Save" >/dev/null 2>&1 || true
cp "$run/engine-after/DXE-Log-LastRun.txt" "$run/engine.log" 2>/dev/null || say "warning: no log"
shots=0
for s in "$run"/engine-after/Screenshots/Shot*.bmp; do
    [ -f "$s" ] || continue
    mv "$s" "$run/"
    s="$run/${s##*/}"
    magick "$s" "${s%.bmp}.png" 2>/dev/null || true
    shots=$((shots + 1))
done
[ ! -f "$run/crash.txt" ] || { say "the engine crashed:"; tail -n 30 "$run/crash.txt" >&2; }
grep -aE 'DX[A-Z0-9]+:|Error|Unimplemented|Critical|Exit \(' "$run/engine.log" 2>/dev/null | head -60 || true
say "$run: $shots shot(s)"
