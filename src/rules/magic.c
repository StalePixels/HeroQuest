/* What a hero takes from the page of things: potions, weapons, armour and spells. */
#include "rules.h"

/* The n-th bit that is set, from 0, or 0. */
static uint16_t nth(uint16_t bits, uint8_t n)
{
    uint16_t b;

    for (b = 1; b; b <<= 1)
        if (bits & b && !n--)
            return b;
    return 0;
}

static void heal(hero_t *h)
{
    uint8_t most = lore[LORE_MOST + h->id];

    h->body += 4;
    if (h->body > most)
        h->body = most;
}

/* Holy water, on all the undead of the room. Kinds of picture 4 to 6. */
static void holy_water(void)
{
    const uint8_t *offset = ORIG(0xB737);
    uint8_t i, t, room, n = 0;
    uint16_t c, at;

    at = view_at;
    room = board->rooms[at] & ROOM;
    for (i = 30; i; --i) {
        c = at + *offset++;
        /* a fault: a cell that has been seen has two more bits, so it is never this one */
        if (board->rooms[c] != room)
            continue;
        t = board->things[c];
        if (t && t < T_ROCK && monsters[t - 1].picture >= 4 && monsters[t - 1].picture <= 6) {
            monster_dies(monsters + t - 1);
            ++n;
        }
    }
    if (!n)
        ask_line(0xBAD2);
    else {
        ORIG(0xBAD0)[0] = n > 1 ? 0x53 : 0x5F;  /* one more letter for more than one */
        ORIG(0xBABD)[0] = n > 9 ? 0x31 : 0x5F;
        ORIG(0xBABE)[0] = n > 9 ? n + 0x26 : n + 0x30;
        ask_line(0xBA9A);
    }
    hero->items_on &= ~I_WATER;
    hero->items &= ~I_WATER;
    ask_wait(150);
    ask_sound(6);
}

static uint8_t use_item(uint8_t n)
{
    uint8_t e = nth(hero->items, n);

    if (!e)
        return 0;
    if (e == I_WATER) {
        holy_water();
        return 0;
    }
    if (e & (I_HEAL | I_HEAL2)) {
        heal(hero);
        hero->items &= ~e;
        hero->items_on &= ~e;
    } else
        hero->items_on |= e;
    ask_sound(6);
    return 0;
}

static uint8_t use_find(uint8_t n)
{
    uint8_t e = nth(hero->finds, n);

    if (!e || e & (F_WAND | F_TALISMAN))
        return 0;
    if (e == F_BORIN) {
        hero->finds_on ^= e;
        hero->armour_on &= A_SHIELD | A_HELMET;
    } else {
        hero->finds_on = (hero->finds_on & 7) | e;
        hero->weapon_on = 0;
    }
    ask_sound(6);
    return 0;
}

static uint8_t use_weapon(uint8_t n)
{
    uint8_t e = nth(hero->weapons, n);

    if (!e)
        return 0;
    hero->weapon_on = e;
    hero->finds_on &= 7;
    if (e == W_AXE)
        hero->armour_on &= ~A_SHIELD;
    ask_sound(6);
    return 0;
}

static uint8_t use_armour(uint8_t n)
{
    uint8_t e = nth(hero->armour & 15, n);

    if (!e)
        return 0;
    switch (e) {
    case A_ARMOUR:
        hero->armour_on = (hero->armour_on & 11) ^ e;
        hero->finds_on &= 0x1E;
        break;
    case A_CHAIN:
        hero->armour_on = (hero->armour_on & 7) ^ e;
        hero->finds_on &= 0x1E;
        break;
    case A_SHIELD:
        if (hero->weapon_on & W_AXE)
            return 0;
    default:
        hero->armour_on ^= e;
    }
    ask_sound(6);
    return 0;
}

/* A spell is an act. With the wand of recall, the hero has two of them. */
static uint8_t use_spell(uint8_t n)
{
    uint16_t e;
    uint8_t s, a = acts;

    if (a & ACT_DONE) {
        if (!(hero->finds & F_WAND) || once & 2)
            return 0;
        once |= 2;
        a = once;                       /* a fault: this is not what the hero has done */
    }
    if (a & ACT_MOVED) {
        a |= ACT_STOP;
        moves = 0;
    }
    acts = a | ACT_DONE;
    e = nth(hero->spells | (uint16_t)hero->spells2 << 8, n);
    if (!e)
        return 0;
    for (s = 0; !(e & 1); ++s)
        e >>= 1;
    hero->spell = s < 8 ? s + 1 : s - 1;
    ask_sound(6);
    return 1;
}

/* One body point less, while the page of things shows. */
static uint8_t use_toolkit(void)
{
    const uint8_t *way = lore + LORE_BESIDE;
    uint8_t i, x, y, *t;
    uint8_t room = board->rooms[CELL(hero->x, hero->y)] & ROOM;
    uint16_t c;

    if (!(hero->armour & A_TOOLKIT))
        return 0;
    ask_sound(6);
    for (i = 5; i; --i, way += 2) {
        x = hero->x + way[0];
        y = hero->y + way[1];
        if (x >= COLUMNS || y >= ROWS)
            continue;
        c = CELL(x, y);
        t = board->things + c;
        if ((board->rooms[c] & ROOM) != room || *t < T_FALLEN || *t > T_SPEAR)
            continue;
        *t = 0;
        if (me != DWARF)
            combat_die();
        if (me == DWARF || die_r) {         /* a fault: this is R, and not the die */
            ask_line_wait(0xB9D2);
            return 1;
        }
        ask_line_wait(0xB9EC);
        if (!--hero->body)
            hero_dies(me);
        return 1;
    }
    return 1;
}

uint8_t use(uint8_t group, uint8_t n)
{
    switch (group) {
    case GROUP_ITEMS:
        return use_item(n);
    case GROUP_FINDS:
        return use_find(n);
    case GROUP_WEAPONS:
        return use_weapon(n);
    case GROUP_ARMOUR:
        return use_armour(n);
    case GROUP_SPELLS:
        return use_spell(n);
    case GROUP_TOOLKIT:
        return use_toolkit();
    default:
        if (hero->armour & A_HOARD) {
            hero->armour &= ~A_HOARD;
            ask_sound(6);
            ask_line_wait(0xBA29);
        }
        return 0;
    }
}

/* --- a spell on its target --------------------------------------------------------- */

#define ON_FOE  5
#define ON_CELL 6

uint8_t spell_targets(void)
{
    return lore[LORE_TARGETS + hero->spell - 1];
}

static void worked(void)
{
    ask_line_long(0xBAF4);
}

static void deflected(void)
{
    ask_line_long(0xBB0A);
}

/* n body points. A monster has none to lose. */
static void harm(uint8_t target, uint8_t n)
{
    hero_t *h = heroes + target;

    if (target == ON_FOE) {
        monster_dies(foe);
        ask_line_long(0xBB27);
        return;
    }
    if (h->body <= n) {
        hero_dies(target);
        return;
    }
    h->body -= n;
    if (n == 1)
        ask_line_long(0xBB27);
    else {
        *ORIG(0xBB64) = n + 0x30;
        ask_line_long(0xBB4C);
    }
}

static uint8_t sees(uint8_t target, uint16_t cell, uint8_t spell)
{
    uint8_t room = board->rooms[CELL(hero->x, hero->y)] & ROOM;

    if (spell == 6 || spell == 9 || target == me)
        return 1;
    if (room >= 21 && (board->rooms[cell] & ROOM) == room)
        return 1;
    return target == ON_FOE ? in_sight(foe->x, foe->y) : in_sight(heroes[target].x, heroes[target].y);
}

void cast(uint8_t target, uint16_t cell)
{
    hero_t *h = heroes + target;
    uint8_t n, spell = hero->spell;
    uint16_t bit;

    if (target == ON_FOE && ((foe->kind + 1) & 0xFE) == 12) {
        hero->spell = 0;                /* a fault: the hero keeps the spell */
        deflected();
        return;
    }
    ask_sound(1);
    bit = (uint16_t)1 << (spell < 7 ? spell - 1 : spell + 1);
    hero->spells ^= (uint8_t)bit;
    hero->spells2 ^= (uint8_t)(bit >> 8);
    hero->spell = 0;
    if (!sees(target, cell, spell)) {
        deflected();
        return;
    }
    switch (spell) {
    case 1:
        h->flags |= H_VEIL;
        worked();
        break;
    case 2:
    case 12:
        heal(h);
        worked();
        break;
    case 3:
        if (combat_die() == WHITE) {
            deflected();
            break;
        }
        if (target == ON_FOE)
            foe->flags |= M_ASLEEP;
        else
            h->flags |= H_ASLEEP;
        worked();
        break;
    case 4:
        if (target == ON_FOE)
            foe->flags |= M_TEMPEST;
        else
            h->flags |= H_TEMPEST;
        worked();
        break;
    case 5:
        h->flags |= H_SWIFT;
        worked();
        break;
    case 6:
        if (target == ON_CELL) {
            room_show(cell);
            worked();
            break;
        }
        n = skulls(5);
        if (n)
            harm(target, n);
        else
            deflected();
        break;
    case 7:
        h->flags |= H_COURAGE;
        worked();
        break;
    case 8:
        n = 2;
        if (combat_die() == WHITE)
            --n;
        if (combat_die() == WHITE)
            --n;
        if (n)
            harm(target, n);
        else
            deflected();
        break;
    case 9:
        if (combat_die() == WHITE)
            deflected();
        else
            harm(target, 1);
        break;
    case 10:
        if (me == WIZARD && acts & ACT_MOVED)
            hero->flags |= H_PASSES_NEXT;
        else
            h->flags |= H_PASSES;
        worked();
        break;
    case 11:
        h->flags |= H_ROCKSKIN;
        worked();
    }
}
