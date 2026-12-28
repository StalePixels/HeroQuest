/* A room: floor, walls, doors and things on Layer 2, from the back to the front.
 * docs/map.md, "The view", has the original's places. */
#include "view.h"

/* The palette set `room` has the colours of a grey room. The original has ten
 * colours of paper; here they are a tint of the stone: the most of red, green
 * and blue, in eighths: tints[]. greys[] is the set as it is in the file, 0 to 7. */

void *view_start(void)
{
    uint8_t i, a, b;

    pointer_build();
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x10);
    for (i = 0; i != 64; ++i) {
        ZXN_NEXTREGA(REG_PALETTE_INDEX, 128 + i);
        a = ZXN_READ_REG(REG_PALETTE_VALUE_8);
        b = ZXN_READ_REG(REG_PALETTE_VALUE_16);
        greys[i][0] = a >> 5;
        greys[i][1] = (a >> 2) & 7;
        greys[i][2] = (a & 3) << 1 | (b & 1);
    }
    return 0;
}

static uint8_t tinted(uint8_t v, uint8_t by)
{
    uint8_t n = (uint8_t)(((uint16_t)v * by + 24) / 49);

    return n > 7 ? 7 : n;
}

void room_colours(uint8_t colour)
{
    const uint8_t *t = tints[(colour >> 3) & 7];
    uint8_t i, r, g, b, light = colour & 64 ? 7 : 6;

    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x10);
    ZXN_NEXTREG(REG_PALETTE_INDEX, 128);
    for (i = 0; i != 64; ++i) {
        r = greys[i][0];
        g = greys[i][1];
        b = greys[i][2];
        if (i < 48) {                   /* the last 16 are wood and metal, the same in all rooms */
            r = tinted(r, t[0] * light);
            g = tinted(g, t[1] * light);
            b = tinted(b, t[2] * light);
        }
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, r << 5 | g << 2 | b >> 1);
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, b & 1);
    }
}

static void thing_add(uint8_t depth, uint16_t n, int16_t x, int16_t y)
{
    thing_t *t = things + things_n;

    if (things_n == THINGS)
        return;
    ++things_n;
    t->depth = depth;
    t->x = x;
    t->y = y;
    t->picture = n;
}

/* A door that stands free: the arch at a point of the view. */
static void arch_add(uint8_t i, uint8_t depth, const uint8_t *place, uint16_t n)
{
    thing_add(depth, n, VIEW_X(i) + place[1] - 12, VIEW_Y(i) + place[0] - 50 + 16);
}

#define HIDDEN(w) (((w) & (SECRET | OPEN)) == SECRET)

static uint16_t shut_or_open(uint16_t shut, uint8_t w)
{
    return w & OPEN ? shut + 1 : shut;
}

/* What is on the far sides of a cell. */
static void walls_draw(uint8_t i, uint16_t c, int16_t x, int16_t y)
{
    uint8_t w = board->walls[c];

    if (w & UNDRAWN) {
        if (!(w & (DOOR_N | DOOR_W)) || HIDDEN(w))
            return;
        if (w & DOOR_N)
            arch_add(i, 3 * i, ORIG(0xB7F6), shut_or_open(PIC_WALLS_ARCH_RIGHT_SHUT, w));
        else
            arch_add(i, 3 * i, ORIG(0xB806), shut_or_open(PIC_WALLS_ARCH_LEFT_SHUT, w));
        return;
    }
    if (w & WALL_N)
        picture(PIC_WALLS_WALL_RIGHT, x + 24, y - 39);
    if (w & WALL_W)
        picture(PIC_WALLS_WALL_LEFT, x, y - 39);
    if (w & DOOR_N)
        picture(HIDDEN(w) ? PIC_WALLS_WALL_RIGHT : shut_or_open(PIC_WALLS_DOOR_LEFT_SHUT, w), x + 24, y - 39);
    else if (w & DOOR_W)
        picture(HIDDEN(w) ? PIC_WALLS_WALL_LEFT : shut_or_open(PIC_WALLS_DOOR_RIGHT_SHUT, w), x, y - 39);
}

/* The arches on the near sides. */
static void arches_near(uint8_t i, uint16_t c)
{
    uint8_t w = board->walls[c + 1];

    if (w & DOOR_W && !HIDDEN(w))
        arch_add(i, 3 * i + 2, ORIG(0xB7E6), shut_or_open(PIC_WALLS_ARCH_LEFT_SHUT, w));
    if (c + COLUMNS >= PLANE)
        return;
    w = board->walls[c + COLUMNS];
    if (w & DOOR_N && !HIDDEN(w))
        arch_add(i, 3 * i + 2, ORIG(0xB7D6), shut_or_open(PIC_WALLS_ARCH_RIGHT_SHUT, w));
}

static void thing_draw(uint8_t i, uint8_t t)
{
    const uint8_t *f;
    int16_t x = VIEW_X(i) + 24, y = VIEW_Y(i) + 15 + 16;

    if (t == T_CHEST)
        thing_add(3 * i + 1, PIC_THINGS_CHEST, x - 12, y - 21);
    else if (t == T_THRONE)
        thing_add(3 * i + 1, PIC_THINGS_THRONE, x - 8, y - 31);
    else if (t >= T_FURNITURE) {
        t -= T_FURNITURE;
        f = lore + LORE_FURNITURE + 6 * t;
        thing_add(3 * i + 1, PIC_FURNITURE(t), x + (int8_t)f[2] - ((f[0] + 1) << 2), y + (int8_t)f[3] - f[1]);
    }
}

/* The room on the hidden buffer. */
static void room_build(void)
{
    const uint8_t *offset = ORIG(0xB737);
    uint8_t i, k, t;
    uint16_t c, at;
    int16_t x, y;

    screen_from(PAGE_FRAME);
    things_n = 0;
    for (i = 0; i != 30; ++i) {
        c = view_at + offset[i];
        view_cells[i] = (board->rooms[c] & ROOM) == view_room;
        if (!view_cells[i])
            continue;
        at = ORIG16(0xC3D0 + 2 * i) - 0xE700 + 32;      /* one of them starts a character before the row */
        x = (int16_t)(at & 31) << 3;
        y = (int16_t)(at >> 5) + 15;
        if (i == 10) {
            x = -8;
            ++y;
        }
        t = board->things[c];
        walls_draw(i, c, x, y);
        in_window(PAGE_FLOOR);
        image(IN_WINDOW + (uint16_t)(t >= T_ROCK && t < T_CHEST - 4 ? floors[t - T_ROCK] : 0) * 1152, 48, 24, x, y);
        thing_draw(i, t);
        arches_near(i, c);
    }
    /* what stands in the room, from the back */
    for (k = 0; k != 91; ++k)
        for (i = 0; i != things_n; ++i)
            if (things[i].depth == k)
                picture(things[i].picture, things[i].x, things[i].y);
}

void *room_draw(void)
{
    screen_draw_hidden();
    room_build();
    panel_draw();
    figures_clear();
    room_figures();
    room_colours(view_colour);
    screen_show();
    return 0;
}

/* --- the panel ----------------------------------------------------------------- */

static void number(uint8_t *to, uint16_t n, uint8_t digits)
{
    for (to += digits; digits; --digits, n /= 10)
        *--to = n % 10 + 0x30;
}

/* In the scripts: 0x925E gold, 0x92AD moves, 0x92B7 points. */
void *panel_moves(void)
{
    uint8_t *p = lore + LORE_PANEL + 12;

    p[7] = moves > 9 ? moves / 10 + 0x30 : 0x5F;
    p[8] = moves % 10 + 0x30;
    text_run(p);
    return 0;
}

void *panel_draw(void)
{
    uint8_t *p = lore + LORE_PANEL;

    text_run(script_of(0xA486));
    text_turned(script_of(*(uint16_t *)script_of(0xA47C + 2 * me)));
    number(p + 7, hero->gold, 4);
    text_run(p);
    p += 12 + 10;
    p[7] = hero->body + 0x30;
    p[15] = hero->mind + 0x30;
    text_run(p);
    panel_moves();
    return 0;
}
