/* The state, the rooms, and what is seen of them. */
#include "rules.h"

uint8_t lore[LORE_SIZE];
hero_t heroes[HEROES];
monster_t monsters[MONSTERS];
hero_t *hero, *who;
monster_t *foe;
uint8_t me;
uint8_t quest, gone, sprung;
uint8_t alive_before[4];
uint8_t finds_gold[43], finds_trap[43], room_known[43];
uint8_t moves, acts, once, over, dice, trap, walk, walk_way;
uint16_t last_door;
uint8_t event, event_had, woken, finder, first_out, hoard, found;
uint8_t deck[26], deck_n;
uint8_t path[24][2], path_n;            /* morcar.c: the cells of a walk */
uint8_t kit[4][5];                      /* quest.c */
const uint8_t kit_from[4] = { 13, 13, 11, 11 }, kit_size[4] = { 3, 3, 5, 4 };
uint8_t swords, shields, attack_dice, defend_dice;
uint16_t view_at;
uint8_t view_room, view_colour, first_time;

const uint16_t row_starts[ROWS] = {
    0, 26, 52, 78, 104, 130, 156, 182, 208, 234, 260, 286, 312, 338, 364, 390, 416, 442, 468
};

#define VIEW_CELLS 30

/* The room becomes the last one: its corner, its colour, and whether this is the first time. */
void room_enter(uint8_t room)
{
    const uint8_t *r = ORIG(0xC474) + 4 * room;
    uint16_t n;
    uint8_t i;

    view_room = room;
    view_at = CELL(r[0], r[1]);
    view_colour = r[2];
    first_time = 0;
    if (room_known[room])
        return;
    first_time = 1;
    switch (quest) {
    case 1:
        if (room == 22) {               /* Sir Ragnar is free, and the alarm sounds */
            heroes[RAGNAR].alive = 1;
            finder = me;
            for (n = 0; n != PLANE; ++n)
                board->rooms[n] |= SEEN | NEAR;
            for (i = 0; i != MONSTERS; ++i)
                monsters[i].type &= ~UNSEEN;
        }
        break;
    case 5:
        if (room == 29) {
            event = 1;                  /* the room does not count as known */
            return;
        }
        break;
    case 9:
        if (room == 24) {
            event = 1;
            return;
        }
        break;
    case 11:
        if (room == 31) {
            event = 1;
            return;
        }
    }
    room_known[room] = 0xFF;
}

static void cell_mark(uint16_t c)
{
    uint8_t *p = board->rooms + c;

    *p |= SEEN | NEAR;
    p[1] |= NEAR;
    if (c + COLUMNS < PLANE)
        p[COLUMNS] |= NEAR;
}

void room_mark(void)
{
    const uint8_t *offset = ORIG(0xB737);
    uint16_t c;
    uint8_t i;

    for (i = VIEW_CELLS; i; --i) {
        c = view_at + *offset++;
        if ((board->rooms[c] & ROOM) == view_room && view_room)
            cell_mark(c);
    }
}

void wake(uint8_t room)
{
    monster_t *m = monsters;
    uint8_t i;

    for (i = MONSTERS; i; --i, ++m)
        if (m->type && m->room == room)
            m->type &= ~UNSEEN;
}

void room_show(uint16_t cell)
{
    room_enter(board->rooms[cell] & ROOM);
    room_mark();
    lines_mark();
    wake(view_room);
}

/* --- the four lines ----------------------------------------------------------- */

static void line_cell(uint8_t x, uint8_t y)
{
    uint8_t *p = board->rooms + CELL(x, y);

    *p |= SEEN;
    if (x != COLUMNS - 1)
        p[1] |= NEAR;
    if (y != ROWS - 1)
        p[COLUMNS] |= NEAR;
}

/* A wall, or a door that is not open, in the way `wall` with the door `door`. */
#define SHUT(w, wall, door) ((w) & (wall) || ((w) & (door) && !((w) & OPEN)))

static void line_wake(uint8_t x, uint8_t y)
{
    uint8_t t = board->things[CELL(x, y)];

    if (t && t < T_ROCK)
        monsters[t - 1].type = 1;
}

static void lines_from(uint8_t way, uint8_t x, uint8_t y)
{
    uint8_t w;

    for (;;) {
        line_cell(x, y);
        switch (way) {
        case WAY_NORTH:
            w = board->walls[CELL(x, y)];
            if (!y || SHUT(w, WALL_N, DOOR_N))
                return;
            --y;
            break;
        case WAY_SOUTH:
            if (y == ROWS - 1)
                return;
            w = board->walls[CELL(x, y + 1)];
            if (SHUT(w, WALL_N, DOOR_N))
                return;
            ++y;
            break;
        case WAY_WEST:
            w = board->walls[CELL(x, y)];
            if (!x || SHUT(w, WALL_W, DOOR_W))
                return;
            --x;
            break;
        default:
            if (x == COLUMNS - 1)
                return;
            w = board->walls[CELL(x + 1, y)];
            if (SHUT(w, WALL_W, DOOR_W))
                return;
            ++x;
        }
        line_wake(x, y);
    }
}

void lines_mark(void)
{
    static const uint8_t ways[4] = { WAY_NORTH, WAY_SOUTH, WAY_WEST, WAY_EAST };
    uint8_t i, x = hero->x, y = hero->y;

    if (quest == 9)
        return;
    for (i = 0; i != 4; ++i) {
        lines_from(ways[i], x, y);
        if (x == 12)
            lines_from(ways[i], 13, y);
        else if (x == 13)
            lines_from(ways[i], 12, y);
    }
}

uint8_t view_begin(void)
{
    uint8_t i, room = board->rooms[CELL(hero->x, hero->y)] & ROOM;

    for (i = 0; i != HEROES; ++i)
        if (heroes[i].alive)
            heroes[i].room = board->rooms[CELL(heroes[i].x, heroes[i].y)] & ROOM;
    hero->room = room;
    room_enter(room);
    room_mark();
    lines_mark();
    if (first_time)
        wake(room);
    first_time = 0;
    return room;
}

/* --- who is where ------------------------------------------------------------------ */

uint8_t who_is_at(uint8_t x, uint8_t y, uint8_t but)
{
    uint16_t c;
    uint8_t i;

    for (i = 0, who = heroes; i != 4; ++i, ++who)
        if (i != but && who->alive && who->x == x && who->y == y)
            return 1;
    c = CELL(x, y);
    if (board->things[c])
        return 2;
    if ((board->rooms[c] & ROOM) != foe->room)
        return 3;
    return 0;
}

void gold(uint16_t n)
{
    hero->gold += n;
}

/* A hit is the end of every monster. */
void monster_dies(monster_t *m)
{
    uint8_t i;

    m->points &= 15;
    m->type = 0;
    m->flags &= ~M_ACTS;
    board->things[CELL(m->x, m->y)] = 0;
    switch (m->kind) {
    case 8:
        gold(100);
        break;
    case 10:                            /* a fault: also for those who are dead */
        for (i = 0; i != 4; ++i)
            heroes[i].gold += 150;
        break;
    case 14:
        gold(10);
        break;
    case 15:
        gold(20);
        break;
    case 18:
        gold(30);
        hero->finds |= F_BANE;
        ask_line_wait(0xBA55);
        break;
    case 16:
    case 17:
        gold(30);
        break;
    case 19:
        gold(200);
        ask_line_wait(0xBA77);
    }
}

void rest(void)
{
    acts |= ACT_STOP;
    moves = 0;
    ask_moves();
}
