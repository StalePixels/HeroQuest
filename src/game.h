/* The program around the rules: the memory plan, and what the banks share. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <arch/zxn.h>
#include "mem/mem.h"
#include "spooge.h"
#include "rules/rules.h"

/* --- memory plan: 8K pages ------------------------------------------------- *
 *
 * 10         the system variables of NextZXOS. A file call needs it in MMU2
 * 18 to 23   Layer 2, and 44 to 49 its other buffer
 * 30         the tables of the original, 0xA800 to 0xC7FF, in MMU0
 * 31         the board, the map for the line of sight, and more texts, in MMU1
 * 24         code: page tune, the player of the music. The interrupt calls it
 * 32 to 37   code: banks rules, view and ui
 * 43         the floor cells, put together
 * 50 to 54   GAME while the program starts. Then the frame, 50 to 55
 * 56, 57     SHOP         58, 59  MUSIC          60  PICS
 * 61 to 64   LEV1 and LEV8
 * 65 to 92   finished pictures: gfx/pictures.json
 *
 * MMU2 and MMU3 are windows: MMU2 for what is written, MMU3 for what is read. A
 * function that maps them puts nothing back. */
#define BANK_RULES 16
#define BANK_VIEW  17
#define BANK_UI    18
#define PAGE_TUNE    24
#define PAGE_SYSTEM  10
#define PAGE_SCREEN  18
#define PAGE_SCREEN2 44
#define PAGE_TABLES  30
#define PAGE_BOARD   31
#define PAGE_FLOOR   43
#define PAGE_FRAME   50
#define PAGE_SHOP    56
#define PAGE_MUSIC   58
#define PAGE_PICS    60
#define PAGE_LEV1    61
#define PAGE_LEV8    63

#define OUT_WINDOW ((uint8_t *)0x4000)
#define IN_WINDOW  ((uint8_t *)0x6000)
/* A pixel of the 32 rows that are in the window. As OUT_WINDOW + ((y & 31) << 8) + x, zsdcc loses
 * the 0x4000 at --max-allocs-per-node200000. */
#define OUT_AT(x, y) ((uint8_t *)((uint16_t)(uint8_t)(0x40 | ((y) & 31)) << 8 | (uint8_t)(x)))
#define out_window(page) ZXN_NEXTREGA(REG_MMU2, page)
#define in_window(page)  ZXN_NEXTREGA(REG_MMU3, page)

/* In the page of the board, after it. */
#define LISTS_AT  0x2600U       /* the names of things, 0x9761 to 0x9909 */
#define LISTS_FROM 0x9761U
#define LISTS_SIZE 424
#define SCRATCH   ((uint8_t *)0x2800)   /* the map for the line of sight, and the briefing before a quest */
#define MENU_AT   0x3800U       /* the texts and tables of the menus, 0x6680 to 0x6CA7 */
#define MENU_FROM 0x6680U
#define MENU_SIZE 0x628
#define LINES_AT  0x3E28U       /* 0xA44C to 0xA4C0 */
#define LINES_FROM 0xA44CU
#define LINES_SIZE 0x75
#define MENU(a) ((uint8_t *)((uint16_t)(a) - MENU_FROM + MENU_AT))

#define FAR(f, bank) sp_far16((sp_far16_fn_t)(f), SP_BANK16(bank))
#define FAR_U8(f, n, bank) ((uint8_t)(uint16_t)sp_far16_u8((sp_far16_u8_fn_t)(f), n, SP_BANK16(bank)))

#define PASS_FRAMES 4           /* a pass of the original, in frames of 50 Hz */

/* --- main.c ------------------------------------------------------------------ */

void frame(void);               /* waits for the next picture, and sends the sprites */
void frames(uint8_t n);
extern volatile uint8_t ticks, quiet;
extern uint16_t late;           /* pictures that took more than one frame. The tests read it */
extern uint8_t arg[6];          /* for calls into another bank */

/* --- files.c, in bank ui: the only code that reads the card ------------------------ */

void *files_start(void);
void quest_open(uint8_t n);     /* its planes and records are there, and its briefing at SCRATCH */
extern char file_name[12];
extern hero_t card_hero;
uint8_t hero_save(uint8_t n);   /* 0: it is on the card */
uint8_t hero_load(uint8_t n);   /* 0: hero n is the one from the card. 1: no such file. Else 2 + the number of who it is */

/* --- input.c ----------------------------------------------------------------------- */

#define KEY_RIGHT 1             /* as the bits of a Kempston joystick */
#define KEY_LEFT  2
#define KEY_DOWN  4
#define KEY_UP    8
#define KEY_FIRE  16
extern uint8_t kempston, keys;
void keys_read(void);
void keys_wait_off(void);       /* until nothing is down */
void fire_wait_off(void);
extern int16_t point_x, point_y;    /* the pointer, as the original counts it */
void pointer_move(void);        /* once a frame */
uint8_t pointer_cell_x(void);
uint8_t pointer_cell_y(void);

/* --- sound.c -------------------------------------------------------------------------- */

extern uint8_t music_on;
void sound_start(void);
void sound_frame(void);
void sound_play(uint8_t n);
void song(uint8_t n);           /* 0: silence */

/* --- blit.c ----------------------------------------------------------------------------- */

extern uint8_t draw_page;       /* the first page of the buffer that is drawn on */
void screen_draw_hidden(void);  /* what is drawn from now on does not show */
void screen_show(void);         /* the hidden buffer comes to the screen, and is drawn on */
void screen_clear(void);
void screen_from(uint8_t page); /* six pages to the buffer */
void picture(uint16_t n, int16_t x, int16_t y);     /* what is transparent shows what is there */
void image(const uint8_t *from, uint8_t w, uint8_t h, int16_t x, int16_t y);   /* the same, from IN_WINDOW */
void box_fill(uint8_t x, uint8_t y, uint16_t w, uint8_t h, uint8_t colour);
void pixel(uint8_t x, uint8_t y, uint8_t colour);

typedef struct {
    int16_t x, y;               /* on the screen */
    uint8_t shows;
    uint8_t pattern;            /* the first one */
    uint8_t wide, tall;         /* in patterns */
} sprite_t;
#define SPRITES 11              /* 0 is the pointer, the others are figures, the nearest first */
extern sprite_t sprites[SPRITES];
void sprites_send(void);
void pattern_send(const uint8_t *from, uint8_t n, uint8_t row);     /* 16 x 16 pixels, with rows of `row` bytes */

/* --- text.c -------------------------------------------------------------------------------- */

/* A script of the original (docs/map.md), at its address there. */
void text(uint16_t script);
void text_run(const uint8_t *p);
void text_turned(const uint8_t *p);     /* dark on the colour: what is chosen */
void text_at(uint16_t offset);  /* the place, as an offset in the original's buffer */
extern uint16_t text_place;
extern uint8_t text_light;      /* 1: dark letters on light */
extern uint8_t text_colour;
extern const uint8_t *text_end; /* behind the script that ran last */
void text_box(uint16_t box);
void room_fresh(void);          /* asks.c: draws the room when the rules have changed it */
uint8_t *script_of(uint16_t a);

/* --- bank view ------------------------------------------------------------------------------- */

void *room_draw(void);          /* the room of the hero, with frame and panel, comes to the screen */
void *room_figures(void);       /* the figures again */
void *room_blink(void);         /* arg[0]: the hero of the turn shows or not */
void *room_walk(void);          /* the hero has made a step in the room: the way is arg[0] */
void *panel_draw(void);
void *panel_moves(void);
extern uint8_t view_cells[30];  /* 1: a cell of the room */
void *plan_draw(void);          /* the map, on a black screen */
void *plan_open(void);          /* the same, and it comes to the screen */
void *plan_again(void);
void *plan_ray(void);           /* arg: x, y of a pixel of the map */
void *fight_draw(void);         /* arg[0]: a monster attacks */
void *figures_hide(void);
void *figures_box(void);        /* arg: x, y, width, height of a box over them, on the screen */
void *view_start(void);         /* once */

/* --- bank ui ------------------------------------------------------------------------------------ */

void *menus(void);              /* until a quest is chosen */
void *quest_play(void);
void *ui_box_yes(void);         /* asks.c: arg[0], arg[1] the icons. 1: yes */

extern uint8_t sets[4];         /* the sets of spells: 0 nobody has it, 1 the Elf, 2 the Wizard */
extern const uint16_t hero_lines[3];    /* name, load, save */
extern const uint8_t place_groups[8];   /* the groups of the places for fire on the page of things: 0x7FB9 */
uint8_t thing_use(void);        /* use(arg[0], arg[1]) */

/* What the program waits for. The tests read it. */
extern uint8_t waits;
#define WAITS_NOT   0
#define WAITS_MENU  1
#define WAITS_TURN  2           /* the pointer in the room */
#define WAITS_DICE  3
#define WAITS_YES   4
#define WAITS_MAP   5
#define WAITS_THINGS 6
#define WAITS_FIRE  7

#endif
