#!/usr/bin/env bash
# readme-shots.sh: the README's screenshots of DXLauncher on the device, its
# own pages drawn by the launcher (readme-shots.script, a UI script: the
# launcher's DXL_UI_SCRIPT, given by DXLauncherActivity's "env" extra) and
# saved as PNGs in the app's storage, brought back into the branch's
# docs/screenshots/. The device has the app (scripts/dx.sh deploy android) and
# a profile played.
#
#   ports/android/tools/readme-shots.sh
#
# DEVICE, port.sh's by default.
set -euo pipefail
say() { printf '%s\n' "$*" >&2; }
die() { printf 'error: %s\n' "$*" >&2; exit 1; }
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SRC="$(cd "$HERE/../../.." && pwd)"
DX_ROOT="${DX_ROOT:-$(cd "$SRC/../.." && pwd)}"
port_sh="$HERE/../port.sh"
DEVICE="${DEVICE:-$(sed -n 's/^DEVICE=\${DEVICE:-\(.*\)}$/\1/p' "$port_sh")}"
APP_ID="$(sed -n 's/^ANDROID_APP_ID=\(.*\)$/\1/p' "$port_sh")"
ADB="$DX_ROOT/deps/toolchains/android-sdk/platform-tools/adb"
[ -x "$ADB" ] || die "no adb: scripts/dx.sh deps android"
a() { "$ADB" -s "$DEVICE" "$@"; }
"$ADB" connect "$DEVICE" >/dev/null 2>&1 || true

files="/data/user/0/$APP_ID/files"
shots="$files/readme-shots"
script="$files/readme-shots.script"
sed "s#SHOTS/#$shots/#" "$HERE/readme-shots.script" > "$DX_ROOT/build/android/readme-shots.script"
a push "$DX_ROOT/build/android/readme-shots.script" /data/local/tmp/readme-shots.script >/dev/null
a shell "run-as $APP_ID sh -c 'rm -rf $shots; mkdir -p $shots; cat /data/local/tmp/readme-shots.script > $script'"
a shell am force-stop "$APP_ID"
a shell am start -W -n "$APP_ID/io.github.juggymcnutty.dx.DXLauncherActivity" \
    --esa env "DXL_UI_SCRIPT=$script" >/dev/null
say "the script runs on the device ..."
for _ in $(seq 1 60); do
    sleep 2
    a shell pidof "$APP_ID" >/dev/null 2>&1 || break
done
out="$SRC/docs/screenshots"
mkdir -p "$out"
for f in home saves graphics controller multiplayer; do
    if a exec-out run-as "$APP_ID" cat "$shots/$f.png" > "$out/$f.png.part" && [ -s "$out/$f.png.part" ]; then
        mv "$out/$f.png.part" "$out/$f.png"
        say "docs/screenshots/$f.png"
    else
        rm -f "$out/$f.png.part"
        say "warning: no $f.png -- the launcher's log: run-as $APP_ID cat files/.local/state/dxlauncher/launcher.log"
    fi
done
