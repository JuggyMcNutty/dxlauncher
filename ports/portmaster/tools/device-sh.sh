#!/usr/bin/env bash
# Runs a POSIX sh script on the PortMaster device port.sh names (DEVICE,
# DEVICE_USER, DEVICE_PASS from the environment, else port.sh's defaults),
# its output here. It runs as dx.sh's own steps do (common.sh's
# dx_ssh_script): the script goes to sh -s's input, so it runs on a device
# whose SSH gives a command no shell (spruceOS 4.2.0's) as on any other. The
# password is never printed.
#
#   ports/portmaster/tools/device-sh.sh <script> [<file>]
#
# With <file>, that file goes to the device's /tmp first, under its own name,
# for the script to use: tools/zip-check.sh takes CI's DX-portmaster.zip so.
# The workspace is found beside the launcher's checkout
# (deusex-launcher/portmaster), or given as DX_WORKSPACE.
set -euo pipefail
script="${1:?usage: device-sh.sh <script> [<file>]}"
file="${2:-}"
here="$(cd "$(dirname "$0")" && pwd)"
ws="${DX_WORKSPACE:-$(cd "$here/../../../../../port-ex-machina" 2>/dev/null && pwd || true)}"
[ -n "$ws" ] && [ -f "$ws/scripts/lib/common.sh" ] ||
    { echo "no Port Ex Machina workspace beside the launcher's checkout: give DX_WORKSPACE" >&2; exit 1; }
# shellcheck source=/dev/null
. "$ws/scripts/lib/common.sh"
PORT_DIR="$(cd "$here/.." && pwd)"
# shellcheck source=/dev/null
. "$PORT_DIR/port.sh"
if [ -n "$file" ]; then
    name="$(basename "$file")"
    [[ "$name" =~ ^[A-Za-z0-9._+-]+$ ]] || die "the file's name has a character a command's word cannot carry: $name"
    (cd "$(dirname "$file")" && tar -cf - "$name") | dx_ssh tar -C /tmp -xf -
fi
dx_ssh_script < "$script"
