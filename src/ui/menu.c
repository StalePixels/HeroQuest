/* The menus before a quest: heroes, equipment, controls, spells, and the quest. */
/* 110: zsdcc says that it has turned a condition round. There is nothing to correct. */
#pragma disable_warning 110
#include <string.h>
#include <z80.h>
#include "../game.h"
#include "far.h"

#define WORD(p) ((uint16_t)((p)[0] | (uint16_t)(p)[1] << 8))

static uint8_t choice;                  /* the line that is chosen */

/* The next key that comes down, when all were up. */
static uint8_t key(void)
{
    keys_wait_off();
    do {
        frame();
        keys_read();
    } while (!keys);
    return keys;
}

static void page_new(void)
{
    screen_draw_hidden();
    screen_clear();
}

/* --- a list with a bar ------------------------------------------------------------ */

/* The lines of a script are 8 pixels each, from `top`. The bar takes the place of black. */
static void bar(uint8_t line, uint8_t top, uint8_t x, uint16_t w, uint8_t on)
{
    uint8_t y = top + 8 * line, row, *p;
    uint16_t n;

    for (row = 8; row; --row, ++y) {
        out_window(draw_page + (y >> 5));
        p = OUT_AT(x, y);
        for (n = w; n; --n, ++p)
            if (*p == (on ? 0 : 58))
                *p = on ? 58 : 0;
    }
}

/* Up and down go round, and fire takes the line. */
static void list(uint8_t top, uint8_t x, uint16_t w, uint8_t n)
{
    uint8_t k;

    bar(choice, top, x, w, 1);
    waits = WAITS_MENU;
    for (;;) {
        k = key();
        if (k & KEY_FIRE)
            break;
        if (!(k & (KEY_UP | KEY_DOWN)))
            continue;
        bar(choice, top, x, w, 0);
        if (k & KEY_UP)
            choice = choice ? choice - 1 : n - 1;
        else if (++choice == n)
            choice = 0;
        bar(choice, top, x, w, 1);
    }
    waits = WAITS_NOT;
    keys_wait_off();
}

static void message(uint16_t script, uint8_t n)
{
    page_new();
    text(script);
    screen_show();
    frames(n);
}

/* --- controls ------------------------------------------------------------------------ */

static uint8_t number_key(void)
{
    uint8_t i;

    if (!(z80_inp(0xEFFE) & 1))
        return 0;
    for (i = 0; i != 3; ++i)
        if (!(z80_inp(0xF7FE) & (1 << i)))
            return i + 1;
    return 0xFF;
}

static uint8_t plain;                   /* the other script */

static void letters_change(void)
{
    plain ^= 1;
    in_window(PAGE_PICS);
    memcpy(ORIG(0xB34B), IN_WINDOW + (plain ? 0x220 : 0), 0x220);
}

/* The texts have places for ON and OFF: characters 0x46 0x46 and 0x4E 0x5F. */
static void controls(void)
{
    uint8_t k, *p;

    for (;;) {
        p = MENU(0x6C76);
        p[0] = kempston ? 0x4E : 0x46;
        p[1] = kempston ? 0x5F : 0x46;
        p = MENU(0x6C86);
        p[0] = music_on ? 0x4E : 0x46;
        p[1] = music_on ? 0x5F : 0x46;
        page_new();
        text(0x6C51);
        screen_show();
        while (number_key() != 0xFF)
            frame();
        waits = WAITS_MENU;
        do {
            frame();
            k = number_key();
        } while (k == 0xFF);
        waits = WAITS_NOT;
        switch (k) {
        case 0:
            while (number_key() != 0xFF)
                frame();
            return;
        case 1:
            kempston ^= 1;
            break;
        case 2:
            music_on ^= 1;
            song(music_on ? 2 : 0);
            break;
        default:
            letters_change();
        }
    }
}

/* --- the shop ------------------------------------------------------------------------- */

#define SHOP_HEROES 5
#define SHOP_LINES  13

static void shop_page(void)
{
    page_new();
    text(0x6702);
    text(0x6A4E);
    text(0x6AF4);
}

/* What a hero has: names of weapons and of armour, the toolkit and the gold. */
static void shop_hero(const hero_t *h)
{
    uint8_t i, *p;
    uint16_t n = h->gold;

    box_fill(80, 32, 176, 56, 0);
    text_colour = 3;
    text_at(0x020A);
    for (i = 0; i != 7; ++i)
        if (h->weapons & (1 << i)) {
            text_run(script_of(WORD(script_of(0x97F7 + 2 * i))));
            text_at((text_place & 0xFF00) + 256 + 10);
        }
    text_at(0x0216);
    for (i = 0; i != 4; ++i)
        if (h->armour & (1 << i)) {
            text_run(script_of(WORD(script_of(0x9846 + 2 * i))));
            text_at((text_place & 0xFF00) + 256 + 22);
        }
    if (h->armour & A_TOOLKIT)
        text(0x6B01);
    p = MENU(0x6B0E) + 6;
    for (i = 4; i; --i, n /= 10)
        p[i] = n % 10 + 0x30;
    text(0x6B0E);
}

/* The line of the shop: its name, dark on light. The names are those of the things. */
static void shop_line(uint8_t on)
{
    const uint8_t *row = MENU(0x66B2) + 4 * choice;
    uint8_t i;

    if (choice == 12) {
        if (on)
            text_turned(script_of(0x6AEB));
        else
            text(0x6AEB);
        return;
    }
    if (choice == 11) {
        if (on)
            text_turned(script_of(0x6AF4));
        else
            text(0x6AF4);
        return;
    }
    text_colour = row[1] ? 3 : 5;
    for (i = 0; !((row[1] ? row[1] : row[0]) & (1 << i)); ++i)
        ;
    /* the box of the shop: weapons on the left, armour on the right, beside the prices */
    text_at(row[1] ? 0x0D01 + 256 * i : 0x0D11 + 256 * i);
    if (on)
        text_turned(script_of(WORD(script_of((row[1] ? 0x97F7 : 0x9846) + 2 * i))));
    else
        text_run(script_of(WORD(script_of((row[1] ? 0x97F7 : 0x9846) + 2 * i))));
}

static void shop_buy(hero_t *h)
{
    const uint8_t *row = MENU(0x66B2) + 4 * choice;
    uint16_t price = WORD(row + 2);

    if (h->armour & row[0] || h->weapons & row[1] || h->gold < price)
        return;
    h->gold -= price;
    h->armour |= row[0];
    h->weapons |= row[1];
}

/* The Wizard can have the first weapon, a toolkit, and nothing else. */
static void shop_move(uint8_t k, uint8_t wizard)
{
    if (k & KEY_UP)
        choice = choice ? choice - 1 : SHOP_LINES - 1;
    else
        choice = choice == SHOP_LINES - 1 ? 0 : choice + 1;
    if (wizard && choice && choice < 11)
        choice = k & KEY_UP ? 0 : 11;
}

static void shop(void)
{
    uint8_t n, k, i;

    choice = 0;
    for (;;) {
        shop_page();
        for (i = 0; i != 7; ++i) {      /* all the names */
            choice = i;
            shop_line(0);
        }
        for (; i != SHOP_LINES; ++i) {
            choice = i;
            shop_line(0);
        }
        screen_show();
        choice = 0;
        do
            list(32, 0, 80, SHOP_HEROES);
        while (choice != 4 && !alive_before[choice]);
        if (choice == 4)
            return;
        n = choice;
        choice = 0;
        shop_hero(heroes + n);
        for (;;) {
            shop_line(1);
            waits = WAITS_MENU;
            k = key();
            waits = WAITS_NOT;
            if (k & KEY_FIRE) {
                if (choice == 12)
                    break;
                shop_buy(heroes + n);
                shop_hero(heroes + n);
            } else if (k & (KEY_UP | KEY_DOWN)) {
                shop_line(0);
                shop_move(k, n == WIZARD);
            }
        }
        keys_wait_off();
    }
}

/* --- the heroes ------------------------------------------------------------------------- */

/* The names of the four are in scripts, from their fourth byte on, 6 letters. */
static uint8_t *name_of(uint8_t n)
{
    return script_of(WORD(script_of(0xA47C + 2 * n))) + 3;
}

/* The five lines on the left. The one that is chosen is dark on its colour. */
static void heroes_list(void)
{
    const uint8_t *p = MENU(0x6B2D);
    uint8_t i;

    for (i = 0; i != 5; ++i) {
        if (i == choice)
            text_turned(p);
        else
            text_run(p);
        p = text_end;
    }
}

static void heroes_page(void)
{
    const uint8_t *p = MENU(0x6B7C);
    uint8_t i;

    page_new();
    text(0x6B1A);
    for (i = 0; i != 4; ++i, p += 4) {
        text(WORD(p));
        if (alive_before[i])
            text_turned(script_of(WORD(p + 2)));
        else
            text(0x6B71);
    }
    heroes_list();
    screen_show();
}

/* Six letters, with A to Z in a line at the bottom. */
static void name_write(uint8_t n)
{
    uint8_t at = 0, letter = 0, k, i, *name = name_of(n), written[6];

    text(0x6C2B);
    for (i = 0; i != 6; ++i)
        written[i] = 0x5F;
    for (;;) {
        text_colour = 7;
        text_at(0x110D);                /* the place of the name: column 13, line 152 */
        written[at < 6 ? at : 5] = letter == 26 ? 0x5F : letter + 0x41;
        for (i = 0; i != 6; ++i) {
            uint8_t one[2];

            one[0] = written[i];
            one[1] = 0;
            text_run(one);
        }
        bar(letter == 26 ? 0 : 0, 184, letter == 26 ? 216 : letter * 8, letter == 26 ? 24 : 8, 1);
        waits = WAITS_MENU;
        k = key();
        waits = WAITS_NOT;
        bar(0, 184, letter == 26 ? 216 : letter * 8, letter == 26 ? 24 : 8, 0);
        if (k & KEY_LEFT)
            letter = letter ? letter - 1 : 26;
        else if (k & KEY_RIGHT)
            letter = letter == 26 ? 0 : letter + 1;
        else if (k & KEY_FIRE) {
            if (letter == 26) {
                for (i = 0; i != 6; ++i)
                    name[i] = written[i];
                alive_before[n] = 0xFF;
                keys_wait_off();
                return;
            }
            if (at < 5)
                ++at;
        }
    }
}

/* Name a hero, load one, or save one that is alive. */
static void hero_menu(uint8_t n)
{
    uint8_t i, k, r, at = 0, most = alive_before[n] ? 3 : 2;

    for (;;) {
        text_colour = 6;
        for (i = 0; i != most; ++i)
            if (i == at)
                text_turned(script_of(hero_lines[i]));
            else
                text(hero_lines[i]);
        waits = WAITS_MENU;
        k = key();
        waits = WAITS_NOT;
        if (k & KEY_FIRE)
            break;
        if (k & KEY_RIGHT)
            at = at + 1 == most ? 0 : at + 1;
    }
    keys_wait_off();
    if (!at) {
        name_write(n);
        return;
    }
    text(0x6BCC);
    waits = WAITS_FIRE;
    while (!(key() & KEY_FIRE))
        ;
    waits = WAITS_NOT;
    if (at == 2) {
        if (hero_save(n))
            message(0x6B9C, 200);
        return;
    }
    r = hero_load(n);
    if (r == 1)
        message(0x6B9C, 200);
    else if (r) {
        text(0x6C14);
        text_run(lore + LORE_NAMES + 10 * (r - 2));
        frames(200);
    }
}

static void heroes_menu(void)
{
    uint8_t k;

    choice = 0;
    for (;;) {
        heroes_page();
        do {
            waits = WAITS_MENU;
            k = key();
            waits = WAITS_NOT;
            if (k & KEY_DOWN) {
                choice = choice == 4 ? 0 : choice + 1;
                heroes_list();
            }
        } while (!(k & (KEY_RIGHT | KEY_FIRE)));
        if (k & KEY_FIRE) {
            if (choice == 4) {
                keys_wait_off();
                return;
            }
            hero_menu(choice);
        } else if (choice != 4) {
            /* right makes the hero new, or takes them out */
            alive_before[choice] = ~alive_before[choice];
            if (alive_before[choice])
                hero_new(choice);
        }
    }
}

/* --- the spells ---------------------------------------------------------------------------- */

static void sets_draw(void)
{
    const uint8_t *p = MENU(0x6790);
    uint8_t i;

    for (i = 0; i != 4; ++i) {
        if (i == choice)
            text_turned(p);
        else
            text_run(p);
        p = text_end;                   /* its end is at the place of the owner's name */
        if (sets[i])
            text(sets[i] == 1 ? 0x67E1 : 0x67E5);
    }
}

static void set_take(uint8_t who)
{
    uint8_t k;

    sets_draw();
    waits = WAITS_MENU;
    for (;;) {
        k = key();
        if (k & KEY_RIGHT) {
            choice = (choice + 1) & 3;
            sets_draw();
        } else if (k & KEY_FIRE && !sets[choice])
            break;
    }
    waits = WAITS_NOT;
    sets[choice] = who;
    sets_draw();
}

static void spells_choose(void)
{
    /* the bits of a set, for the two bytes of spells */
    const uint8_t *bits = MENU(0x66A6);
    uint8_t i, n;

    heroes[ELF].spells = heroes[ELF].spells2 = 0;
    heroes[WIZARD].spells = heroes[WIZARD].spells2 = 0;
    if (!alive_before[ELF] && !alive_before[WIZARD])
        return;
    memset(sets, 0, 4);
    choice = 0;
    page_new();
    text(0x67EC);
    screen_show();
    if (alive_before[WIZARD]) {
        text(alive_before[ELF] ? 0x68B9 : 0x68E7);
        for (n = alive_before[ELF] ? 1 : 3; n; --n)
            set_take(2);
    }
    if (alive_before[ELF]) {
        text(0x688B);
        set_take(1);
    }
    for (i = 0; i != 4; ++i, bits += 2) {
        if (!sets[i] && alive_before[ELF] && alive_before[WIZARD])
            sets[i] = 2;
        if (sets[i]) {
            heroes[ELF - 1 + sets[i]].spells |= bits[0];
            heroes[ELF - 1 + sets[i]].spells2 |= bits[1];
        }
    }
}

/* --- all of them ------------------------------------------------------------------------------- */

static void list_page(uint16_t script)
{
    page_new();
    text(0x6702);
    text(script);
    screen_show();
}

void *menus(void)
{
    FAR(figures_hide, BANK_VIEW);
    choice = 0;
    for (;;) {
        list_page(0x6712);
        list(48, 72, 136, 5);
        switch (choice) {
        case 0:
            if (!(alive_before[0] | alive_before[1] | alive_before[2] | alive_before[3])) {
                message(0x6760, 200);
                break;
            }
            spells_choose();
            keys_wait_off();
            choice = 0;
            list_page(0x6916);
            list(48, 0, 256, 14);
            quest = choice;
            return 0;
        case 1:
            shop();
            break;
        case 2:
            heroes_menu();
            break;
        case 3:
            controls();
            break;
        default:
            /* the original loads the program of another disk here. Without one, it says so */
            message(0x6BAC, 1);
            waits = WAITS_FIRE;
            while (!(key() & KEY_FIRE))
                ;
            waits = WAITS_NOT;
            message(0x6B9C, 200);
        }
        choice = 0;
    }
}
