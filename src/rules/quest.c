/* The start of a quest, a new hero, and the shop. */
#include "rules.h"


static void kit_take(uint8_t n)
{
    uint8_t *p = (uint8_t *)(heroes + n) + kit_from[n], i;

    for (i = 0; i != kit_size[n]; ++i) {
        kit[n][i] = *p;
        *p++ = 0;
    }
}

void kit_back(uint8_t n)
{
    uint8_t *p = (uint8_t *)(heroes + n) + kit_from[n], i;

    if (n < 4)
        for (i = 0; i != kit_size[n]; ++i)
            *p++ = kit[n][i];
}

/* A quest as it is in the file, up to 2.5K. */
void *quest_read(void *from)
{
    const uint8_t *p = (const uint8_t *)from, *head;
    uint8_t *to = (uint8_t *)board, i;
    uint16_t n;

    for (n = 2 * PLANE; n; --n)
        *to++ = *p++;
    for (n = PLANE; n; --n)
        *to++ = 0;
    for (i = 0; i != 4; ++i) {
        heroes[i].x = *p++;
        heroes[i].y = *p++;
        heroes[i].figure = *p++;
    }
    for (i = 0; i != 43; ++i)
        finds_gold[i] = *p++;
    for (i = 0; i != 43; ++i)
        finds_trap[i] = *p++;
    head = p;
    to = (uint8_t *)monsters;
    p = head + (head[4] | (uint16_t)head[5] << 8);
    for (i = 0; i != sizeof(monsters); ++i)
        *to++ = i < head[6] ? *p++ : 0;
    p = head + (head[8] | (uint16_t)head[9] << 8);
    for (i = head[10]; i; --i, p += 3)
        board->things[CELL(p[0], p[1])] = p[2];
    return 0;
}

/* The planes, the starts, the finds and the monsters are there. */
void quest_begin(void)
{
    hero_t *h = heroes;
    monster_t *m = monsters;
    uint8_t i;
    uint16_t c;

    gone = sprung = 0;
    event = event_had = woken = finder = first_out = hoard = 0;
    kind_of_attack = 0;
    acts = once = over = trap = walk = moves = 0;
    for (i = 0; i != 4; ++i, ++h) {
        h->alive = alive_before[i];
        if (!h->alive) {
            gone |= 1 << i;
            sprung |= 1 << i;
        }
        alive_before[i] = 0;
        h->items = h->spell = h->items_on = h->flags = 0;
        h->armour &= A_SHIELD | A_HELMET | A_CHAIN | A_ARMOUR | A_TOOLKIT;
    }
    h->alive = 0;                       /* Sir Ragnar */
    if (quest == 1) {
        h->x = 6;
        h->y = 1;
        h->body = 2;
        h->figure = 0x2C;
    }
    for (i = 0; i != MONSTERS; ++i, ++m)
        if (m->type) {
            c = CELL(m->x, m->y);
            m->room = board->rooms[c] & ROOM;
            board->things[c] = i + 1;
        }
    for (i = 0; i != 43; ++i)
        room_known[i] = 0;
    if (quest == 5)
        for (i = 0; i != 4; ++i)
            kit_take(i);
    if (quest == 7) {                   /* no spells of fire against the fire mage */
        heroes[ELF].spells2 &= 0x38;
        heroes[WIZARD].spells2 &= 0x38;
    }
    deck_mix();
}

void hero_new(uint8_t n)
{
    hero_t *h = heroes + n;

    h->body = lore[LORE_MOST + n];
    h->weapons = h->armour = h->finds = 0;
    h->gold = 0;
    h->weapon_on = h->finds_on = h->armour_on = 0;
    if (n == DWARF)
        h->armour = A_TOOLKIT;
}
