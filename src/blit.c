/* Pixels to Layer 2 and to the sprites. In main memory: it uses the windows. */
#include <stdint.h>
#include <arch/zxn.h>
#include <z80.h>
#include "dma/dma.h"
#include "game.h"

uint8_t draw_page = PAGE_SCREEN;
static uint8_t shown_page = PAGE_SCREEN;

void screen_draw_hidden(void)
{
    draw_page = shown_page == PAGE_SCREEN ? PAGE_SCREEN2 : PAGE_SCREEN;
}

void screen_show(void)
{
    frame();
    shown_page = draw_page;
    ZXN_NEXTREGA(REG_LAYER_2_RAM_BANK, draw_page >> 1);
    sprites_send();
}

void screen_clear(void)
{
    uint8_t i;

    for (i = 0; i != 6; ++i) {
        out_window(draw_page + i);
        sp_dma_fill(OUT_WINDOW, 8192, 0);
    }
}

void screen_from(uint8_t page)
{
    uint8_t i;

    for (i = 0; i != 6; ++i) {
        out_window(draw_page + i);
        in_window(page + i);
        sp_dma_copy(IN_WINDOW, OUT_WINDOW, 8192);
    }
}

/* n pixels of a row, 1 to 255, without the transparent ones. */
static void row_over(uint8_t *to, const uint8_t *from, uint8_t n) __naked __z88dk_callee __preserves_regs(iyl,iyh)
{
    (void)to;
    (void)from;
    (void)n;
__asm
    pop hl
    pop de
    pop bc
    dec sp
    pop af
    push hl
    ld h,b
    ld l,c
    ld c,a
    ld b,0
    ld a,0xE3
    ldirx
    ret
__endasm;
}
/* The same in C:
static void row_over(uint8_t *to, const uint8_t *from, uint8_t n)
{
    for (; n; --n, ++to, ++from)
        if (*from != 0xE3)
            *to = *from;
}
 */

void image(const uint8_t *from, uint8_t w, uint8_t h, int16_t x, int16_t y)
{
    uint8_t n = w, row, page = 0xFF;

    if (x < 0) {
        from -= x;
        n += x;
        x = 0;
    }
    if (x + n > 256)
        n = 256 - x;
    for (; h; --h, ++y, from += w) {
        if (y < 0)
            continue;
        if (y > 191)
            return;
        row = (uint8_t)y;
        if (row >> 5 != page) {
            page = row >> 5;
            out_window(draw_page + page);
        }
        row_over(OUT_AT(x, row), from, n);
    }
}

void picture(uint16_t n, int16_t x, int16_t y)
{
    static pic_t p;

    pic_get(n, &p);
    in_window(p.page);
    image(IN_WINDOW + p.off, (uint8_t)p.w, (uint8_t)p.h, x, y);
}

void box_fill(uint8_t x, uint8_t y, uint16_t w, uint8_t h, uint8_t colour)
{
    for (; h; --h, ++y) {
        out_window(draw_page + (y >> 5));
        sp_dma_fill(OUT_AT(x, y), w, colour);
    }
}

void pixel(uint8_t x, uint8_t y, uint8_t colour)
{
    out_window(draw_page + (y >> 5));
    *OUT_AT(x, y) = colour;
}

/* The furniture on the map, for the line of sight. */
void furniture_in(void)
{
    in_window(PAGE_SHOP + 1);
}

/* --- sprites ------------------------------------------------------------------- */

sprite_t sprites[SPRITES];

void pattern_send(const uint8_t *from, uint8_t n, uint8_t row)
{
    uint8_t i;

    IO_SPRITE_SLOT = n;
    for (i = 16; i; --i, from += row)
        z80_otir((void *)from, 0x5B, 16);
}

/* The hardware's sprites in order. The lowest number is on top. */
void sprites_send(void)
{
    const sprite_t *s = sprites;
    uint8_t i, a, b, n;
    uint16_t x;
    int16_t y;

    IO_SPRITE_SLOT = 0;
    for (i = 0; i != SPRITES; ++i, ++s) {
        n = s->pattern;
        y = s->y + 32;
        for (b = 0; b != s->tall; ++b, y += 16)
            for (a = 0, x = s->x + 32; a != s->wide; ++a, x += 16, ++n) {
                IO_SPRITE_ATTRIBUTE = (uint8_t)x;
                IO_SPRITE_ATTRIBUTE = (uint8_t)y;
                IO_SPRITE_ATTRIBUTE = (uint8_t)(x >> 8) & 1;
                IO_SPRITE_ATTRIBUTE = s->shows ? 0xC0 | n : 0x40 | n;
                IO_SPRITE_ATTRIBUTE = 0;
            }
    }
}
