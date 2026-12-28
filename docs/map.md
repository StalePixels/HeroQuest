# The map of the original

What is on the disk, how to decode it, and how the game works. Addresses are those of the running +3 game. `tools/map/map.json` has the place of each item in the disk image, `tools/map/orig.py` gives the memory, and `tools/map/check.py` decodes everything.

## The disk

Nine sectors of 512 bytes on each track, in order. Track 0 is reserved, the directory is at the start of track 1, and blocks have 1K. Each file has a +3DOS header of 128 bytes. The files are plain: nothing is packed or scrambled.

| File | Bytes | Address | Bank | What |
|---|---|---|---|---|
| `DISK` | 93 | | | the BASIC loader: loads `SCREEN` and `GAME`, starts 0x6D7E |
| `SCREEN` | 6912 | 0x4000 | | the loading screen |
| `GAME` | 39934 | 0x6400 | 0 at 0xC000 | the engine, its tables and most pictures |
| `LEV1` | 12286 | 0xD000 | 1 | quests 1 to 7 |
| `LEV8` | 16382 | 0xC000 | 3 | quests 8 to 14, two scenes |
| `MUSIC` | 16382 | 0xC000 | 4 | the sound player, its songs, six scenes |
| `SHOP` | 16382 | 0xC000 | 6 | the frame, the menus, the furniture |
| `PICS` | 3392 | 0xC000 | 7 | two fonts, two scenes |

The start loads the five banks, clears the space from 0x6441 on, sets IM 2 with the handler at 0x6F96, and calls the sound player once for each interrupt.

The menus are 0x11EE bytes at 0xDB58 of `SHOP`. They go to 0x5B00 before they run, with their entry at 0x5B00, and the entry that sets up a quest at 0x5B3F.

Bytes in no item: sectors that were never written (0xE5), the rest of the last block of each file, single bytes between tables, `MUSIC` 0xDBA5 to 0xDBCC (code that nothing calls), and `PICS` from 0xCD40.

## Pictures

A set bit is ink. In the game's view ink is black and paper is the colour of the room.

| What | Where | Format |
|---|---|---|
| figures | 0xC232: 64 entries of width in pixels, height, address | 24 pixels wide, no mask. The plotter clears 2 pixels on each side of an ink pixel first (the table that it builds at 0x6800), and ORs then |
| chest, throne | entries 64 and 65 of the same table | 24x21, 16x31 |
| walls, doors, arches | 0xC5BF, ten pictures | 24x50 |
| floor cells | 0xC33A: address for the thing values 0x30 to 0x3B | a diamond of 48x24. Rows of 4, 5, 6, 6, 5 and 4 bytes, four rows of each, all from the left edge of the cell |
| furniture | 0x88C8: entries of 6 bytes for the values 0x4B on: width in bytes less 1, height, dx, dy, address in `SHOP` | 40 or 48 pixels wide |
| arrow | 0xC553, and its mask at 0xC583 | 24x8 for each of two pixel offsets |
| map tiles | 0xB24B, 32 of 8x8 | lines of walls and doors, then symbols |
| furniture on the map | 0x9498: entries of 8 bytes for the values 0x4B on: offset on the screen, address in `SHOP`, length, width in bytes, height | ORed on the map |
| fonts | 0xB34B, and `PICS` 0xC000 (the same) and 0xC220 (plain) | 68 characters of 8x8 from code 0x30 |
| scenes | 0x9ACF: 5 entries for a wounded hero, 0x9ADE: 13 for a dead monster, of address and bank. 0xED00 of `MUSIC` when nobody is hurt | 128x64, and then 16x8 colours |
| frame | `SHOP` 0xC000 | a screen of 6912 bytes |

Heroes have 12 figures: 3 for each of four ways. The frame number of the first of them is in the record of the hero: a base for the hero (0x852D) and 3, 0, 9 or 6 for the way south, east, west or north (0x8532).

### Text

The text routine (0x8C21) takes a script: `FB n` a colour, `FF lo hi` a place in the screen buffer (column = low 5 bits, row of pixels = the rest / 32, with row 0 at line 16 of the screen), `FC lo hi width height` a frame, `FE` no colour, `FA` the end, and characters from 0x30. 0x5F is a space.

A box (0x8DF9) starts with its place, width and height, and then has its characters. It draws a frame of one character around them.

## A quest

14 quests: a table of addresses at 0x66E6 of the menus. The first 7 are in `LEV1`, the others in `LEV8`. A quest starts with 2 planes of 512 bytes. Each has 26 columns and 19 rows.

| Offset | What |
|---|---|
| 0 | rooms: bits 0 to 5 the number of the room, 0 for rock. Bit 6 is set when the cell has been seen, and bit 7 when the cell or the one before it has |
| 512 | walls: bit 7 a wall on the north side (to y - 1), bit 6 on the west side (to x - 1), bit 5 a door in the north wall, bit 4 a door in the west wall, bit 3 the door is secret, bit 2 it is open, bit 0 the wall is not drawn in the view |
| 1024 | for each of four heroes: x, y, first figure |
| 1036 | for each of 43 rooms: what a search for treasure finds, then for each what a search for traps finds. 0 the usual, 0xFF searched, else a special find |
| 1122 | a head: offsets from here of the briefing, its length, of the monsters, their length, of the contents, and a byte with their number |

A third plane, the contents, is empty and gets its things from the list of x, y and value. Values: 1 to 25 a monster, 0x30 fallen rock, 0x31 rock that fell during play, 0x32 a hidden pit, 0x33 a pit, 0x34 a loose roof, 0x35 nothing, 0x36 a spear, 0x37 only a mark, 0x38 to 0x3B the stairs, 0x40 a chest, 0x41 a throne, 0x42 to 0x4A a cell that has a part of furniture in it, 0x4B to 0x5B the cell from which a piece of furniture is drawn.

A room has a record of 4 bytes at 0xC474: x and y of the corner of its view, its colour, and 0 until somebody has been there. Rooms 1 to 20 are parts of the corridors.

## The records

**A hero**, 26 bytes from 0xA9EB: Barbarian, Dwarf, Elf, Wizard, and Sir Ragnar.

| Byte | What |
|---|---|
| 0 | not 0: in the game |
| 1, 2, 3 | x, y, room |
| 4 | address of the cell in the plane of walls |
| 6, 7 | body points, mind points |
| 8 | figure |
| 9 | gold, 2 bytes |
| 11 | spells, 12 bits: veil of mist, water of healing, sleep, tempest, swift wind, genie, then from byte 12 courage, ball of flame, fire of wrath, pass through rock, rock skin, heal body |
| 13 | bits: Borin's armour, wand of recall, talisman of lore, Orc's Bane, spirit blade |
| 14 | weapons: staff, short sword, broad sword, battle axe, crossbow, hand axe, spear |
| 15 | bits 0 to 3: shield, helmet, chain mail, armour. 4: was asked about the gold of quest 10. 5: carries it. 6: carries the gold of Magnus. 7: has a toolkit |
| 16 | bits: strength, resilience, healing, healing, holy water, speed, heroic brew |
| 17, 18, 19, 23 | which of bytes 14, 13, 15 and 16 are in use |
| 20, 21 | attack dice and defence dice with nothing |
| 22 | the spell that is chosen, 1 to 12 |
| 24 | bits: 0 veil of mist, 1 asleep, 2 in a tempest, 3 swift wind, 4 courage, 5 passes through rock, 6 rock skin, 7 will pass through rock in the next turn |
| 25 | number |

Most body points: 8, 7, 6, 4 (0x7E59).

**A monster**, 10 bytes from 0x6C0C, 25 of them. 0: 0 none, bit 7 set while nobody has seen it. 1 to 5 as a hero. 6: bit 0 it takes part, bit 1 in a tempest, bit 2 asleep. 7: body points in the high half, mind points in the low half. 8: picture and name, 0 to 12: goblin, orc, fimir, chaos warrior, skeleton, zombie, mummy, sorcerer, Ulag, Grak, Balur, and the Witch Lord twice. 9: kind, 0 to 19.

**A kind**, 5 bytes from 0xAA92: moves, attack dice, defence dice, and the address of a routine for its death. What the hero of the turn gets for each kind that has one:

| Kind | Gold | Also |
|---|---|---|
| 8 | 100 | |
| 10 | 150 | for each of the four heroes, dead ones too |
| 14 | 10 | |
| 15 | 20 | |
| 16, 17 | 30 | |
| 18 | 30 | Orc's Bane |
| 19 | 200 | |

**The view.** A room shows at most 30 cells. 0xB737 has the offset of each from the corner, 0xC3D0 the place of its floor in the buffer, and 0xC40C the point of the screen from which things are drawn: y, then x. 0xB772 gives the cell for x - corner and 5 rows of y - corner. A thing stands with its foot at y + 15 and its middle at x + 24. Things are drawn by depth: 3 * cell, and 1 more for a figure or furniture, 2 more for an arch on the near side.

## The course of a game

A turn of all: Barbarian, Dwarf, Elf, Wizard, then Sir Ragnar when he is found, and then Morcar with the monsters. The quest is over when nobody is left in it. In quest 2 it goes on while Sir Ragnar lives.

### The start of a turn

1. In a tempest: the turn is lost, and the tempest ends. When the hero is asleep too, a die decides if they wake.
2. Asleep: they wake when the die shows 5, else the turn is lost.
3. Movement dice: 2. With armour in use, with the gold of Magnus, and for Sir Ragnar: 1. A potion of speed doubles the number and so does swift wind, at most 6.
4. The dice roll, and the figure blinks, until fire.

### Dice

One routine gives all random numbers (0x9BE7): `b` is the R register / 2, with the carry flag as bit 7, and the result is (2 - b) mod 6, from 0 to 5. For b = 0 it counts 256. A second result is R itself. A row of dice takes R again for each die, after the time of the one before, so the dice of a row depend on each other.

A combat die (0xAA81) maps 0 to 5 to skull, white shield, black shield, skull, white shield, skull.

### Movement

Fire on the floor walks to the nearest of the 52 cells of the view: |dx| / 2 + |dy|, halved, and the last of equal ones. The hero goes only in a straight line. Fire on one of the four arrows goes one step.

A step needs a move left, no turn-ending act since, a free cell and no wall. A wall lets a hero pass who passes through rock, when there is a room behind it. A closed door opens, a secret one stops. The door that a hero went through last does not let them back until they go through another one.

A cell with a monster, rock, or something from 0x40 on stops the step. From 0x32 to 0x36 the thing sets something off (0xA25E), and the walk ends:

- hidden pit: it becomes a pit. 1 body point, and the turn's movement is over.
- pit: the same, when a combat die is not a skull.
- spear: the same, when the die is not a skull. The spear is gone.
- loose roof: it stays loose. A die of 0 to 3 does nothing. At 4 a helmet that is worn saves. Else 1 body point. In quest 5 it opens the cell (25,6) in place of this, and rock falls on (25,7). In quest 12 it works when all four have been under it or are gone, with (1,0) and (0,0). Another hero on that cell loses 1 body point (a fault: three dice roll for it, and the result is not used), and then no rock falls unless they die.

The stairs end the quest for the hero. A new room shows as soon as the hero is in it, with no walk. Room 0 in quest 10 is a portal: two dice give one of 11 places (0x85D5), again until it is another room.

### Seen and awake

Entering a room shows its cells, and wakes its monsters. From the hero, the four straight lines are seen too, up to a wall or a closed door, and monsters on them wake. In columns 12 and 13 both columns count. Quest 10 has no such lines. The cell of the doors that somebody opens or finds shows the room behind.

Rooms with an event at the first entry: quest 2, room 22: Sir Ragnar is free, all of the map is seen and all monsters wake. Quest 6, room 29: each hero gets their equipment back, which was taken at the start. Quest 10, room 24: the offer of 5000 gold, once for each hero. Who takes it cannot attack or defend. Quest 12, room 31: the Witch Lord wakes.

### One act in a turn

Attack, a spell, or a search. After a move it also ends the movement. Sir Ragnar has none of them.

**Search for traps and doors.** Secret doors of the room open, pits show, spears are gone, and a loose roof counts as found. A special find of the room comes first, once.

**Search for treasure.** Not while a monster is in the room that takes part. A special find, or a card. 25 cards, mixed at the start of the quest: 0 to 8 gold (0xB713), 9 to 13 a potion, 14 heroic brew, 15 holy water, 16 nothing, 17 to 19 a trap that costs 1 body point, 20 to 24 a wandering monster. Gold, traps and monsters go under the pile again, the others are out. A wandering monster is record 0, and it attacks at once. With no free cell beside the hero, the next card counts. In quest 10 a ghost comes in its place.

The pile is mixed by the ROM: c = 128 + (R / 8), then c passes of 24 swaps of neighbours, each when bit 3 of the next byte from (0x06FC + c) * 2 + 1 on is set. So there are 16 orders.

**Attack.** The target must be a monster that takes part, on a cell that has been seen. A line of pixels on the map, drawn with walls, furniture and figures in ink, must reach it, with no ink more than 3 pixels before the end. The line has a fault: its sum has 8 bits, so a long one can bend. Beside the hero every weapon works but the crossbow. Across a corner, those with bit 7 in the table at 0xAA87. From afar, those with bit 4 or 6. A hand axe and a spear are gone after the throw, also when the target cannot be seen.

| Weapon | Dice | Byte |
|---|---|---|
| nothing | byte 20 of the hero | the one of the last attack (a fault) |
| staff, short sword | 2 | 0x81 |
| broad sword | 3 | 0x02 |
| battle axe | 4 | 0x03 |
| crossbow | 3 | 0xD2 |
| hand axe | 2 | 0x61 |
| spear | 2 | 0xE1 |

Orc's Bane has 2 dice, the spirit blade 3, and 4 against the undead (pictures 4 to 6). A potion of strength adds 2, and courage adds 2. Against a Witch Lord (kinds 11 and 12) only the spirit blade has dice. Skulls against black shields: one more skull kills any monster. A heroic brew gives a second attack, and Orc's Bane does against an orc, once in a turn.

**A monster attacks.** The hero has 0 dice with the 5000 gold, else 2, with chain mail 3, with armour or Borin's armour 4, and 1 more each for a shield and a helmet, 2 for resilience, 2 for rock skin. White shields count. Each skull more costs 1 body point.

**Spells.** With the wand of recall, two in a turn. The table at 0x7B6D has the targets: bit 0 a hero, bit 1 a monster, bit 2 a cell. A line must reach the target, as for an attack, but not for the genie, fire of wrath, oneself, or in the same room (from room 21 on). The spell is gone in any case, but for a Witch Lord: he deflects it, and the hero keeps it.

| Spell | What |
|---|---|
| veil of mist | no monster goes to the hero until the end of Morcar's turn |
| water of healing, heal body | 4 body points, at most the first number |
| sleep | a white shield deflects it. A monster sleeps until R is 5 |
| tempest | the target loses a turn |
| swift wind | the movement dice are doubled |
| genie | shows the room of a cell that nobody has seen, or attacks with 5 dice |
| courage | 2 more attack dice |
| ball of flame | 2 dice: 2 body points, 1 less for each white shield |
| fire of wrath | 1 body point, unless the die shows a white shield |
| pass through rock | this turn. When the Wizard has moved: the next turn |
| rock skin | 2 more defence dice |

Any body point kills a monster.

**Things.** Healing gives 4 body points. Holy water should kill the skeletons, zombies and mummies of the room. It never does (a fault): it compares the number of the room with a byte that has the marks for seen cells too. The others count at their time. A battle axe and a shield are not in use together. The toolkit disarms the traps beside the hero or under them: the Dwarf always. For the others the original means a die and tests R (a fault), so it fails when R is 0, and then costs 1 body point.

### Morcar

For each monster that is awake and takes part: asleep, it wakes when R is 5. In a tempest it waits. Else it tries the heroes in their order. Only a hero in the same room counts, with no veil of mist. It goes along the longer side first, and turns when something is in the way. When it comes beside the hero it attacks. When it cannot get there, it stays where it is and tries the next hero. The original counts its moves and never looks at the count (a fault).

### Rewards

Quest 1: 100 gold for the first who is out. Quest 2: 200 for the one who found Sir Ragnar, or a share for all: 200, 100, 66, 50. Quest 4: 200 for each of the three chests, also for who keeps the gold. Who goes back for another chest counts as gone from the quest already (a fault). Quest 7: 100. Quest 10: the gold of the mine is worth nothing.

### Between quests

Gold buys weapons, armour and a toolkit. The table at 0x66B2 has 4 bytes for each: armour bit, weapon bit, price. The Wizard can buy only the first, the staff, and a toolkit. A new hero starts with nothing. Of the four sets of spells the Wizard takes one, then the Elf one, and the Wizard has the rest. Without the Elf, the Wizard takes three. Without the Wizard, the Elf takes one. Quest 8 takes the spells of fire away.

The menus can save a hero, the 26 bytes of the record, and load one. The last line of the first menu loads the program of another disk.

## Controls

The pointer moves 4 pixels to the side and 2 up or down in each pass, and twice as many after 6 passes. Keys: Z left, X right, O up, K down, SPACE fire. Kempston: port 0x1F.

The icons are a list at 0xB57B, of 6 bytes each: x from, x behind, y from, y behind, and a routine. They count characters from the point (12,2) of the pointer. In order: a step west, south, north, east, search, end of the turn, map, things and spells, attack, open doors. The other pages have lists of the same form.

## Time

A pass of the main loop takes 4 interrupts. The walk to the next cell takes 12 passes, with 4 pixels across and 2 up or down in every second one.

## Sound

The player (0xD388 in `MUSIC`) has a function in A: 0 a frame of the music, 1 the instruments again, 2 start song D, 3 fade out, 4 start sound E, 5 silence. The interrupt calls 0 and then 1, so instruments go on twice in a frame. Sounds play only when the music is off.

- 0xC000: addresses of the songs, of the sounds, and of the instruments. A song has for each of three channels the address of a list of patterns. A list ends with 0, to start again, or 0xFFFF.
- A pattern has notes 0 to 0x5F, and commands: 0x60 the end of a loop, 0x61 n a loop, 0x62 a call, 0x63 a jump, 0x64 n transpose, 0x66 to 0xBF the length of a note, 0xC0 to 0xDF the instrument, 0xE0 a slide with 3 bytes, 0xE1 to 0xEF the loudest volume, 0xF0 to 0xFE the frames of a step, 0xFF the end.
- An instrument has the length and the period of a click, vibrato, its delay, and the addresses of three lists: steps of the note, steps of the noise, and volumes with their times.
- A sound has a time, and the same three lists with more commands. Its list of noise has a fault: the place is stored with its two halves mixed up. A sound starts with what the one before left.
- 0xDC08 has the periods of 96 notes, 0xDCC8 those of the noise, and 0xDD28 how much each note wobbles.

Song 0 is silence, 1 is for a quest, 2 for the menus. Sounds: 0 a step, 1 a spell, 2 a blow, 3 a wound, 5 the dice, 6 an icon, 7 out of the quest, 8 a door.
