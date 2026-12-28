/* The movement of a hero, doors, and what a cell does to who enters it. */
#include "rules.h"

static uint8_t stopped(void)
{
    walk = 0;
    return STEP_NOT;
}

/* Quest 5: who opens a door here brings the gargoyle to life. */
static void door_alarm(void)
{
    if (quest == 4 && hero->x == 5 && (hero->y == 3 || hero->y == 4))
        monsters[1].flags |= M_ACTS;
}

/* A trap, when somebody comes to it. */
static void trap_starts(uint16_t c)
{
    uint8_t v = board->things[c];
    const uint8_t *t;

    if (v >= 0x37)
        return;
    t = lore + LORE_TRAPS + 2 * (v - T_PIT);
    board->things[c] = t[0];
    trap = t[1];
    walk = 0;
}

/* Room 0 of quest 10 leads to one of 11 places. */
static void portal(void)
{
    const uint8_t *p;
    uint8_t e;

    do {
        e = die();
        e += die();
        p = lore + LORE_PORTALS + 4 * e;
    } while (p[0] == hero->room);
    hero->armour &= ~A_ASKED;
    hero->room = p[0];
    hero->x = p[1];
    hero->y = p[2];
    last_door = CELL(p[1], p[2]) + p[3];
    board->walls[last_door] |= OPEN;
}

uint8_t step(uint8_t way)
{
    uint8_t w, door, t, room;
    uint8_t x = hero->x, y = hero->y;
    uint8_t across = way == WAY_WEST || way == WAY_EAST;
    uint16_t edge, to;

    if (acts & ACT_STOP || !moves)
        return stopped();
    /* a wall is a part of the cell to the south or to the east of it */
    edge = CELL(x, y);
    switch (way) {
    case WAY_WEST:
        if (!x)
            return stopped();
        --x;
        to = edge - 1;
        break;
    case WAY_EAST:
        if (x == COLUMNS - 1)
            return stopped();
        ++x;
        to = ++edge;
        break;
    case WAY_NORTH:
        if (!y)
            return stopped();
        --y;
        to = edge - COLUMNS;
        break;
    default:
        if (y == ROWS - 1)
            return stopped();
        ++y;
        edge += COLUMNS;
        to = edge;
    }
    w = board->walls[edge];
    if (w & (across ? WALL_W : WALL_N) && (!(hero->flags & H_PASSES) || !(board->rooms[to] & ROOM)))
        return stopped();
    door = 0;
    if (w & (across ? DOOR_W : DOOR_N)) {
        if (!(w & OPEN)) {
            if (w & SECRET)
                return stopped();
            door_alarm();
            ask_sound(8);
            door = OPEN;
        }
        if (last_door == edge)
            return stopped();
        last_door = edge;
    }
    t = board->things[to];
    if (t) {
        if (t < T_PIT || t >= T_CHEST)
            return stopped();
        trap_starts(to);
    }
    board->walls[edge] |= door;
    hero->x = x;
    hero->y = y;
    if (t >= T_STAIRS && t < T_STAIRS + 4) {
        walk = 0;
        hero_out();
        return STEP_OUT;
    }
    hero->figure = lore[LORE_FIGURES + me] + lore[LORE_FIGURES + 5 + way];
    acts |= ACT_MOVED;
    --moves;
    ask_moves();
    if (!door)
        ask_sound(0);
    room = board->rooms[to] & ROOM;
    if (room == hero->room) {
        lines_mark();
        return STEP_WALK;
    }
    if (!room && quest == 9)
        portal();
    ask_room();
    return STEP_ROOM;
}

/* A walk to a cell of the map, in a straight line. */
void walk_to(uint8_t x, uint8_t y)
{
    if (x == hero->x) {
        if (y == hero->y)
            return;
        walk_way = y < hero->y ? WAY_NORTH : WAY_SOUTH;
        walk = y < hero->y ? hero->y - y : y - hero->y;
    } else if (y == hero->y) {
        walk_way = x < hero->x ? WAY_WEST : WAY_EAST;
        walk = x < hero->x ? hero->x - x : x - hero->x;
    }
}

/* All the doors around the hero. */
void doors_open(void)
{
    uint16_t c = CELL(hero->x, hero->y);
    uint8_t *w = board->walls + c;

    ask_room();
    if (*w & (DOOR_N | DOOR_W) && !(*w & (OPEN | SECRET))) {
        *w |= OPEN;
        ask_sound(8);
        room_show(*w & DOOR_W ? c - 1 : c - COLUMNS);
    }
    ++w;
    if (*w & DOOR_W && !(*w & (OPEN | SECRET))) {
        *w |= OPEN;
        ask_sound(8);
        room_show(c + 1);
    }
    w += COLUMNS - 1;
    if (c + COLUMNS < PLANE && *w & DOOR_N && !(*w & (OPEN | SECRET))) {
        *w |= OPEN;
        ask_sound(8);
        room_show(c + COLUMNS);
    }
    door_alarm();
}

/* --- traps --------------------------------------------------------------------- */

/* One body point less for the hero of this turn. */
static void hurt(uint16_t box)
{
    ask_sound(3);
    ask_box(box);
    rest();
    if (!--hero->body)
        hero_dies(me);
    else
        ask_points();
}

/* Rock falls on a cell. `open` is another one, that is free from now on. */
static void rock_falls(uint16_t open, uint8_t x, uint8_t y)
{
    uint16_t c = CELL(x, y);

    board->things[open] = 0;
    foe = monsters;
    if (who_is_at(x, y, me) != 1) {
        board->things[c] = T_FALLEN;
        return;
    }
    skulls(3);                          /* a fault: the dice roll, and it is always 1 */
    if (--who->body)
        return;
    board->things[c] = T_FALLEN;
    hero_dies(who->id);
}

static void roof_falls(void)
{
    uint8_t d;

    if (quest == 11) {
        sprung |= 1 << me;
        if (sprung != 15)
            return;
        rest();
        ask_box(0xC173);
        rock_falls(CELL(1, 0), 0, 0);
        return;
    }
    ask_box(0xC173);
    if (quest == 4) {
        rock_falls(CELL(25, 6), 25, 7);
        return;
    }
    d = die();
    if (d < 4 || (d == 4 && hero->armour & A_HELMET && hero->armour_on & A_HELMET))
        return;
    hurt(0xC199);
}

/* What the last step has set off. */
void trap_springs(void)
{
    uint8_t t = trap;

    trap = 0;
    switch (t) {
    case 1:
        hurt(0xAD12);
        break;
    case 2:
        if (combat_die() != SKULL)
            hurt(0xAD12);
        break;
    case 3:
        if (combat_die() != SKULL)
            hurt(0xAD75);
        break;
    case 4:
        roof_falls();
    }
}

/* What a room has for who comes in. */
void room_event(void)
{
    uint8_t bit = 1 << me;

    if (!event)
        return;
    switch (quest) {
    case 5:
        event = 0;
        if (event_had & bit)
            return;
        event_had |= bit;
        kit_back(me);
        ask_box(0xC0C2);
        break;
    case 9:
        event = 0;
        if (hero->armour & (A_HOARD | A_ASKED))
            return;
        ask_room_now();
        if (ask_yes(0xB17F, 0xB1E2))
            hero->armour |= A_HOARD;
        hero->armour |= A_ASKED;
        break;
    case 11:
        if (woken)
            return;
        woken = 1;
        ask_box(0xC10B);
    }
}
