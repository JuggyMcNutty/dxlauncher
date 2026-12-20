#!/usr/bin/env bash
# PortMaster-New's checks on the package, its AGENTS.md's list for a pull
# request, run on the tree port.sh's pm_tree makes:
#
#   ports/portmaster/tools/pm-check.sh <tree>     (<tree>/Deus Ex.sh, <tree>/deusex/)
#
# What it cannot check -- that each library in libs.aarch64 is one a
# firmware lacks; the devices and firmwares it ran on -- is README.md's.
set -euo pipefail

t="${1:?usage: pm-check.sh <the package tree>}"
d="$t/deusex"
rc=0
fail() { echo "FAIL $*" >&2; rc=1; }

[ -f "$t/Deus Ex.sh" ] && [ -d "$d" ] || { echo "FAIL $t holds no Deus Ex.sh and deusex/" >&2; exit 1; }

# The programs: the launcher as PortMaster names a port's, and those it
# starts by their own names
for f in deusex.aarch64 DXEngine dxl-cli; do
    [ -f "$d/$f" ] || fail "no $f in deusex/"
done

# The script: no error of shellcheck's, LF endings
shellcheck -S error "$t/Deus Ex.sh" || fail "shellcheck -S error finds errors in Deus Ex.sh"
! grep -q $'\r' "$t/Deus Ex.sh" || fail "Deus Ex.sh has CRLF endings"

# Real files only, none over 90 MB, no nested duplicate folder, no .gitkeep
links="$(find "$t" -type l)"
[ -z "$links" ] || fail "symlinks: $links"
big="$(find "$t" -type f -size +90M)"
[ -z "$big" ] || fail "over 90 MB: $big"
[ ! -e "$d/deusex" ] || fail "a nested deusex/deusex"
[ -z "$(find "$t" -name .gitkeep)" ] || fail "a .gitkeep"

# licenses/: a LICENSE.<part>.txt for each part, none empty
if [ -d "$d/licenses" ]; then
    empty="$(find "$d/licenses" -type f -empty)"
    [ -z "$empty" ] || fail "empty licences: $empty"
else
    fail "no licenses/"
fi

# The players' README: its sources' commits filled in (pm_tree)
! grep -q '{{' "$d/deusex.md" || fail "deusex.md has a {{...}} pm_tree did not fill"

# gameinfo.xml's path and image: real files, from ./
for tag in path image; do
    v="$(sed -n "s#.*<$tag>\(.*\)</$tag>.*#\1#p" "$d/gameinfo.xml")"
    case "$v" in
        ./*) [ -f "$t/${v#./}" ] || fail "gameinfo.xml's <$tag> $v is no file" ;;
        *)   fail "gameinfo.xml's <$tag> '$v' does not begin with ./" ;;
    esac
done

# The screenshot: 640x480, under 100 KB
shot="$d/screenshot.jpg"
if [ -f "$shot" ]; then
    grep -Eq '(^|[ ,])640 ?x ?480([ ,]|$)' <<< "$(file -b "$shot")" || fail "screenshot.jpg is not 640x480: $(file -b "$shot")"
    [ "$(stat -c %s "$shot")" -lt 102400 ] || fail "screenshot.jpg is 100 KB or more"
else
    fail "no screenshot.jpg (one captured on a device: ports/portmaster/README.md)"
fi

# port.json as PortMaster-GUI reads it, and its min_glibc the highest GLIBC_2.x
# the programs and libraries need
want="$(python3 - "$d/port.json" <<'PY'
import json, sys
j = json.load(open(sys.argv[1]))
a = j["attr"]
problems = []
if j.get("version") != 4: problems.append("version is not 4")
if j.get("name") != "deusex.zip": problems.append("name is not deusex.zip")
if j.get("items") != ["Deus Ex.sh", "deusex"]: problems.append("items are not Deus Ex.sh and deusex")
st = a.get("store")
if not (isinstance(st, list) and len(st) == 1 and set(st[0]) == {"name", "gameurl", "developerurl"}):
    problems.append("store is not one object of name, gameurl and developerurl")
if a.get("arch") != ["aarch64"]: problems.append("arch is not aarch64 alone")
for p in problems: print("FAIL port.json: " + p, file=sys.stderr)
print(a.get("min_glibc", ""))
sys.exit(1 if problems else 0)
PY
)" || rc=1
need="$(for f in "$d/deusex.aarch64" "$d/dxl-cli" "$d/DXEngine" "$d"/libs.aarch64/*; do
            [ ! -f "$f" ] || readelf -V --wide "$f" 2>/dev/null | grep -oE 'GLIBC_2\.[0-9]+' || true
        done | sort -u -t. -k2,2n | tail -n 1)"
need="${need#GLIBC_}"
[ "$want" = "$need" ] || fail "port.json's min_glibc is '$want', the programs need $need"

[ "$rc" != 0 ] || echo "OK   $t: PortMaster-New's checks"
exit "$rc"
