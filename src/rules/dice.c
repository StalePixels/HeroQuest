/* The random numbers of the original: 0x9BE7. They come from the R register, and
 * the dice of one throw follow each other in a fixed time, so R for the next one
 * depends on the last. */
#include "rules.h"

#if defined(HOST) || defined(FLAT)
uint8_t r_first(void);
#else
/* R as it is now. */
static uint8_t r_first(void) __naked __preserves_regs(b,c,d,e,h,iyl,iyh)
{
__asm
    ld a,r
    ld l,a
    ret
__endasm;
}
/* In C there is no R register. */
#endif

uint8_t die_r;

static uint8_t carry, face;

/* One die, from die_r. */
static uint8_t thrown(void)
{
    uint8_t b = die_r >> 1;

    if (carry)
        b |= 128;
    /* (2 - b) mod 6, and 4 for b = 0, which counts as 256 */
    face = b ? (uint8_t)(194 - b) % 6 : 4;
    return face;
}

/* R `time` fetches after the last die was ready. */
static void again(uint8_t time)
{
#if defined(HOST) || defined(FLAT)
    (void)time;
    die_r = r_first();
    carry = 0;
#else
    uint8_t b = die_r >> 1;

    if (carry)
        b |= 128;
    die_r = (uint8_t)(die_r + time + 3 * b + (b ? (uint16_t)(b + 3) / 6 : 43)) & 127;
#endif
}

uint8_t die(void)
{
    die_r = r_first() & 127;
    carry = 0;
    return thrown();
}

uint8_t combat_die(void)
{
    return ORIG(0xAA81)[die()];
}

/* The three rows of dice for a fight are three loops in the original, with their own times. */
uint8_t skulls(uint8_t n)
{
    uint8_t e = 0, v;

    if (!n)
        return 0;
    v = combat_die();
    for (;;) {
        if (v == SKULL)
            ++e;
        if (!--n)
            return e;
        again(v == SKULL ? 21 : 20);
        carry = 0;
        v = ORIG(0xAA81)[thrown()];
    }
}

static uint8_t faces(uint8_t n, uint8_t f)
{
    uint8_t e = 0, v = combat_die();

    for (;;) {
        if (v == f)
            ++e;
        if (!--n)
            return e;
        again(v == f ? 22 : 21);
#if !defined(HOST) && !defined(FLAT)
        carry = v < f;
#endif
        v = ORIG(0xAA81)[thrown()];
    }
}

uint8_t whites(uint8_t n)
{
    return n ? faces(n, WHITE) : 0;
}

uint8_t blacks(uint8_t n)
{
    return faces(n, BLACK);
}

uint8_t move_dice(uint8_t n)
{
    uint8_t sum = 0, v = die();

    for (;;) {
        sum += v + 1;
        if (!--n)
            return sum;
        again(16);
        carry = 0;
        v = thrown();
    }
}
