/* The searches: the pile of 25 cards, secret doors and traps, and what the rooms hide. */
#include "rules.h"

/* The original mixes the pile with bits of its ROM, from a place that R gives.
 * It has 16 places, so these are all the orders that there are. */
static const uint8_t orders[16][25] = {
    { 19, 3, 0, 1, 10, 13, 18, 7, 23, 12, 15, 8, 2, 20, 21, 16, 4, 11, 14, 17, 9, 22, 5, 24, 6 },
    { 2, 21, 14, 13, 0, 8, 24, 22, 17, 20, 5, 19, 18, 6, 23, 12, 11, 7, 9, 15, 10, 16, 3, 4, 1 },
    { 7, 11, 22, 24, 12, 15, 20, 1, 17, 16, 4, 10, 14, 9, 18, 0, 8, 21, 5, 13, 3, 19, 6, 23, 2 },
    { 22, 9, 13, 24, 18, 10, 4, 2, 23, 20, 14, 6, 5, 8, 7, 19, 1, 3, 16, 12, 21, 15, 11, 17, 0 },
    { 22, 2, 11, 5, 7, 21, 4, 8, 20, 14, 18, 3, 17, 16, 6, 12, 1, 23, 19, 10, 13, 15, 24, 9, 0 },
    { 11, 6, 16, 9, 5, 23, 20, 8, 12, 0, 15, 2, 18, 1, 21, 17, 13, 19, 7, 4, 10, 24, 14, 22, 3 },
    { 4, 9, 21, 6, 3, 0, 7, 11, 1, 2, 13, 14, 16, 15, 17, 5, 12, 20, 22, 24, 8, 18, 10, 23, 19 },
    { 7, 6, 0, 4, 9, 20, 11, 8, 12, 2, 13, 3, 1, 23, 10, 15, 17, 21, 5, 19, 24, 16, 14, 18, 22 },
    { 2, 1, 21, 6, 9, 10, 4, 17, 0, 12, 5, 14, 24, 16, 23, 13, 19, 11, 22, 3, 7, 20, 18, 15, 8 },
    { 3, 24, 1, 2, 17, 8, 10, 0, 12, 22, 7, 21, 11, 6, 4, 18, 14, 23, 16, 9, 15, 13, 19, 5, 20 },
    { 13, 21, 1, 8, 16, 10, 11, 0, 6, 9, 19, 22, 2, 15, 24, 3, 14, 4, 18, 17, 5, 20, 12, 7, 23 },
    { 11, 14, 8, 23, 1, 24, 5, 17, 9, 6, 7, 0, 20, 15, 18, 16, 4, 12, 3, 2, 19, 22, 21, 13, 10 },
    { 14, 6, 12, 9, 2, 7, 18, 3, 0, 21, 1, 17, 15, 13, 16, 11, 4, 5, 22, 20, 8, 10, 19, 24, 23 },
    { 16, 7, 1, 21, 3, 20, 24, 13, 4, 12, 5, 11, 9, 10, 19, 23, 22, 18, 15, 17, 6, 8, 14, 2, 0 },
    { 22, 14, 7, 21, 11, 0, 10, 9, 13, 1, 8, 20, 3, 19, 16, 23, 12, 4, 15, 18, 6, 24, 2, 5, 17 },
    { 12, 21, 9, 20, 23, 19, 24, 13, 5, 1, 18, 6, 8, 15, 0, 2, 16, 10, 3, 11, 22, 14, 17, 7, 4 },
};

void deck_mix(void)
{
    const uint8_t *o;
    uint8_t i;

    die();
    o = orders[die_r >> 3];
    for (i = 0; i != 25; ++i)
        deck[i] = o[i];
    deck_n = 25;
}

static uint8_t card(void)
{
    uint8_t i, c = deck[0];

    --deck_n;
    for (i = 0; i != deck_n; ++i)
        deck[i] = deck[i + 1];
    return c;
}

static void card_back(uint8_t c)
{
    deck[deck_n++] = c;
}

/* A search is an act: it ends the movement when the hero has moved. */
uint8_t search_begin(void)
{
    if (me == RAGNAR || acts & ACT_DONE)
        return 0;
    if (acts & ACT_MOVED) {
        acts |= ACT_STOP;
        moves = 0;
        ask_moves();
    }
    acts |= ACT_DONE;
    ask_sound(6);
    return 1;
}

/* --- traps and doors -------------------------------------------------------------- */

static void door_found(uint16_t edge, uint16_t behind)
{
    board->walls[edge] |= OPEN;
    room_show(behind);
    found = 1;
}

/* One cell of the room. */
static void cell_searched(uint16_t c)
{
    uint8_t *t = board->things + c;
    uint8_t w = board->walls[c];

    if (w & SECRET && !(w & OPEN))
        door_found(c, w & DOOR_W ? c - 1 : c - COLUMNS);
    switch (*t) {
    case T_PIT:
        *t = T_PIT_SEEN;
        found = 1;
        break;
    case T_SPEAR:
        *t = 0;
        found = 1;
        break;
    case T_ROOF:
        found = 1;
    }
    w = board->walls[c + 1];
    if ((w & (SECRET | DOOR_W | OPEN)) == (SECRET | DOOR_W))
        door_found(c + 1, c + 1);
    w = board->walls[c + COLUMNS];
    if ((w & (SECRET | DOOR_N | OPEN)) == (SECRET | DOOR_N))
        door_found(c + COLUMNS, c + COLUMNS);
}

void search_traps(void)
{
    const uint8_t *offset = ORIG(0xB737);
    uint8_t i, *find, room;
    uint16_t at, c;

    ask_sound(6);
    found = 0;
    room = board->rooms[CELL(hero->x, hero->y)] & ROOM;
    room_enter(room);
    at = view_at;
    for (i = 30; i; --i) {
        c = at + *offset++;
        if ((board->rooms[c] & ROOM) == room)
            cell_searched(c);
    }
    find = finds_trap + room;
    if (*find && *find != 0xFF) {
        special_find(find);
        return;
    }
    *find = 0xFF;
    if (found)
        ask_room();
    else
        ask_box_on(0xAC56);
}

/* --- treasure ------------------------------------------------------------------------ */

static uint8_t guarded(void)
{
    const uint8_t *offset = ORIG(0xB737);
    uint8_t i, t;
    uint16_t c;

    room_enter(board->rooms[CELL(hero->x, hero->y)] & ROOM);
    for (i = 30; i; --i) {
        c = view_at + *offset++;
        t = board->things[c];
        if ((board->rooms[c] & ROOM) == view_room && t && t < T_ROCK && monsters[t - 1].flags & M_ACTS)
            return 1;
    }
    return 0;
}

static void gold_found(uint8_t c)
{
    const uint8_t *g = ORIG(0xB713) + 4 * c;
    uint8_t *text = ORIG(0xADCE);

    card_back(c);
    text[0] = g[0];
    text[1] = g[1];
    text[2] = g[2];
    gold(g[3]);
    ask_gold();
    ask_box(0xADBD);
}

static void potion_found(uint8_t c)
{
    const uint8_t *t = ORIG(0xAEE3) + 4 * c, *from;
    uint8_t i, *to;

    hero->items |= lore[LORE_POTIONS + c];
    from = ORIG(t[0] | (uint16_t)t[1] << 8);
    to = ORIG(0xAE04);
    for (i = 10; i; --i)
        *to++ = *from++;
    from = ORIG(t[2] | (uint16_t)t[3] << 8);
    to = ORIG(0xAE1C);
    for (i = 31; i; --i)
        *to++ = *from++;
    ask_box(0xADDF);
}

/* A monster comes from nowhere: record 0. 0: there is no room for it. */
static uint8_t monster_comes(void)
{
    const uint8_t *way = lore + LORE_BESIDE + 2;
    uint8_t i, x, y;

    foe = monsters;
    foe->room = hero->room;
    for (i = 4; i; --i, way += 2) {
        x = hero->x + way[0];
        if (x >= COLUMNS)
            continue;
        y = hero->y + way[1];
        if (y >= ROWS || who_is_at(x, y, me))
            continue;
        if (foe->type)
            board->things[CELL(foe->x, foe->y)] = 0;
        foe->type = 1;
        foe->x = x;
        foe->y = y;
        foe->flags |= M_ACTS;
        foe->points = (foe->points & 15) | 16;
        board->things[CELL(x, y)] = 1;
        ask_box(0xAC96);
        attacked(foe, hero);
        return 1;
    }
    return 0;
}

void search_treasure(void)
{
    uint8_t c, *find;

    for (;;) {
        ask_sound(6);
        if (guarded()) {
            ask_room();
            return;
        }
        find = finds_gold + view_room;
        if (*find == 0xFF) {
            ask_box(0xAF9B);
            return;
        }
        if (*find) {
            special_find(find);
            return;
        }
        *find = 0xFF;
        c = card();
        if (c < 9)
            gold_found(c);
        else if (c < 14)
            potion_found(c - 9);
        else if (c == 14) {
            hero->items |= I_BREW;
            ask_box(0xAE3B);
        } else if (c == 15) {
            hero->items |= I_WATER;
            ask_box(0xAE93);
        } else if (c == 16)
            ask_box(0xAC56);
        else if (c < 20) {
            card_back(c);
            ask_sound(3);
            ask_box(0xAC6C);
            if (!--hero->body)
                hero_dies(me);
            else
                ask_points();
        } else {
            card_back(c);
            if (quest == 9)
                ask_box(0xACD6);
            else if (!monster_comes()) {
                *find = 0;              /* the next card */
                continue;
            }
        }
        return;
    }
}

/* --- what a room has of its own --------------------------------------------------------- */

static void healing_found(void)
{
    hero->items |= hero->items & I_HEAL ? I_HEAL2 : I_HEAL;
}

static void chest(uint8_t *find, uint16_t n, uint16_t box)
{
    *find = 0xFF;
    gold(n);
    ask_box_on(box);
    ask_gold();
}

/* A chest with a trap that nobody has found. 1: the hero is dead. */
static uint8_t chest_bites(uint8_t room)
{
    if (finds_trap[room] == 0xFF)
        return 0;
    ask_sound(3);
    ask_box_on(0xBD8F);
    if (hero->body == 1) {
        hero_dies(me);
        return 1;
    }
    --hero->body;
    ask_points();
    return 0;
}

/* The throne goes one row down, and there is a door to the east of its place. (With the
 * places as numbers in the code, zsdcc stops with an internal error.) */
static void throne_moves(uint16_t place)
{
    board->things[place] = 0;
    board->things[place + COLUMNS] = T_THRONE;
    board->walls[place + 1] = DOOR_W | SECRET | OPEN;
    room_show(place + 1);
}

void special_find(uint8_t *find)
{
    uint8_t *c;
    uint8_t room = board->rooms[CELL(hero->x, hero->y)] & ROOM;

    ask_room();
    switch (*find - 1) {
    case 0:
        *find = 0xFF;
        ask_box_on(0xBDC9);
        break;
    case 1:
        *find = 0xFF;
        if (chest_bites(room))
            return;
        ask_box_on(0xBD01);
        break;
    case 2:
        healing_found();
        chest(find, 30, 0xBC6C);
        break;
    case 3:
        *find = 0xFF;
        gold(100);
        if (chest_bites(room))
            return;
        ask_gold();
        ask_box_on(0xBCAF);
        break;
    case 4:
        if (me == WIZARD) {
            ask_box_on(0xBE27);
            break;
        }
        *find = 0xFF;
        hero->weapons |= 64;
        ask_box_on(0xBE03);
        break;
    case 5:
        healing_found();
        chest(find, 50, 0xBD18);
        break;
    case 6:
        if (hero->armour & A_MAGNUS)
            break;
        if (hoard == 2)
            *find = 0xFF;
        c = lore + LORE_CHESTS + 2 * hoard;
        ++hoard;
        board->things[CELL(c[0], c[1])] = 0;
        hero->armour |= A_MAGNUS;
        ask_box_on(0xBEFD);
        break;
    case 7:                             /* the throne moves, and there is a door behind it */
        *find = 0xFF;
        ask_box_on(0xBFA0);
        throne_moves(98);
        break;
    case 8:
        *find = 0xFF;
        hero->finds |= F_TALISMAN;
        ask_box_on(0xC016);
        break;
    case 9:
        *find = 0xFF;
        hero->finds |= F_BORIN;
        ask_box_on(0xC03A);
        break;
    case 10:
        ask_box_on(0xC07C);
        chest(find, 200, 0xC054);
        break;
    case 11:
        hero->finds |= F_WAND;
        chest(find, 150, 0xBD55);
        break;
    case 12:
        chest(find, 200, 0xBCD7);
        break;
    case 13:
        if (me == WIZARD) {
            ask_box_on(0xBE71);
            break;
        }
        *find = 0xFF;
        hero->armour |= A_SHIELD;
        ask_box_on(0xBE4B);
        break;
    case 14:
        *find = 0xFF;
        ask_box_on(0xBE97);
        break;
    case 15:
        *find = 0xFF;
        foe = monsters + 1;
        foe->flags |= M_ACTS;
        ask_box(0xBECB);
        attacked(foe, hero);
        break;
    case 16:
        *find = 0xFF;
        hero->finds |= F_BLADE;
        ask_box_on(0xBFE0);
        break;
    case 17:
        chest(find, 200, 0xC054);
    }
}
