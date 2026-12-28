/* src/rules on this computer, for rules.py. Again and again it reads a line that says
 * what to do and the memory of the original, does it, and writes the memory. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../src/rules/rules.h"

static uint8_t m[65536];
uint8_t tables[8192], shop[16384], the_ink[3952];
board_t the_board;

#define RANDOM 0x1000                   /* the numbers, with the place of the next one at 0x0FFE */
#define LOG    0x2000                   /* the texts and sounds, with the place of the next one at 0x1FFE */

static uint16_t word(uint16_t a) { return m[a] | m[a + 1] << 8; }
static void put(uint16_t a, uint16_t v) { m[a] = v; m[a + 1] = v >> 8; }

uint8_t r_first(void)
{
    uint16_t at = word(0x0FFE);

    put(0x0FFE, at + 1);
    return m[at];
}

static void note(uint16_t v)
{
    uint16_t at = word(0x1FFE);

    put(at, v);
    put(0x1FFE, at + 2);
}

void ask_box(uint16_t b) { note(b); }
void ask_box_on(uint16_t b) { note(b); }
uint8_t ask_yes(uint16_t b, uint16_t i) { (void)i; note(b); return r_first() & 1; }
uint8_t ask_again(void) { return ask_yes(0xB08A, 0); }
void ask_line(uint16_t t)
{
    if (t != 0xBAD2 && t != 0xBA9A)     /* the page of things writes these itself */
        note(t);
}
void ask_line_wait(uint16_t t) { note(t); }
void ask_line_long(uint16_t t) { note(t); }
void ask_result(uint16_t t) { note(t); }
void ask_room(void) {}
void ask_room_now(void) {}
void ask_wait(uint8_t n) { (void)n; }
/* The main loop of the original plays these two, from a byte. */
void ask_sound(uint8_t n)
{
    if (n == 8)
        m[0x727A] = 9;
    else if (n)
        note(n);
    else if (m[0x727A] != 9)
        m[0x727A] = 1;
}
void ask_moves(void) {}
void ask_points(void) {}
void ask_gold(void) {}
void ask_ray(uint8_t x, uint8_t y) { (void)x; (void)y; }
void ask_plan(void) {}
void ask_plan_again(void) {}
void ask_fight(uint8_t by) { (void)by; note(swords > shields ? 3 : 2); }
void ask_fight_again(void) {}
void ask_dead(uint8_t n) { note(word(0xBB72 + 2 * n)); }

/* Each part of the state, and its place in the original. `in` is 1 to read it. */
static void copy(int in)
{
    static const struct { void *p; uint16_t a, n; } parts[] = {
        { &the_board, 0x6200, 1536 }, { heroes, 0xA9EB, 130 }, { monsters, 0x6C0C, 250 }, { finds_gold, 0x6BB6, 43 },
        { finds_trap, 0x6BE1, 43 }, { &quest, 0xA987, 1 }, { &me, 0xA99E, 1 }, { &moves, 0xA992, 1 }, { &acts, 0xA991, 1 },
        { &once, 0xA9AA, 1 }, { &over, 0xA990, 1 }, { &dice, 0xA9BB, 1 }, { &trap, 0xA9B9, 1 }, { &walk, 0xA9BF, 1 },
        { &event, 0xA9B7, 1 }, { &event_had, 0xA9B8, 1 }, { &woken, 0xA9BA, 1 }, { &finder, 0xA9B6, 1 }, { &first_out, 0xA9B4, 1 },
        { &hoard, 0xA9B5, 1 }, { &gone, 0xA9BD, 1 }, { &sprung, 0xA9BC, 1 }, { alive_before, 0x900C, 4 }, { deck, 0x95BB, 26 },
        { &kind_of_attack, 0xA9AE, 1 }, { kit[0], 0xA2C6, 3 }, { kit[1], 0xA2C9, 3 }, { kit[2], 0xA2CC, 5 }, { kit[3], 0xA2D1, 4 },
        { tables, 0xA800, 0x187 }, { tables + 0xAA6D - 0xA800, 0xAA6D, 0xC800 - 0xAA6D } };
    unsigned i;

    for (i = 0; i != sizeof(parts) / sizeof(*parts); ++i)
        if (in)
            memcpy(parts[i].p, m + parts[i].a, parts[i].n);
        else
            memcpy(m + parts[i].a, parts[i].p, parts[i].n);
}

/* One action. 0: there is no such one. */
static int act(const char *what, int a, int b)
{
    static const struct { uint16_t a; uint8_t n; } from[] = LORE_LIST;
    int i, n;

    copy(1);
    memcpy(shop + 0x3000, m + 0xF000, 0x1000);
    for (i = n = 0; i != LORE_PARTS; ++i) {
        memcpy(lore + n, m + from[i].a, from[i].n);
        n += from[i].n;
    }
    if (n != LORE_SIZE)
        return 0;
    last_door = word(0xA9C5) ? word(0xA9C5) - 0x6400 : 0;
    for (i = 0; i != 43; ++i)
        room_known[i] = m[0xC477 + 4 * i];
    for (deck_n = 0; deck_n != 25 && deck[deck_n] != 0xFF; ++deck_n)
        ;
    hero = heroes + me;
    room_enter(hero->room);
    if (!strcmp(what, "turn")) {
        turn_begin(a);
    } else if (!strcmp(what, "dice"))
        turn_dice();
    else if (!strcmp(what, "step")) {
        walk = 1;
        if (step(a) != STEP_NOT)
            walk = walk ? walk - 1 : 0;
        room_event();
        trap_springs();
        view_begin();
        room_event();
        trap_springs();
    } else if (!strcmp(what, "doors"))
        doors_open();
    else if (!strcmp(what, "end"))
        turn_end();
    else if (!strcmp(what, "search")) {
        if (search_begin()) {
            note(0xB058);
            if (a)
                search_treasure();
            else
                search_traps();
        }
    } else if (!strcmp(what, "attack")) {
        if (attack_begin()) {
            foe = monsters + a;
            m[0x0FF0] = attack();
        }
    } else if (!strcmp(what, "use"))
        use(a, b);
    else if (!strcmp(what, "cast")) {
        if (a == 5)
            foe = monsters + b;
        cast(a, a == 5 ? CELL(foe->x, foe->y) : a == 6 ? b : CELL(heroes[a].x, heroes[a].y));
    } else if (!strcmp(what, "morcar"))
        morcar();
    else if (!strcmp(what, "quest")) {
        quest = a;
        quest_read(m + b);
        quest_begin();
        view_begin();                   /* it is not in the original here: rules.py does the same there */
    } else
        return 0;
    if (hero->alive && strcmp(what, "quest"))
        view_begin();
    if (deck_n < 26)
        deck[deck_n] = 0xFF;
    copy(0);
    put(0xA9C5, last_door ? last_door + 0x6400 : 0);
    for (i = 0; i != 43; ++i)
        m[0xC477 + 4 * i] = room_known[i];
    return 1;
}

int main(void)
{
    char line[80], what[16];
    int a, b;

    while (fgets(line, sizeof(line), stdin)) {
        a = b = 0;
        if (sscanf(line, "%15s %d %d", what, &a, &b) < 1 || fread(m, 1, 65536, stdin) != 65536 || !act(what, a, b))
            return 1;
        fwrite(m, 1, 65536, stdout);
        fflush(stdout);
    }
    return 0;
}
