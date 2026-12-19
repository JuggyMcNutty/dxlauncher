#!/bin/sh
# spruceOS app entry point: DXLauncher.
#
# Follows the convention the shipped apps use (see App/Moonlight/launch.sh):
# source the helpers, keep the device awake, run, then clear the console the
# app scribbled on. MainUI is not killed here -- the App launcher owns that,
# and killing it ourselves leaves the menu in a bad state on return.
#
# Nothing here calls the helpers; what they export (their LD_LIBRARY_PATH
# among it, kept below) reaches the launcher and the engine, so they are
# sourced where they are, as port-hooks.sh does: sh ends at a . of a
# missing file, and a spruceOS that moves them would start nothing.
#
# For tests: DXL_LAUNCH_CARD (the card's top folder), DXL_LAUNCH_RUN (the
# folder of spruceOS's run-time flags).
CARD=${DXL_LAUNCH_CARD:-/mnt/SDCARD}
RUN=${DXL_LAUNCH_RUN:-/tmp}
HELPERS=$CARD/spruce/scripts/helperFunctions.sh
[ -f "$HELPERS" ] && . "$HELPERS"

APPDIR="$(cd "$(dirname "$0")" && pwd)"
cd "$APPDIR" || exit 1

# The launcher's files -- launcher.ini, the profiles, their saves and shots,
# logs -- in the card's Saves, whatever the helpers export: a folder of
# their own there, named for the launcher, no emulator's, which a clean
# install of a new release (the app's folder deleted first) and spruceOS's
# own update both keep (bugs.md D.91). The app's own home, where an earlier
# release kept them, moved there once: a rename on the one card, never a
# copy, so that nothing is lost half-way. Where the move cannot be made, or
# both hold the launcher's files, a line says so in launch.log beside them.
HOME_NEW="$CARD/Saves/DXLauncher"
HOME_OLD="$APPDIR/home"
NOTE=""
say() { NOTE="$NOTE$*
"; echo "launch.sh: $*" >&2; }
holds() { [ -d "$1" ] && [ -n "$(ls -A "$1" 2>/dev/null)" ]; }
# A home with a profile: what a start writes alone (launch.log, the
# launcher's log) is no player's.
profiled() { holds "$1/config/dxlauncher/profiles"; }
mount_of() { df -P "$1" 2>/dev/null | awk 'NR == 2 { print $6 }'; }
export DXL_HOME="$HOME_NEW"
if holds "$HOME_OLD"; then
    mkdir -p "$CARD/Saves"
    MOUNT_OLD="$(mount_of "$HOME_OLD")"
    if holds "$HOME_NEW" && { profiled "$HOME_NEW" || ! profiled "$HOME_OLD"; }; then
        say "$HOME_OLD left as it is: $HOME_NEW holds the launcher's files already, and they are used"
    elif [ -z "$MOUNT_OLD" ] || [ "$MOUNT_OLD" != "$(mount_of "$CARD/Saves")" ]; then
        DXL_HOME="$HOME_OLD"
        say "$HOME_OLD not moved: $CARD/Saves is on another card or file system, or df could not say; it is used where it is"
    else
        # A new home with no profile, where the old has one, is put aside,
        # never removed: a start of this release before the old home was
        # put back would otherwise hide that home for good.
        if holds "$HOME_NEW"; then
            ASIDE="$HOME_NEW.unused"
            n=1
            while [ -e "$ASIDE" ]; do ASIDE="$HOME_NEW.unused$n"; n=$((n + 1)); done
            mv "$HOME_NEW" "$ASIDE" 2>/dev/null && say "$HOME_NEW, which held no profile, put aside as $ASIDE"
        else
            rmdir "$HOME_NEW" 2>/dev/null
        fi
        # Never into a folder left there: mv would move the old home inside it.
        if [ ! -e "$HOME_NEW" ] && mv "$HOME_OLD" "$HOME_NEW" 2>/dev/null && [ -d "$HOME_NEW" ] && [ ! -e "$HOME_OLD" ]; then
            say "$HOME_OLD moved to $HOME_NEW"
        else
            DXL_HOME="$HOME_OLD"
            say "$HOME_OLD could not be moved to $HOME_NEW; it is used where it is"
        fi
    fi
elif [ -d "$HOME_OLD" ]; then
    rmdir "$HOME_OLD" 2>/dev/null
fi
mkdir -p "$DXL_HOME" && printf '%s' "$NOTE" > "$DXL_HOME/launch.log"

# For the engine, which the launcher starts: it links the vendor SDL2 in
# /usr/trimui/lib, the device's only display path for it. The launcher
# itself links nothing of the device's. No SDL_ variable here: the engine's
# SDL2 would read it too.
export LD_LIBRARY_PATH="/usr/trimui/lib:/usr/lib:/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"

echo 1 > "$RUN/stay_awake"

# spruceOS's shutdown -- the power key held, the battery at 1%, a restart --
# kills the app at once: save_poweroff.sh makes its lock, with its pid in
# it, and some 1.4 s later sends kill -9 to the last process down the line
# from the command it started, or to every process at the first level with
# more than one (its pgrep -P finds none under two); what still holds the
# card goes at least 1.7 s after that. Seen within a second -- a read that
# times out on a fifo of the watch's own, no process started to wait --
# the launcher is stopped as a signal stops it: the engine, passed SIGTERM,
# quits, writing the profile's inis, and the launcher records the run's
# end. The launcher runs under a shell of its own beside the watch, which
# stays while launch.sh does: the kill finds the two here and takes them,
# never the launcher or the engine (bugs.md LPORT.17). A lock whose owner
# is gone is no shutdown.
PARENT=$$
shutting_down() {
    [ -d "$RUN/save_poweroff.lock" ] || return 1
    owner=""
    { read -r owner < "$RUN/save_poweroff.lock/pid"; } 2>/dev/null
    [ -n "$owner" ] && kill -0 "$owner" 2>/dev/null
}
watch_shutdown() {
    # A sh whose read has no -t (dash) sleeps instead.
    tick() { sleep 1; }
    fifo="$RUN/dxlauncher-watch.$PARENT"
    if [ -z "$(read -r -t 1 tock </dev/null 2>&1)" ] && mkfifo "$fifo" 2>/dev/null; then
        exec 3<>"$fifo"
        tick() { read -r -t 1 tock <&3; }
    fi
    rm -f "$fifo"
    until shutting_down; do
        kill -0 "$PARENT" 2>/dev/null || return 0
        tick
    done
    for shell in $(pgrep -P "$PARENT"); do
        launcher=$(pgrep -P "$shell" 'deusex-launcher$') && break
    done
    [ -n "$launcher" ] && kill -TERM $launcher
    while kill -0 "$PARENT" 2>/dev/null; do tick; done
}
watch_shutdown </dev/null >/dev/null 2>&1 &
WATCH=$!

(./deusex-launcher "$@"; exit $?)
status=$?

kill "$WATCH" 2>/dev/null
rm -f "$RUN/stay_awake"
printf "\033c" > /dev/tty0

exit $status
