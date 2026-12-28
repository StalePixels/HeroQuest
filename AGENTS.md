# HeroQuest

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/HeroQuest.nex`. `make release` builds `build/release/HeroQuest.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How the game works

| Path | What it is | Where |
|---|---|---|
| `src/main.c` | start, clock, and what file calls read and write | main memory |
| `src/asks.c` | what the rules ask for: boxes, questions, waits, sounds, a new view | main memory |
| `src/blit.c`, `src/text.c` | copies to Layer 2 and to the sprites; the original's texts | main memory |
| `src/input.c`, `src/sound.c` | keys, joystick and pointer; the output to the two AYs | main memory |
| `src/rules/world.c`, `dice.c` | the state, rooms and what is seen; random numbers | main memory |
| `src/rules/` | the other rules: steps, turns, searches, fights, sight, magic, Morcar, a quest's start | bank 16 |
| `src/view/` | the room, its figures, the map, the fight | bank 17 |
| `src/ui/`, `src/files.c` | menus, a hero's turn; the only code that reads the card | bank 18 |
| `src/tune.c` | the player of the original's music and sounds | page 24 |

`src/game.h` has the page plan and the interfaces. `src/rules/rules.h` has the state and the interface of the rules. `docs/map.md` describes the original.

### Memory

- MMU0 has 0xA800 to 0xC7FF of the original, so `ORIG(address)` is a pointer to its tables and texts. MMU1 has the board, the map for the line of sight and the texts of the menus. No ROM is mapped in play. Only `files.c` maps it, for its calls, and the interrupt does nothing meanwhile (`quiet`). A call of `load_group` or `load_palette` anywhere else ends in a reset.
- MMU2 is the window for what is written, MMU3 for what is read. Nobody puts them back. The interrupt uses MMU3 and does.
- Small tables from the original's code are in `lore[]`, put together from `LORE_LIST`. The numbers `LORE_*` are places in it: change both together.
- The frame takes the pages of the region `game` when all other pictures are made.
- The texts of the original have places for numbers and names. The program writes them there, as the original does.

Banks call each other through main memory, with `FAR`. `src/ui/far.h` has macros with the names of the rules, so those calls look like local ones. `sp.py audit` lists them all; what must not be in the list is a variable, or a function that is called without `FAR`.

### Rules

- `src/rules/` changes the state and never draws. It has no hardware in it and compiles for the computer too, with `HOST`.
- A comment with `a fault` marks a mistake of the original that is here on purpose.
- The dice depend on the R register and on the time between two of them: `dice.c`. The order of the dice is part of the rules.
- After a change there, run `test/rules/rules.py`, then `test/rules/z80.py`.

### Time

`frame()` waits for the next 50th of a second. At 60 Hz it lets every sixth frame go by, and so does the sound. A pass of the original is `PASS_FRAMES`. The program waits in the place where the original does: there is no other clock.

### Picture

Layer 2 has two buffers. A room is built on the hidden one: the frame, then for each cell from the back its walls and floor, then the things by their depth. Figures are sprites of 2 x 3 patterns, at most ten. What stands in front of a figure, or a box over it, is cut out of its patterns before they go to the hardware (`figures.c`).

A room has one of ten colours. The first 48 indexes of the set `room` are grey in the file, and `room_colours` tints them.

The pictures come from `tools/art/`: `figures.py`, `room.py` and `scenes.py` paint them from the bits of the original, with the ramps in `palette.py`. After a change:

```
python3 tools/art/figures.py && python3 tools/art/room.py && python3 tools/art/scenes.py
python3 tools/masks.py palette common art/figures/frame16.png
python3 tools/masks.py palette room art/walls/wall_left.png
python3 tools/masks.py palette loading art/loading/screen.png
python3 tools/masks.py make
```

`tools/art/sheet.py` puts painted pictures on one sheet.

`gfx/pictures.json` is made by `tools/map/tables.py` from `tools/map/map.json`, and that by `tools/map/items.py`.

### Sound

The original plays its sounds only when the music is off. Here the music has the first AY and the sounds the second, so both play. With the music off, only the sounds play.

### Tests

`test/README.md` says what each needs and checks. `tools/clean.py` looks for parts of the original in the NEX and in other files.
