/* The rules: docs/map.md. They change the state and never draw. What a player
 * must see or hear, they ask for with the functions at the end of this file.
 * They have no hardware in them, and compile for the computer too, with HOST. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

/* The engine's tables as they are in the player's file, from 0xA800 on. */
#define TABLES_FIRST 0xA800U
#ifdef HOST
extern uint8_t tables[8192];
#define ORIG(a) (tables + ((uint16_t)(a) - TABLES_FIRST))
#elif defined(FLAT)                     /* test/rules/flat.c, on a Z80 */
#define ORIG(a) ((uint8_t *)((uint16_t)(a) - TABLES_FIRST + 0xC000U))
#else
#define ORIG(a) ((uint8_t *)((uint16_t)(a) - TABLES_FIRST))     /* its page is in MMU0 */
#endif
#define ORIG16(a) ((uint16_t)(ORIG(a)[0] | (uint16_t)ORIG(a)[1] << 8))

/* Small tables from the engine's code, put together by the loader. */
#define LORE_FIGURES 0          /* the first figure of each hero, then 4 bytes: what a way adds */
#define LORE_PORTALS 9          /* 11 places: room, x, y, offset of the door */
#define LORE_TRAPS   53         /* for the things 0x32 to 0x36: what comes in their place, and the kind of the trap */
#define LORE_BESIDE  63         /* 9 pairs: this cell, the 4 beside it, the 4 across a corner */
#define LORE_TARGETS 81         /* the targets of 12 spells */
#define LORE_MOST    93         /* the most body points of 4 heroes. Sir Ragnar has a byte of code there: no limit */
#define LORE_CHESTS  98         /* 3 chests of quest 4: x, y */
#define LORE_SHARES  104        /* 5 words: the reward for each when it is split */
#define LORE_POTIONS 114        /* the bits of 5 potions */
#define LORE_PIECES  119        /* 17 pieces of furniture on the map, 8 bytes each: 0x9498 of the map */
#define LORE_NAMES   255        /* 5 names of heroes, 10 bytes each */
#define LORE_FACES   305        /* the figure of each hero in a fight */
#define LORE_PANEL   310        /* three scripts: gold, moves, points */
#define LORE_FURNITURE 349      /* 17 pieces in the view, 6 bytes each: 0x88C8 of the map */
#define LORE_WAYS    451        /* what the page of things shows, for each hero: 0x964E */
#define LORE_PAGE    456        /* its 10 places for fire, 6 bytes each: 0x7FB9 */
#define LORE_MASKS   516        /* which of those places count: 4 bytes with spells, then 4 without */
#define LORE_SIZE    524
#define LORE_LIST { { 0x852D, 9 }, { 0x85D5, 44 }, { 0xA25E, 10 }, { 0x81CE, 18 }, { 0x7B6D, 12 }, { 0x7E59, 5 }, \
                    { 0x9142, 6 }, { 0x8F51, 10 }, { 0x82C5, 5 }, { 0x9498, 136 }, { 0x7834, 50 }, { 0xA407, 5 }, \
                    { 0x925E, 12 }, { 0x92AD, 10 }, { 0x92B7, 17 }, { 0x88C8, 102 }, { 0x964E, 5 }, { 0x7FB9, 60 }, { 0x7FF5, 8 } }
#define LORE_PARTS 19
extern uint8_t lore[LORE_SIZE];

#ifdef HOST
#define PACKED __attribute__((packed))
#else
#define PACKED                          /* zsdcc puts nothing between the fields */
#endif

/* --- the state -------------------------------------------------------------- */

/* 26 columns and 19 rows. The planes are one behind the other: the original
 * reads past the end of one, into the next. */
#define COLUMNS 26
#define ROWS    19
#define PLANE   512
typedef struct {
    uint8_t rooms[PLANE];
    uint8_t walls[PLANE];
    uint8_t things[PLANE];
} board_t;
#ifdef HOST
extern board_t the_board;
#define board (&the_board)
#elif defined(FLAT)
#define board ((board_t *)0xE000)
#else
#define board ((board_t *)0x2000)       /* its page is in MMU1 */
#endif

#define ROOM  0x3F              /* rooms */
#define SEEN  0x40
#define NEAR  0x80

#define WALL_N   0x80           /* walls */
#define WALL_W   0x40
#define DOOR_N   0x20
#define DOOR_W   0x10
#define SECRET   0x08
#define OPEN     0x04
#define UNDRAWN  0x01

#define T_ROCK    0x30          /* things: 1 to 25 a monster */
#define T_FALLEN  0x31
#define T_PIT     0x32
#define T_PIT_SEEN 0x33
#define T_ROOF    0x34
#define T_SPEAR   0x36
#define T_STAIRS  0x38
#define T_CHEST   0x40
#define T_THRONE  0x41
#define T_FURNITURE 0x4B

/* As the original has it, so a saved hero is the same 26 bytes. */
typedef struct {
    uint8_t alive, x, y, room;
    uint16_t cell;
    uint8_t body, mind, figure;
    uint16_t gold;
    uint8_t spells, spells2;
    uint8_t finds, weapons, armour, items;
    uint8_t weapon_on, finds_on, armour_on;
    uint8_t attack, defend, spell, items_on, flags, id;
} PACKED hero_t;
#define HEROES 5
#define BARBARIAN 0
#define DWARF     1
#define ELF       2
#define WIZARD    3
#define RAGNAR    4

#define F_BORIN    1            /* finds */
#define F_WAND     2
#define F_TALISMAN 4
#define F_BANE     8
#define F_BLADE    16
#define W_AXE      8            /* weapons */
#define W_CROSSBOW 16
#define A_SHIELD   1            /* armour */
#define A_HELMET   2
#define A_CHAIN    4
#define A_ARMOUR   8
#define A_ASKED    16
#define A_HOARD    32
#define A_MAGNUS   64
#define A_TOOLKIT  128
#define I_STRENGTH 1            /* items */
#define I_RESIL    2
#define I_HEAL     4
#define I_HEAL2    8
#define I_WATER    16
#define I_SPEED    32
#define I_BREW     64
#define H_VEIL     1            /* flags of a hero */
#define H_ASLEEP   2
#define H_TEMPEST  4
#define H_SWIFT    8
#define H_COURAGE  16
#define H_PASSES   32
#define H_ROCKSKIN 64
#define H_PASSES_NEXT 128

typedef struct {
    uint8_t type, x, y, room;
    uint16_t cell;
    uint8_t flags, points, picture, kind;
} PACKED monster_t;
#define MONSTERS 25
#define UNSEEN    0x80          /* type */
#define M_ACTS    1             /* flags of a monster */
#define M_TEMPEST 2
#define M_ASLEEP  4

extern hero_t heroes[HEROES];
extern monster_t monsters[MONSTERS];
extern hero_t *hero;            /* whose turn it is, or who is attacked */
extern uint8_t me;              /* the number of the one whose turn it is */
extern monster_t *foe;

extern uint8_t quest;           /* 0 to 13 */
extern uint8_t gone;            /* a bit for each hero who is not in the quest any more */
extern uint8_t sprung;          /* the same, with those who have been in the trap of quest 12 */
extern uint8_t alive_before[4]; /* the heroes of the player: 0 dead, 0xFF alive */
extern uint8_t finds_gold[43], finds_trap[43];
extern uint8_t room_known[43];

extern uint8_t moves;           /* left in this turn */
extern uint8_t acts;            /* of this turn */
#define ACT_MOVED 1
#define ACT_DONE  2
#define ACT_STOP  4
extern uint8_t once;            /* bit 0: Orc's Bane has struck twice. 1: a second spell */
extern uint8_t over;            /* 1: the turn is over */
extern uint8_t dice;            /* for the movement */
extern uint16_t last_door;
extern uint8_t trap;            /* 1 to 4: what the last step set off */
extern uint8_t walk;            /* steps that are left of a walk */
extern uint8_t walk_way;

extern uint8_t event;           /* the room has something for who comes in */
extern uint8_t event_had, woken;    /* quest 6: who has the equipment. Quest 12: the Witch Lord is awake */
extern uint8_t finder;          /* of Sir Ragnar */
extern uint8_t first_out, hoard;    /* quests 1 and 4 */
extern uint8_t found;           /* the search found something */
extern uint8_t deck[26], deck_n;

/* --- dice.c ------------------------------------------------------------------- */

uint8_t die(void);              /* 0 to 5 */
extern uint8_t die_r;           /* the R of the last one */
#define SKULL  0
#define WHITE  1
#define BLACK  2
uint8_t combat_die(void);
uint8_t skulls(uint8_t n);      /* n dice: how many show a skull */
uint8_t whites(uint8_t n);
uint8_t blacks(uint8_t n);
uint8_t move_dice(uint8_t n);   /* the sum of n dice */

/* --- world.c: main memory ------------------------------------------------------ */

#define CELL(x, y) ((uint16_t)row_starts[y] + (x))
extern const uint16_t row_starts[ROWS];
void room_enter(uint8_t room);  /* the first time counts */
extern uint16_t view_at;        /* the first cell of the view of the last room, and its number */
extern uint8_t view_room, view_colour, first_time;
void room_show(uint16_t cell);  /* the room of that cell is seen */
void room_mark(void);           /* all cells of the last room */
void lines_mark(void);          /* the four ways from the hero */
void wake(uint8_t room);
uint8_t view_begin(void);       /* the hero's room is the view. Returns its number */
uint8_t who_is_at(uint8_t x, uint8_t y, uint8_t but);   /* 0 nobody: a hero, not `but`, is 1; a thing 2; another room 3 */
extern hero_t *who;
void monster_dies(monster_t *m);
void gold(uint16_t n);
void rest(void);                /* no movement any more in this turn */

/* --- step.c ---------------------------------------------------------------------- */

#define WAY_SOUTH 0             /* y + 1 */
#define WAY_EAST  1             /* x + 1 */
#define WAY_WEST  2
#define WAY_NORTH 3
#define STEP_NOT   0
#define STEP_WALK  1            /* in the same room */
#define STEP_ROOM  2            /* into another one */
#define STEP_OUT   3            /* the stairs */
uint8_t step(uint8_t way);
void walk_to(uint8_t offset_x, uint8_t offset_y);       /* a cell of the map */
void trap_springs(void);
void room_event(void);
void doors_open(void);

/* --- turn.c ------------------------------------------------------------------------- */

uint8_t turn_begin(uint8_t n);  /* 0: that one has no turn */
void turn_dice(void);
void turn_end(void);
uint8_t quest_goes_on(void);
void hero_dies(uint8_t n);
void hero_out(void);

/* --- find.c -------------------------------------------------------------------------- */

void deck_mix(void);
uint8_t search_begin(void);     /* 0: not now */
void search_traps(void);
void search_treasure(void);
void special_find(uint8_t *find);

/* --- fight.c ------------------------------------------------------------------------- */

#define HIT_YES    0
#define HIT_HIDDEN 0xFF         /* not in sight */
#define HIT_FAR    0xFE
#define HIT_CLOSE  0xFD
uint8_t attack_begin(void);     /* 0: not now */
void attack_undo(void);
uint8_t attack(void);           /* on foe. Returns 1 when the hero may attack again */
void attacked(monster_t *m, hero_t *h);
extern uint8_t swords, shields; /* of the last fight */
extern uint8_t attack_dice, defend_dice;
extern uint8_t kind_of_attack;  /* a fault: with no weapon in use, it is that of the last attack */

/* --- sight.c --------------------------------------------------------------------------- */

uint8_t in_sight(uint8_t x, uint8_t y);

/* --- magic.c --------------------------------------------------------------------------- */

#define GROUP_ITEMS   0
#define GROUP_FINDS   1
#define GROUP_WEAPONS 2
#define GROUP_ARMOUR  3
#define GROUP_SPELLS  4
#define GROUP_TOOLKIT 5
#define GROUP_DROP    6
uint8_t use(uint8_t group, uint8_t n);      /* the n-th thing that the hero has of a group, from 0. 1: the page is over */
uint8_t spell_targets(void);
#define TARGET_HERO    1
#define TARGET_MONSTER 2
#define TARGET_CELL    4
void cast(uint8_t target, uint16_t cell);   /* 0 to 4 a hero, 5 the foe, 6 a cell */

/* --- morcar.c -------------------------------------------------------------------------- */

void morcar(void);
extern uint8_t path[24][2], path_n;

/* --- quest.c ---------------------------------------------------------------------------- */

void *quest_read(void *from);
void quest_begin(void);         /* after quest_read() */
extern uint8_t kit[4][5];       /* what quest 6 takes: from this byte of a hero's record on, so many */
extern const uint8_t kit_from[4], kit_size[4];
void hero_new(uint8_t n);
void kit_back(uint8_t n);       /* quest 6: the equipment that was taken */

/* The functions with more than one argument, for a call from another bank: arg has them. */
void walk_to_target(void);
uint8_t use_thing(void);
void cast_at(void);

/* --- what the rules ask for: src/asks.c --------------------------------------------------- */

void ask_box(uint16_t box);     /* the room, a box over it, a wait. Then the room again */
void ask_box_on(uint16_t box);  /* the same, over what is there */
uint8_t ask_yes(uint16_t box, uint16_t icons);
void ask_line(uint16_t text);   /* a text on the screen */
void ask_line_wait(uint16_t text);   /* 150 frames */
void ask_line_long(uint16_t text);   /* 200 */
void ask_room(void);            /* the view changes at the next pass */
void ask_room_now(void);
void ask_wait(uint8_t frames);
void ask_sound(uint8_t n);
void ask_moves(void);
void ask_points(void);
void ask_gold(void);
void ask_ray(uint8_t x, uint8_t y);
void ask_plan(void);            /* the map comes to the screen */
void ask_plan_again(void);
void ask_fight(uint8_t monster_attacks);
void ask_fight_again(void);
void ask_dead(uint8_t n);
void ask_result(uint16_t text); /* why an attack failed */
uint8_t ask_again(void);        /* one more attack? */

#endif
