/* Random games by the rules alone, for the computer (HOST) and for the Z80 (FLAT).
 * The random numbers come from a formula, so both must have the same state after each
 * action. z80.py compares a sum of the state for each. */
#include "../../src/rules/rules.h"
#ifdef HOST
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
uint8_t tables[8192], shop[16384], the_ink[3952];
board_t the_board;
static uint8_t memory[65536];
#define SUMS ((uint16_t *)(memory + 0x0200))
#define AT(a) (memory + (a))
#else
#define SUMS ((uint16_t *)0x0200)
#define AT(a) ((uint8_t *)(a))
#endif

static uint16_t seed;

static uint8_t number(void)
{
    uint8_t bit = (uint8_t)seed & 1;

    seed >>= 1;
    if (bit)
        seed ^= 0xB400;
    return (uint8_t)seed ^ (uint8_t)(seed >> 8);
}

static uint8_t below(uint8_t n)
{
    return number() % n;
}

uint8_t r_first(void) { return number() & 127; }

static uint16_t said;                   /* a sum of what the rules asked for */
static void note(uint16_t v) { said = (uint16_t)(said * 5 + v); }

void ask_box(uint16_t b) { note(b); }
void ask_box_on(uint16_t b) { note(b); }
uint8_t ask_yes(uint16_t b, uint16_t i) { note(b); note(i); return number() & 1; }
uint8_t ask_again(void) { return number() & 1; }
void ask_line(uint16_t t) { note(t); }
void ask_line_wait(uint16_t t) { note(t); }
void ask_line_long(uint16_t t) { note(t); }
void ask_result(uint16_t t) { note(t); }
void ask_room(void) {}
void ask_room_now(void) {}
void ask_wait(uint8_t n) { note(n); }
void ask_sound(uint8_t n) { note(n); }
void ask_moves(void) {}
void ask_points(void) {}
void ask_gold(void) {}
void ask_ray(uint8_t x, uint8_t y) { note(x); note(y); }
void ask_plan(void) {}
void ask_plan_again(void) {}
void ask_fight(uint8_t by) { note(by); note(swords); note(shields); }
void ask_fight_again(void) {}
void ask_dead(uint8_t n) { note(n); }

static uint16_t sum_of(const uint8_t *p, uint16_t n, uint16_t s)
{
    for (; n; --n)
        s = (uint16_t)((s << 1 | s >> 15) + *p++);
    return s;
}

static uint16_t sum(void)
{
    uint16_t s = sum_of((const uint8_t *)board, sizeof(board_t), said);

    s = sum_of((const uint8_t *)heroes, sizeof(heroes), s);
    s = sum_of((const uint8_t *)monsters, sizeof(monsters), s);
    s = sum_of(finds_gold, 43, s);
    s = sum_of(finds_trap, 43, s);
    s = sum_of(room_known, 43, s);
    s = sum_of(deck, deck_n, s);
    return s + moves + acts * 3 + over * 7 + once * 11 + (uint16_t)gone * 257 + sprung * 13 + seed;
}

static uint8_t seen_foe(void)
{
    uint8_t i, n = below(MONSTERS);

    for (i = 0; i != MONSTERS; ++i, n = n == MONSTERS - 1 ? 0 : n + 1)
        if (monsters[n].type && board->rooms[CELL(monsters[n].x, monsters[n].y)] & SEEN) {
            foe = monsters + n;
            return 1;
        }
    return 0;
}

static void action(void)
{
    uint8_t what, r = number(), n;

    if (hero->spell) {
        what = spell_targets();
        n = below(4);
        if (what & TARGET_MONSTER && seen_foe())
            cast(5, CELL(foe->x, foe->y));
        else if (what & TARGET_HERO && heroes[n].alive)
            cast(n, CELL(heroes[n].x, heroes[n].y));
        else if (what & TARGET_CELL)
        {
            uint16_t c = (uint16_t)below(19) * COLUMNS;     /* C has no order for two calls in one expression */

            c += below(26);
            cast(6, c);
        }
        else
            hero->spell = 0;
    } else if (r < 150) {
        what = step(r & 3);
        note(what);
        room_event();
        trap_springs();
    } else if (r < 160)
        doors_open();
    else if (r < 175) {
        if (search_begin()) {
            if (r & 1)
                search_traps();
            else
                search_treasure();
        }
    } else if (r < 200) {
        if (seen_foe() && attack_begin())
            note(attack());
    } else if (r < 240) {
        n = below(7);
        r = below(8);
        note(use(n, r));
    } else
        turn_end();
    if (hero->alive)
        view_begin();
}

static void game(uint16_t actions)
{
    uint8_t i, t = 0;
    uint16_t *out = SUMS;

    for (i = 0; i != 4; ++i) {
        heroes[i].id = i;
        heroes[i].attack = 3 - (i > 0) - (i > 2);
        heroes[i].defend = 2;
        heroes[i].body = 8 - i;
        heroes[i].finds = number() & 31;
        heroes[i].weapons = number() & 127;
        heroes[i].armour = number() & 0x8F;
        heroes[i].spells = heroes[i].spells2 = 0x3F;
        alive_before[i] = 0xFF;
    }
    heroes[4].id = 4;
    heroes[4].attack = 1;
    heroes[4].defend = 2;
    hero = heroes;
    quest_read(AT(0xF800));
    quest_begin();
    me = 4;
    over = 1;
    for (; actions; --actions) {
        if (over || !hero->alive) {
            over = 1;
            if (++t > 4) {
                t = 0;
                morcar();
            }
            if (!quest_goes_on())
                heroes[0].alive = 1, heroes[0].body = 8, gone &= 14;
            if (turn_begin(t)) {
                turn_dice();
                heroes[t].items = number() & 127;
            }
        } else
            action();
        *out++ = sum();
    }
}

#ifdef HOST
int main(int argc, char **argv)
{
    static const struct { uint16_t a; uint8_t n; } from[] = LORE_LIST;
    FILE *f = fopen(argv[1], "rb");

    (void)from;
    if (argc != 3 || !f || fread(memory, 1, 65536, f) != 65536)
        return 2;
    fclose(f);
    memcpy(tables, memory + 0xC000, 8192);
    memcpy(shop + 0x3000, memory + 0xB000, 4096);
    memcpy(lore, memory + 0x0800, LORE_SIZE);
    quest = memory[0x0100];
    seed = memory[0x0102] | memory[0x0103] << 8;
    game(memory[0x0104] | memory[0x0105] << 8);
    f = fopen(argv[2], "wb");
    fwrite(memory, 1, 65536, f);
    fclose(f);
    return 0;
}
#else
/* z80.py stops the emulator here. */
void finished(void) __naked
{
__asm
    di
finished_loop:
    jr finished_loop
__endasm;
}

int main(void)
{
    uint16_t i;

    for (i = 0; i != LORE_SIZE; ++i)
        lore[i] = *AT(0x0800 + i);
    quest = *AT(0x0100);
    seed = *(uint16_t *)0x0102;
    game(*(uint16_t *)0x0104);
    finished();
    return 0;
}
#endif
