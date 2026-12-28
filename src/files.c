/* The files on the card: the original, and the heroes that the player saves.
 *
 * A file call needs the ROM in MMU0 and MMU1 and the system variables in MMU2.
 * In play the tables and the board are there. rom_in() and rom_out() change them.
 *
 * This is in bank ui. What a file call reads or writes is in main memory: main.c. */
#include <errno.h>
#include <string.h>
#include <arch/zxn.h>
#include <arch/zxn/esxdos.h>

#include "game.h"

static void rom_in(void)
{
    quiet = 1;
    ZXN_NEXTREG(REG_MMU0, 255);
    ZXN_NEXTREG(REG_MMU1, 255);
    ZXN_NEXTREG(REG_MMU2, PAGE_SYSTEM);
    ZXN_NEXTREG(REG_MMU3, 11);
}

static void rom_out(void)
{
    ZXN_NEXTREG(REG_MMU0, PAGE_TABLES);
    ZXN_NEXTREG(REG_MMU1, PAGE_BOARD);
    quiet = 0;
}

/* n bytes of a region that starts at `first`, from address a of the original. The
 * two windows do not see them at the ends of pages, so this goes byte by byte. */
static void take(uint8_t *to, uint8_t page, uint16_t first, uint16_t a, uint16_t n)
{
    uint16_t at = a - first;

    page += at >> 13;
    at &= 0x1FFF;
    in_window(page);
    while (n--) {
        if (at == 0x2000) {
            at = 0;
            in_window(++page);
        }
        *to++ = IN_WINDOW[at++];
    }
}

static const struct { uint16_t a; uint8_t n; } lore_from[LORE_PARTS] = LORE_LIST;

/* The strips of a floor cell, one under the other in 48 x 24 pixels. */
static void floor_build(uint8_t cell)
{
    static pic_t p;
    uint8_t *to = (uint8_t *)0x4000 + (uint16_t)cell * 1152;
    uint8_t i, y, x;
    const uint8_t *from;

    for (i = 0; i != 5; ++i) {
        pic_get(PIC_FLOOR_PLAIN1 + cell * 5 + i, &p);
        in_window(p.page);
        out_window(PAGE_FLOOR);
        from = IN_WINDOW + p.off;
        for (y = i == 2 ? 8 : 4; y; --y) {
            for (x = 0; x != 48; ++x)
                *to++ = x < p.w ? *from++ : PIC_TRANSPARENT;
        }
    }
}

void *files_start(void)
{
    static const uint8_t groups[] = { GROUP_FIGURES, GROUP_ROOM, GROUP_PLAN };
    static const uint8_t others[] = { GROUP_FURNITURE, GROUP_PIECES, GROUP_FRAME, GROUP_SCENES, GROUP_SCENES8, GROUP_SCENES7,
                                      GROUP_QUESTS1, GROUP_QUESTS8 };
    uint8_t i, *to = lore;

    for (i = 0; i != sizeof(groups); ++i)
        load_group(groups[i]);
    /* what is needed of GAME, before the frame goes there */
    ZXN_NEXTREG(REG_MMU0, PAGE_TABLES);
    take((uint8_t *)0, 50, 0x6400, TABLES_FIRST, 0x2000);
    for (i = 0; i != LORE_PARTS; ++i) {
        take(to, 50, 0x6400, lore_from[i].a, lore_from[i].n);
        to += lore_from[i].n;
    }
    ZXN_NEXTREG(REG_MMU1, PAGE_BOARD);
    take((uint8_t *)LISTS_AT, 50, 0x6400, LISTS_FROM, LISTS_SIZE);
    take((uint8_t *)LINES_AT, 50, 0x6400, LINES_FROM, LINES_SIZE);
    for (i = 0; i != 7; ++i)
        floor_build(i);
    rom_in();
    for (i = 0; i != sizeof(others); ++i)
        load_group(others[i]);
    ZXN_NEXTREG(REG_MMU1, PAGE_BOARD);
    take((uint8_t *)MENU_AT, PAGE_SHOP, 0xC000, MENU_FROM - 0x5B00 + 0xDB58, MENU_SIZE);
    rom_in();
    load_palette(SET_COMMON, RPC_SELECT_LAYER_2_PALETTE_0);
    load_palette(SET_ROOM, RPC_SELECT_LAYER_2_PALETTE_0);
    load_palette(SET_COMMON, RPC_SELECT_SPRITES_PALETTE_0);
    rom_out();
    /* the heroes as they are on the disk */
    take((uint8_t *)heroes, PAGE_TABLES, TABLES_FIRST, 0xA9EB, sizeof(heroes));
    memset(alive_before, 0xFF, 4);
    return 0;
}

/* A quest starts anywhere in its region, and has less than 8K. */
void quest_open(uint8_t n)
{
    uint16_t at = MENU(0x66E6)[2 * n] | (uint16_t)MENU(0x66E6)[2 * n + 1] << 8;
    const uint8_t *head, *p;
    uint8_t *to = SCRATCH;
    uint16_t size;

    at -= n < 7 ? 0xD000 : 0xC000;
    out_window((n < 7 ? PAGE_LEV1 : PAGE_LEV8) + (at >> 13));
    in_window((n < 7 ? PAGE_LEV1 : PAGE_LEV8) + (at >> 13) + 1);
    p = OUT_WINDOW + (at & 0x1FFF);
    quest = n;
    sp_far16_ptr(quest_read, (void *)p, SP_BANK16(BANK_RULES));
    head = p + 1122;
    p = head + (head[0] | (uint16_t)head[1] << 8);
    for (size = head[2] | (uint16_t)head[3] << 8; size; --size)
        *to++ = *p++;
}

/* --- a hero on the card ------------------------------------------------------------- *
 *
 * The original writes the record, 26 bytes, to a disk. Here it is a file in the
 * folder of the program, with the hero's name. */

static void name_make(uint8_t n)
{
    const uint8_t *p = script_of(((const uint16_t *)LINES_AT)[(0xA47C - LINES_FROM) / 2 + n]) + 3;
    uint8_t i;

    for (i = 0; i != 6 && p[i] >= 'A' && p[i] <= 'Z'; ++i)
        file_name[i] = p[i];
    memcpy(file_name + i, ".hrq", 5);
}

uint8_t hero_save(uint8_t n)
{
    uint8_t f, bad = 1;

    name_make(n);
    rom_in();
    errno = 0;
    f = esx_f_open(file_name, ESX_MODE_W | ESX_MODE_OPEN_CREAT_TRUNC);
    if (f != 0xFF && !errno) {
        bad = esx_f_write(f, heroes + n, sizeof(hero_t)) != sizeof(hero_t);
        esx_f_close(f);
    }
    rom_out();
    return bad;
}

uint8_t hero_load(uint8_t n)
{
    uint8_t f, bad = 1;

    name_make(n);
    rom_in();
    errno = 0;
    f = esx_f_open(file_name, ESX_MODE_R | ESX_MODE_OPEN_EXIST);
    if (f != 0xFF && !errno) {
        bad = esx_f_read(f, &card_hero, sizeof(card_hero)) != sizeof(card_hero);
        esx_f_close(f);
    }
    rom_out();
    if (bad || card_hero.id > 3)
        return 1;
    if (card_hero.id != n)
        return 2 + card_hero.id;
    heroes[n] = card_hero;
    return 0;
}
