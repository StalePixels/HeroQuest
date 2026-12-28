#!/bin/bash
# play.sh STEPS       plays the steps of a Lua file in the emulator (see drive.lua)
# HQ_HARNESS is the folder of pinesy-harness, and HQ_IMAGES one for SD card images.
# HQ_SCENE is play (the default), or download: no disk is on the card, and the program gets it from the network.
# HQ_BUILD is debug (the default) or release. The pictures are in build/runs/STEPS/SCENE/latest/.
set -e
: "${HQ_HARNESS:?is not set: the folder of pinesy-harness}" "${HQ_IMAGES:?is not set: the folder for SD card images}"
export HQ_GAME=$(cd "$(dirname "$0")/../.." && pwd) HQ_BUILD=${HQ_BUILD:-debug}
export HQ_DISK="$HQ_GAME/original/Hero Quest.dsk" HQ_MAP=$HQ_GAME/build/$HQ_BUILD/tmp/HeroQuest.map
export HQ_STEPS=$(cd "$(dirname "$1")" && pwd)/$(basename "$1") name=$(basename "$1" .lua)
export PINESY_HARNESS_PROBE=$HQ_GAME/test/next/drive.lua PINESY_HARNESS_RUNS=$HQ_GAME/build/runs/$name PINESY_HARNESS_IMAGES=$HQ_IMAGES/$name
export SDL_AUDIODRIVER=dummy
mkdir -p "$PINESY_HARNESS_RUNS" "$PINESY_HARNESS_IMAGES"
cd "$HQ_HARNESS"
exec ./run.py "$HQ_GAME/test/next/${HQ_SCENE:-play}.scn"
