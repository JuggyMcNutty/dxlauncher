#!/bin/sh
# CI's package on a device, beside the port it has installed and touching
# none of it: whether its programs find every library there and start. Run
# on the device by device-sh.sh, which sends the zip to /tmp first:
#
#   ports/portmaster/tools/device-sh.sh ports/portmaster/tools/zip-check.sh DX-portmaster.zip
#
# It unzips /tmp/DX-portmaster.zip into /tmp/dxci (unzip, else busybox's,
# else python3's zipfile: firmwares carry different ones, and some an unzip
# that does not run, as the Smart Pro's, built for a newer glibc), then lists
# each program's libraries not found with the package's libs.aarch64 first, as
# Deus Ex.sh sets them; prints DXEngine --version and dxl-cli --probe, with a
# DXL_HOME of its own in /tmp/dxci; and removes both the folder and the zip.
# The host's check of the tree is pm-check.sh's; this one is the firmware's.
cd /tmp || exit 1
[ -d dxci ] && rm -r dxci
mkdir dxci && cd dxci || exit 1
unzip -q /tmp/DX-portmaster.zip 2>/dev/null ||
    busybox unzip -q /tmp/DX-portmaster.zip 2>/dev/null ||
    python3 -m zipfile -e /tmp/DX-portmaster.zip . 2>/dev/null
cd deusex 2>/dev/null || { echo "the zip did not unpack: no unzip that runs here"; cd /tmp && rm -r dxci; exit 1; }
chmod +x DXEngine deusex.aarch64 dxl-cli
# The package's libraries, then the firmware's (the TrimUI devices' vendor
# folder where there is one), as PortMaster's environment has them
L=$PWD/libs.aarch64
[ -d /usr/trimui/lib ] && L=$L:/usr/trimui/lib
echo "== libraries not found (none listed: none):"
for b in DXEngine deusex.aarch64 dxl-cli; do
    LD_LIBRARY_PATH=$L ldd ./$b 2>&1 | grep "not found" | sed "s/^/$b: /"
done
echo "== DXEngine --version:"
LD_LIBRARY_PATH=$L ./DXEngine --version 2>&1 | head -3
echo "== dxl-cli --probe:"
DXL_HOME=/tmp/dxci/conf LD_LIBRARY_PATH=$L ./dxl-cli --probe 2>&1 | head -8
cd /tmp && rm -r dxci && rm -f DX-portmaster.zip
echo "== cleaned: $(ls -d /tmp/dxci /tmp/DX-portmaster.zip 2>/dev/null | wc -l) left"
