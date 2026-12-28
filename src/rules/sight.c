/* The line of sight: a line of pixels on a map with one bit for each pixel. The
 * walls that have been seen, the furniture and the figures are ink. */
#include "rules.h"

#ifdef HOST
extern uint8_t the_ink[];
#define ink the_ink
extern uint8_t shop[];
#define furniture_in()
#define SHOP(a) (shop + ((a) - 0xC000))
#elif defined(FLAT)
#define ink ((uint8_t *)0xE800)
#define furniture_in()
#define SHOP(a) ((const uint8_t *)((a) - 0xF000 + 0xB000))
#else
#define ink ((uint8_t *)0x2800)         /* in the page of the board */
void furniture_in(void);                /* main memory: the pages of SHOP with the map's furniture go to MMU3 */
#define SHOP(a) ((const uint8_t *)((a) - 0xE000 + 0x6000))
#endif
#define INK_SIZE (COLUMNS * 8 * ROWS)

static uint8_t *spot;                   /* the first byte of the cell */

static void stamp(const uint8_t *from)
{
    uint8_t i, *p = spot;

    for (i = 8; i; --i, p += COLUMNS)
        *p |= *from++;
}

/* The lines of the walls of a cell that show, as the bits of the plane of walls. */
static uint8_t lines_of(uint16_t c, uint8_t x, uint8_t y)
{
    uint8_t w = board->walls[c];

    if (board->rooms[c] & SEEN)
        return w;
    if (!(board->rooms[c] & NEAR) || !x)
        return 0;
    if (w & (WALL_N | DOOR_N) && y && !(board->rooms[c - COLUMNS] & SEEN))
        w &= ~(WALL_N | DOOR_N);
    if (w & (WALL_W | DOOR_W) && !(board->rooms[c - 1] & SEEN))
        w &= ~(WALL_W | DOOR_W);
    return w;
}

static void furniture(uint8_t t)
{
    const uint8_t *f = lore + LORE_PIECES + 8 * (t - T_FURNITURE), *from;
    uint8_t w = f[6], h = f[7], i;
    uint8_t *p = spot;
    int16_t at = (int16_t)(f[0] | (uint16_t)f[1] << 8);

    /* the offset is for rows of 32 bytes */
    p += ((at + 0x0802) >> 5) * COLUMNS - 64 * COLUMNS + ((at + 0x0802) & 31) - 2;
    from = SHOP(f[2] | (uint16_t)f[3] << 8);
    for (; h; --h, p += COLUMNS - w)
        for (i = w; i; --i)
            *p++ |= *from++;
}

static void ink_draw(void)
{
    const uint8_t *glyphs = ORIG(0xB24B), *blob = ORIG(0xB573);
    const hero_t *h;
    uint16_t c = 0, n;
    uint8_t x, y, t, *p = ink;

    for (n = INK_SIZE; n; --n)
        *p++ = 0;
    furniture_in();
    p = ink;
    for (y = 0; y != ROWS; ++y, p += 7 * COLUMNS)
        for (x = 0; x != COLUMNS; ++x, ++c, ++p) {
            spot = p;
            stamp(glyphs + ORIG(0xC352)[lines_of(c, x, y) >> 2]);
            if (!(board->rooms[c] & SEEN))
                continue;
            t = board->things[c];
            if (!t)
                continue;
            if (t < T_ROCK)
                stamp(blob);
            else if (t < T_PIT)
                stamp(ORIG(ORIG16(0xC392 + 2 * (t - T_ROCK))));
            else if (t < T_CHEST)
                continue;
            else if (t == T_THRONE)
                stamp(ORIG(0xB2DB));
            else if (t == T_CHEST)
                stamp(ORIG(0xB2E3));
            else if (t >= T_FURNITURE)
                furniture(t);
        }
    for (h = heroes; h != heroes + HEROES; ++h)
        if (h->alive && h->id != me) {
            spot = ink + CELL(0, h->y) * 8 + h->x;
            stamp(blob);
        }
}

static uint8_t at_x, at_y;

/* The next pixel. 1: it is ink, and the line is not near its end. */
static uint8_t ray(uint8_t left)
{
    uint8_t bit = 128 >> (at_x & 7);
    uint8_t *p = ink + (uint16_t)at_y * COLUMNS + (at_x >> 3);

    if (*p & bit && left >= 4)
        return 1;
    *p |= bit;
    ask_ray(at_x, at_y);
    return 0;
}

/* From the hero to a cell. */
uint8_t in_sight(uint8_t x, uint8_t y)
{
    uint8_t dx, dy, n, sum = 0, way_x, way_y;

    ink_draw();
    at_x = hero->x * 8 + 4;
    at_y = hero->y * 8 + 4;
    x = x * 8 + 4;
    y = y * 8 + 4;
    way_x = at_x < x ? 1 : at_x == x ? 0 : 0xFF;
    way_y = at_y < y ? 1 : at_y == y ? 0 : 0xFF;
    dx = at_x < x ? x - at_x : at_x - x;
    dy = at_y < y ? y - at_y : at_y - y;
    /* a fault: the sum has 8 bits, so a long line can bend */
    if (dy < dx) {
        for (n = dx; n; --n) {
            sum += dy;
            if (sum >= dx) {
                sum -= dx;
                at_y += way_y;
            }
            at_x += way_x;
            if (ray(n))
                return 0;
        }
    } else {
        for (n = dy; n; --n) {
            sum += dx;
            if (sum >= dy) {
                sum -= dy;
                at_x += way_x;
            }
            at_y += way_y;
            if (ray(n))
                return 0;
        }
    }
    return 1;
}
