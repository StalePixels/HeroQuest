/* The turn of Morcar: each monster goes to a hero in its room and attacks. */
#include "rules.h"

#define THERE   0                       /* the hero is on the next cell */
#define NO_WAY  2
#define BESIDE  3                       /* it does not have to walk */

static hero_t *prey;
static uint8_t px, py;

/* 0: the monster can go there. 0xFF: the hero is there. */
static uint8_t cell_free(uint8_t x, uint8_t y)
{
    if (prey->alive && prey->x == x && prey->y == y)
        return 0xFF;
    return who_is_at(x, y, prey->id);
}

/* One cell along one side: 0 it went there, 1 not, 0xFF the hero is there. */
static uint8_t along(uint8_t ax, uint8_t ay)
{
    uint8_t x = px + ax, y = py + ay, r;

    if (x == px && y == py)
        return 1;
    r = cell_free(x, y);
    if (r)
        return r == 0xFF ? 0xFF : 1;
    px = path[path_n][0] = x;
    py = path[path_n][1] = y;
    ++path_n;
    return 0;
}

static uint8_t way_there(hero_t *h)
{
    uint8_t dx, dy, ax, ay, r, down_first;

    prey = h;
    path_n = 0;
    if (!h->alive || h->room != foe->room || h->flags & H_VEIL)
        return NO_WAY;
    if ((board->rooms[CELL(h->x, h->y)] & ROOM) != foe->room)
        return NO_WAY;
    px = foe->x;
    py = foe->y;
    ax = h->x > px ? 1 : h->x == px ? 0 : 0xFF;
    ay = h->y > py ? 1 : h->y == py ? 0 : 0xFF;
    dx = h->x > px ? h->x - px : px - h->x;
    dy = h->y > py ? h->y - py : py - h->y;
    down_first = dx < dy;
    /* a fault: the original counts the moves of the monster and never looks at the count */
    for (;;) {
        /* the longer side first, and the other one when something is in the way */
        r = 1;
        if (down_first ? py != h->y : px != h->x)
            r = down_first ? along(0, ay) : along(ax, 0);
        if (r == 1) {
            if (down_first ? px == h->x : py == h->y)
                return NO_WAY;
            r = down_first ? along(ax, 0) : along(0, ay);
            if (r == 1)
                return NO_WAY;
        }
        if (r == 0xFF)
            return path_n ? THERE : BESIDE;
    }
}

static void monster_walks(void)
{
    uint8_t i, v;
    uint16_t c;

    for (i = 0; i != path_n; ++i) {
        c = CELL(foe->x, foe->y);
        v = board->things[c];
        board->things[c] = 0;
        foe->x = path[i][0];
        foe->y = path[i][1];
        board->things[CELL(foe->x, foe->y)] = v;
        ask_plan_again();
    }
}

static void monster_goes(void)
{
    hero_t *h;
    uint8_t r;

    if (!foe->type || foe->type & UNSEEN || !(foe->flags & M_ACTS))
        return;
    if (foe->flags & M_ASLEEP) {
        die();
        if (die_r != 5)
            return;
        foe->flags &= ~M_ASLEEP;
    }
    if (foe->flags & M_TEMPEST) {
        foe->flags &= ~M_TEMPEST;
        return;
    }
    for (h = heroes; h != heroes + HEROES; ++h) {
        r = way_there(h);
        if (r != THERE && r != BESIDE)
            continue;
        if (r == THERE)
            monster_walks();
        ask_wait(50);
        attacked(foe, h);
        ask_plan();
        ask_line(0xA44C);
        return;
    }
}

void morcar(void)
{
    uint8_t i;

    ask_plan();
    ask_line_wait(0xA44C);
    for (i = 0; i != MONSTERS; ++i) {
        foe = monsters + i;
        monster_goes();
    }
    ask_line(0xA464);
    ask_wait(100);
    if (!quest_goes_on())
        return;
    for (i = 0; i != HEROES; ++i)
        heroes[i].flags &= ~H_VEIL;
}
