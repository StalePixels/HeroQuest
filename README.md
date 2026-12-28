# HeroQuest Enhancer

A mod for the ZX Spectrum Next of the Spectrum game HeroQuest, by Gremlin Graphics, with 256-colour pictures, hardware sprites that walk smoothly, and music and sounds together. All 14 quests are there, with the rules, the dice and the monsters of the original. The start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/title.png" width="256" height="192" alt="The loading screen with the name of the game over skulls"> <img src="docs/screenshots/room.png" width="256" height="192" alt="Four heroes and three monsters in a room with stairs"> <img src="docs/screenshots/fight.png" width="256" height="192" alt="A goblin in the scene that shows its death">

Up to four heroes, the Barbarian, the Dwarf, the Elf and the Wizard, go into the dungeons of Morcar, one turn after the other. One player can move them all, or each hero has a player.

## Get the game

The game is on SPUN, the Next's package manager: [HeroQuest Enhancer](https://spun.nextbestnetwork.com/catalogue/uo4nnl). On a Next with SPUN:

```
.spun get uo4nnl
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/uo4nnl/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/heroquest](https://www.stalepixels.com/dev/spooge/heroquest/).

## Start it

Open `HeroQuest.nex` in the NextZXOS Browser. The first run downloads the original disk image through the Next's WiFi and saves it beside the NEX. Later runs need no network. You can also put the file there yourself:

| File | Bytes | CRC32 |
|---|---|---|
| `Hero Quest.dsk` | 199680 | `CEB5F071` |

The program checks it at each start, and never writes over a file that is on the card.

## Play

| Keys | |
|---|---|
| Z, X | left, right |
| O, K | up, down |
| SPACE | fire |

A Kempston joystick works too: switch it on in SET CONTROLS. There you also switch the music on and off, and choose plain letters.

PLAY GAME asks which spells the Wizard and the Elf take, and then for the quest.

**A turn** starts with the dice: they roll until you press fire. Then move the pointer. Fire on the floor walks there in a straight line. The icons at the bottom:

| Icon | |
|---|---|
| Four arrows | one step |
| Key | opens the doors beside the hero |
| Bag | things and spells: fire takes one into use |
| Golden bowl | searches for traps and secret doors, or for treasure |
| Sword | attacks. Choose the target on the map, or first another weapon |
| Parchment | shows the map |
| The small figure beside the skulls | ends the turn |

A hero can move and then do one act, or act first and then move: an attack, a spell or a search. A search for treasure works only when no monster is in the room.

**A fight.** Each skull of the attacker that the other has no shield for is a hit. Any hit kills a monster. White shields protect heroes, and black ones monsters.

A hero leaves by the stairs. What they found stays theirs for the next quest, and BUY EQUIPMENT sells better weapons and armour for gold. CREATE CHARACTER names a hero, brings a new one in place of one that died, and saves or loads one. A saved hero is a file beside the NEX, such as `SIGMAR.hrq`.

LOAD OTHER was for a disk with more quests. This program does not have one, so it answers DISK ERROR.

## Build

You need git, GNU make, Python 3.9 or later, and Docker with `z88dk/z88dk:latest`.

```
git submodule update --init
make            build/debug/HeroQuest.nex
make release    build/release/HeroQuest.nex
```

The build does not need the disk. The tools that make the pictures do, in `original/`, and they need Pillow.

`game.cfg` has the settings of the start-up. [docs/map.md](docs/map.md) describes the original, and [AGENTS.md](AGENTS.md) this program.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
