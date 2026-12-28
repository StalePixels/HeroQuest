# Tests

| Variable | |
|---|---|
| `TICKS` | the program `z88dk-ticks`, a Z80 emulator |
| `PINESY` | a MAME with the driver `specpls3`, for `test/plus3` |
| `HQ_HARNESS` | the folder of pinesy-harness, for `test/next` |
| `HQ_IMAGES` | a folder for SD card images, for `test/next` |
| `HQ_BUILD` | `release` or `debug`: the NEX for `test/next`. `debug` is the default |

The disk image must be in `original/`. No test uses the sound card.

- `rules/rules.py [-n ACTIONS] [-s SEED] [-k SEEDS] [QUEST ...]` plays quests twice: with the original's own code in `z88dk-ticks`, and with `src/rules` compiled for this computer. Both get the same random numbers. After each action the board, the heroes, the monsters, the texts and the sounds must be the same.
- `rules/z80.py [-r] [QUEST ...]` compares the rules as zsdcc compiles them with those of `rules.py`. `-r` is for the options of the release.
- `sound/sound.py` compares the registers of the AY in each frame with those of the original's player, for its songs and its sounds.
- `tools/map/check.py` decodes every item of `tools/map/map.json` from the disk.
- `tools/masks.py check` compares the pictures with their masks, and `tools/clean.py FILE ...` looks for parts of the disk in the NEX and in other files.
- `next/play.sh STEPS` starts the NEX from NextZXOS in the emulator and plays the steps of a file. `next/drive.lua` has the list of what steps can do. The pictures and the log are in `build/runs/`.
  - `first.lua` goes from the start to the first turn, `tour.lua` through the pages of a turn, `menus.lua` through the shop, the heroes with a save and a load, and the controls.
  - `download.lua`, with `HQ_SCENE=download`, starts without the disk image. It needs the network, and runs at real speed.
  - `auto.lua` plays the quest in `HQ_QUEST` by random for `HQ_TURNS` turns, and looks for a program that stops.
  - `finish.lua` plays quest 1 to its end and back to the menu.
  - `screens.lua` goes through 40 screens that are the same in each run. Run it with two builds, then `next/screens.py debug release` compares their pixels. A fault of the compiler in the drawing shows only here.
  - `fight.lua` attacks a monster and waits for Morcar's turn. `rooms.lua` shows each room of the quest in `HQ_ROOMS`. `pace.lua` measures a walk in the busiest room.
- `plus3/run.sh STEPS OUT` plays the original in the same way. `plus3/drive.lua` has the list for it.
