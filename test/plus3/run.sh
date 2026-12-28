#!/bin/sh
# run.sh STEPS OUT [SECONDS]: plays the original in a +3 of MAME.
# STEPS is a Lua file (see drive.lua). The snapshots, dumps and log go to OUT.
# The first run saves the machine at the menu, in build/orig, and later runs start there.
: "${PINESY:?names the emulator, a MAME with specpls3}"
STEPS=$1; here=$(cd "$(dirname "$0")" && pwd); mkdir -p "$2"; out=$(cd "$2" && pwd)
rm -f "$out"/*.png; cp "$here/../../original/Hero Quest.dsk" "$out/disk.dsk"
state="$here/../../build/orig/state"; mkdir -p "$state"
seconds=$((${3:-60} + 100))      # the clock of a saved state goes on from its load
saved=; [ -f "$state/specpls3/menu.sta" ] && saved=1
HQ_SAVED=$saved HQ_STEPS="$STEPS" HQ_OUT="$out" SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout -k 5 "${HQ_WALL:-25}" "$PINESY" -- specpls3 -flop1 "$out/disk.dsk" \
  -video none -sound none -nothrottle -skip_gameinfo -noplugins -seconds_to_run "$seconds" -state_directory "$state" \
  -autoboot_script "$here/drive.lua" -autoboot_delay 0 -cfg_directory "$out" -nvram_directory "$out" -snapshot_directory "$out" >"$out/log" 2>&1
s=$?; rm -f "$out/disk.dsk"; exit $s
