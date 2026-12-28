/* The figures of a room as sprites. Each has 2 x 3 patterns of its own. A figure
 * that something stands in front of loses those pixels before it goes to the hardware. */
/* 110: zsdcc says that it has turned a condition round. There is nothing to correct. */
#pragma disable_warning 110
#include <string.h>
#include "view.h"

static uint8_t figures_n;

/* WORKAROUND(z88dk #3217): the plain form is  static uint8_t pixels[32 * 48];  z80asm warns
 * of an integer range where the high byte of an array in a bank is taken. */
#define PIXELS_SIZE (32 * 48)
static uint8_t pixels_room[PIXELS_SIZE];
static uint8_t *pixels = pixels_room;

/* The 64 numbers of the original's table to pictures: 7 to 15 are the same one. */
static uint16_t picture_of(uint8_t n)
{
    return PIC_FIGURES_FRAME00 + (n < 8 ? n : n < 16 ? 7 : n - 8);
}

/* The pixels of t that lie over f go out of it. */
static void cut(const figure_t *f, const thing_t *t)
{
    static pic_t p;
    int16_t left, right, top, bottom;
    const uint8_t *from;
    uint8_t *to;
    uint8_t w, n;

    pic_get(t->picture, &p);
    left = t->x > f->x ? t->x : f->x;
    right = t->x + (int16_t)p.w < f->x + 24 ? t->x + (int16_t)p.w : f->x + 24;
    top = t->y > f->y ? t->y : f->y;
    bottom = t->y + (int16_t)p.h < f->y + 48 ? t->y + (int16_t)p.h : f->y + 48;
    if (left >= right || top >= bottom)
        return;
    in_window(p.page);
    w = (uint8_t)(right - left);
    from = IN_WINDOW + p.off + (uint16_t)(top - t->y) * p.w + (uint16_t)(left - t->x);
    to = pixels + ((uint16_t)(top - f->y) << 5) + (uint16_t)(left - f->x);
    for (; top != bottom; ++top, from += p.w, to += 32)
        for (n = 0; n != w; ++n)
            if (from[n] != PIC_TRANSPARENT)
                to[n] = PIC_TRANSPARENT;
}

/* The pixels of a figure, without what stands in front of it. */
static void figure_pixels(const figure_t *f)
{
    static pic_t p;
    const uint8_t *from;
    uint8_t *to = pixels;
    uint8_t k;

    memset(pixels, PIC_TRANSPARENT, PIXELS_SIZE);
    pic_get(picture_of(f->picture), &p);
    in_window(p.page);
    from = IN_WINDOW + p.off;
    for (k = (uint8_t)p.h; k; --k, from += 24, to += 32)
        memcpy(to, from, 24);
    for (k = 0; k != things_n; ++k)
        if (things[k].depth > f->depth)
            cut(f, things + k);
}

static void figure_send(uint8_t i)
{
    uint8_t k, first = 1 + 6 * i;

    for (k = 0; k != 3; ++k) {
        pattern_send(pixels + 512 * k, first + 2 * k, 32);
        pattern_send(pixels + 512 * k + 16, first + 2 * k + 1, 32);
    }
}

static void figure_build(uint8_t i)
{
    figure_pixels(figures + i);
    figure_send(i);
}

/* Which sprite has which figure: the nearest has the lowest number. */
static void figures_order(void)
{
    uint8_t i, k, place;
    sprite_t *s;

    for (i = 0; i != FIGURES; ++i) {
        if (i >= figures_n)
            continue;
        place = 1;
        for (k = 0; k != figures_n; ++k)
            if (figures[k].depth > figures[i].depth || (figures[k].depth == figures[i].depth && k > i))
                ++place;
        s = sprites + place;
        s->x = figures[i].x;
        s->y = figures[i].y;
        s->pattern = 1 + 6 * i;
        s->shows = figures[i].used;
    }
}

void figures_clear(void)
{
    uint8_t i;

    for (i = 1; i != SPRITES; ++i) {
        sprites[i].shows = 0;
        sprites[i].wide = 2;
        sprites[i].tall = 3;
        sprites[i].pattern = 1;
    }
    figures_n = 0;
}

void *figures_hide(void)
{
    figures_clear();
    sprites[0].shows = 0;
    return 0;
}

static uint8_t height(uint8_t n)
{
    return ORIG(0xC233)[4 * n];
}

static void figure_add(uint8_t cell, uint8_t picture, uint8_t who)
{
    figure_t *f = figures + figures_n;

    if (figures_n == FIGURES)
        return;
    ++figures_n;
    f->used = 1;
    f->depth = 3 * cell + 1;
    f->picture = picture;
    f->hero = who;
    f->x = VIEW_X(cell) + 24 - 12;
    f->y = VIEW_Y(cell) + 15 + 16 - height(picture);
}

/* The cell of the view for a place in the room. */
static uint8_t cell_of(uint8_t x, uint8_t y)
{
    const uint8_t *r = ORIG(0xC474) + 4 * view_room;

    return ORIG(0xB772)[(uint8_t)(x - r[0]) + 6 * (uint8_t)(y - r[1])];
}

void *room_figures(void)
{
    const uint8_t *offset = ORIG(0xB737);
    uint8_t i, t;

    figures_clear();
    for (i = 0; i != HEROES; ++i)
        if (heroes[i].alive && heroes[i].room == view_room)
            figure_add(cell_of(heroes[i].x, heroes[i].y), heroes[i].figure, i);
    for (i = 0; i != 30; ++i) {
        if (!view_cells[i])
            continue;
        t = board->things[view_at + offset[i]];
        if (t && t < T_ROCK)
            figure_add(i, monsters[t - 1].picture, 0xFF);
    }
    for (i = 0; i != figures_n; ++i)
        figure_build(i);
    figures_order();
    sprites[0].shows = 1;
    return 0;
}

/* A box is on Layer 2, under the sprites. So what it covers of a figure goes. */
void *figures_box(void)
{
    uint8_t i, a, b;
    int16_t x, y, left = arg[0], top = arg[1], right = left + arg[2], bottom = top + arg[3];
    figure_t *f = figures;

    for (i = 0; i != figures_n; ++i, ++f) {
        if (f->x >= right || f->x + 24 <= left || f->y >= bottom || f->y + 48 <= top)
            continue;
        figure_pixels(f);
        for (b = 0, y = f->y; b != 48; ++b, ++y)
            for (a = 0, x = f->x; a != 24; ++a, ++x)
                if (y >= top && y < bottom && x >= left && x < right)
                    pixels[(uint16_t)b << 5 | a] = PIC_TRANSPARENT;
        figure_send(i);
    }
    return 0;
}

/* The arrow has 24 x 8 pixels: two patterns. */
void pointer_build(void)
{
    static pic_t p;
    uint8_t y;
    const uint8_t *from;

    memset(pixels, PIC_TRANSPARENT, PIXELS_SIZE);
    pic_get(PIC_POINTER_ARROW, &p);
    in_window(p.page);
    from = IN_WINDOW + p.off;
    for (y = 0; y != 8; ++y, from += 24)
        memcpy(pixels + ((uint16_t)y << 5), from, 24);
    pattern_send(pixels, 61, 32);
    pattern_send(pixels + 16, 62, 32);
    sprites[0].wide = 2;
    sprites[0].tall = 1;
    sprites[0].pattern = 61;
}

static uint8_t mine(void)
{
    uint8_t i;

    for (i = 0; i != figures_n; ++i)
        if (figures[i].hero == me)
            return i;
    return 0;
}

void *room_blink(void)
{
    figures[mine()].used = arg[0];
    figures_order();
    return 0;
}

/* A step: 12 passes of the original, in which the figure moves by 4 and 2 pixels six
 * times. Here it moves in every frame, over the same time. */
void *room_walk(void)
{
    figure_t *f = figures + mine();
    uint8_t way = arg[0], pass, n, leg = 0xFF, i = (uint8_t)(f - figures);
    int16_t x, y, to_x, to_y;

    to_x = f->x + 24 * walk_across[way];
    to_y = f->y + 12 * walk_down[way];
    x = f->x;
    y = f->y;
    f->depth = 3 * cell_of(hero->x, hero->y) + 1;
    for (n = 1; n <= 12 * PASS_FRAMES; ++n) {
        pass = (n - 1) / PASS_FRAMES;
        if (walk_legs[pass] != leg) {
            leg = walk_legs[pass];
            f->picture = hero->figure - 1 + leg;
        }
        f->x = x + (int16_t)(24 * n / (12 * PASS_FRAMES)) * walk_across[way];
        f->y = y + (int16_t)(12 * n / (12 * PASS_FRAMES)) * walk_down[way];
        if (!(pass & 1) && (n - 1) % PASS_FRAMES == 0)
            sound_play(0);
        figure_build(i);
        figures_order();
        pointer_move();
        frame();
    }
    f->picture = hero->figure;
    f->x = to_x;
    f->y = to_y;
    figure_build(i);
    figures_order();
    return 0;
}
