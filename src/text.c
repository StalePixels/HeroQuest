/* The texts of the original. They stay in its data, as scripts: docs/map.md. */
#include <stdint.h>
#include <arch/zxn.h>
#include "game.h"

uint16_t text_place;                    /* row of pixels * 32 + column, from line 16 of the screen */
uint8_t text_light, text_colour;
const uint8_t *text_end;

static uint8_t turned;                  /* dark on the colour */

/* The first of 8 indexes from dark to light, for the 8 inks of the Spectrum. */
static const uint8_t ramps[8] = { 0, 48, 32, 56, 40, 64, 24, 0 };
/* A letter is lit from above. */
static const uint8_t shade[8] = { 7, 7, 6, 6, 5, 5, 4, 4 };

#define PAPER_LIGHT 86                  /* the parchment of a box */
#define INK_DARK    17

static void letter(uint8_t c)
{
    const uint8_t *g = ORIG(0xB34B) + (uint16_t)(uint8_t)(c - 0x30) * 8;
    uint8_t row, bits, i, ink, paper, y, page = 0xFF;
    /* WORKAROUND(z88dk peep-314b): the plain form is ramps[text_colour & 7] + shade[row]. The release
     * then has shade[row] twice. */
    uint8_t ramp = ramps[text_colour & 7];
    uint8_t *to;

    y = (uint8_t)(text_place >> 5) + 16;
    for (row = 0; row != 8; ++row, ++y) {
        if (y >> 5 != page) {
            page = y >> 5;
            out_window(draw_page + page);
        }
        to = OUT_AT((text_place & 31) << 3, y);
        bits = *g++;
        if (text_light) {
            ink = INK_DARK;
            paper = PAPER_LIGHT;
        } else {
            ink = ramp + shade[row];
            paper = 0;
            if (turned)
                bits = ~bits;
        }
        for (i = 8; i; --i, bits <<= 1)
            *to++ = bits & 0x80 ? ink : paper;
    }
}

static void row_of(uint8_t left, uint8_t middle, uint8_t right, uint8_t w)
{
    uint16_t at = text_place;

    letter(left);
    for (++text_place, w -= 2; w; --w, ++text_place)
        letter(middle);
    letter(right);
    text_place = at + 256;
}

void text_at(uint16_t offset)
{
    text_place = offset;
}

void text_run(const uint8_t *p)
{
    uint8_t c, w, h;
    uint16_t at;

    for (;;) {
        c = *p++;
        switch (c) {
        case 0:
        case 0xFA:
            text_end = p;
            return;
        case 0xFB:
            text_colour = *p++;
            break;
        case 0xFC:
            at = text_place;
            text_place = p[0] | (uint16_t)p[1] << 8;
            w = p[2];
            h = p[3];
            p += 4;
            row_of(0x60, 0x61, 0x62, w);
            for (h -= 2; h; --h)
                row_of(0x63, 0x5F, 0x64, w);
            row_of(0x65, 0x66, 0x67, w);
            text_place = at;
            break;
        case 0xFE:
            break;
        case 0xFF:
            text_place = p[0] | (uint16_t)p[1] << 8;
            p += 2;
            break;
        default:
            letter(c);
            ++text_place;
        }
    }
}

/* Where a script of the original is now. */
uint8_t *script_of(uint16_t a)
{
    if (a >= TABLES_FIRST)
        return ORIG(a);
    if (a >= LINES_FROM)
        return (uint8_t *)(a - LINES_FROM + LINES_AT);
    if (a >= LISTS_FROM)
        return (uint8_t *)(a - LISTS_FROM + LISTS_AT);
    return MENU(a);
}

void text(uint16_t script)
{
    text_run(script_of(script));
}

/* The same with dark letters on the colour, for what is chosen. */
void text_turned(const uint8_t *p)
{
    turned = 1;
    text_run(p);
    turned = 0;
}

/* A box: place, width, height, and its characters. */
void text_box(uint16_t box)
{
    const uint8_t *p = ORIG(box);
    uint8_t w, h, i;
    uint16_t at = p[0] | (uint16_t)p[1] << 8;

    w = p[2];
    h = p[3];
    p += 4;
    arg[0] = (uint8_t)((at & 31) << 3);
    arg[1] = (uint8_t)(at >> 5) + 16;
    arg[2] = (uint8_t)((w + 2) << 3);
    arg[3] = (uint8_t)((h + 2) << 3);
    FAR(figures_box, BANK_VIEW);
    text_light = 1;
    text_place = at;
    row_of(0x68, 0x69, 0x6A, w + 2);
    for (; h; --h) {
        at = text_place;
        letter(0x6B);
        for (i = w; i; --i) {
            ++text_place;
            letter(*p++);
        }
        ++text_place;
        letter(0x6C);
        text_place = at + 256;
    }
    row_of(0x6D, 0x6E, 0x6F, w + 2);
    text_light = 0;
}
