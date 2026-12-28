/* The map: each cell is 8 x 8 pixels, from (24, 24) of the screen. */
#include "view.h"

#define PLAN_X 24
#define PLAN_Y 24

#define INK_SEEN   17                   /* lines on the parchment, and in the dark */
#define PAPER_SEEN 85
#define INK_DARK   28
#define PAPER_DARK 0

static uint8_t cell_x, cell_y;

/* 8 x 8 pixels with one bit each. */
static void glyph(const uint8_t *g, uint8_t ink, uint8_t paper, uint8_t over)
{
    uint8_t row, i, bits;
    uint8_t *to;

    out_window(draw_page + (cell_y >> 5));
    to = OUT_AT(cell_x, cell_y);
    for (row = 8; row; --row, to += 248) {
        bits = *g++;
        for (i = 8; i; --i, bits <<= 1, ++to)
            if (bits & 0x80)
                *to = ink;
            else if (!over)
                *to = paper;
    }
}

/* A sign of the original, from the pictures of the tiles. */
static void sign(uint16_t address)
{
    static pic_t p;

    pic_get(PIC_PLAN_TILES, &p);
    in_window(p.page);
    image(IN_WINDOW + p.off + (address - 0xB24B) * 8, 8, 8, cell_x, cell_y);
}

static uint8_t lines_of(uint16_t c, uint8_t x, uint8_t y)
{
    uint8_t w = board->walls[c];

    if (board->rooms[c] & SEEN)
        return w;
    if (!(board->rooms[c] & NEAR) || !x)
        return 0;
    if (y && !(board->rooms[c - COLUMNS] & SEEN))
        w &= ~(WALL_N | DOOR_N);
    if (!(board->rooms[c - 1] & SEEN))
        w &= ~(WALL_W | DOOR_W);
    return w;
}

static void cell_draw(uint16_t c, uint8_t x, uint8_t y)
{
    uint8_t seen = board->rooms[c] & SEEN, t;
    const uint8_t *f;
    int16_t at;
    uint16_t a;

    cell_x = PLAN_X + 8 * x;
    cell_y = PLAN_Y + 8 * y;
    glyph(ORIG(0xB24B) + ORIG(0xC352)[lines_of(c, x, y) >> 2], seen ? INK_SEEN : INK_DARK, seen ? PAPER_SEEN : PAPER_DARK, 0);
    if (!seen)
        return;
    t = board->things[c];
    if (!t)
        return;
    if (t < T_ROCK)
        sign(ORIG16(0xC3AA + 2 * monsters[t - 1].picture));
    else if (t < T_STAIRS + 4) {
        a = ORIG16(0xC392 + 2 * (t - T_ROCK));
        if (a != 0xB24B)
            sign(a);
    } else if (t == T_THRONE)
        sign(0xB2DB);
    else if (t == T_CHEST)
        sign(0xB2E3);
    else if (t >= T_FURNITURE) {
        t -= T_FURNITURE;
        f = lore + LORE_PIECES + 8 * t;
        at = (int16_t)(f[0] | (uint16_t)f[1] << 8) + 0x0802;        /* rows of 32 characters */
        picture(PIC_PIECE(t), (int16_t)cell_x + ((at & 31) - 2) * 8, (int16_t)cell_y + (at >> 5) - 64);
    }
}

void *plan_again(void)
{
    uint8_t x, y;
    uint16_t c = 0;
    const hero_t *h;

    for (y = 0; y != ROWS; ++y)
        for (x = 0; x != COLUMNS; ++x, ++c)
            cell_draw(c, x, y);
    for (h = heroes; h != heroes + HEROES; ++h)
        if (h->alive) {
            cell_x = PLAN_X + 8 * h->x;
            cell_y = PLAN_Y + 8 * h->y;
            sign(ORIG16(0xC3C6 + 2 * h->id));
        }
    return 0;
}

void *plan_draw(void)
{
    figures_hide();
    screen_draw_hidden();
    screen_clear();
    plan_again();
    return 0;
}

void *plan_open(void)
{
    plan_draw();
    screen_show();
    return 0;
}

void *plan_ray(void)
{
    static uint8_t wait;

    pixel(PLAN_X + arg[0], PLAN_Y + arg[1], 38);
    /* the original copies the picture for each pixel. That is about two frames */
    if (++wait & 1)
        frame();
    return 0;
}
