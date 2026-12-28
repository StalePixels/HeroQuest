/* What the rules ask for: src/rules/rules.h. */
#include "game.h"

static uint8_t stale;                   /* the room must be drawn again */

static void room_now(void)
{
    if (stale) {
        view_begin();
        FAR(room_draw, BANK_VIEW);
        stale = 0;
    }
}

void ask_room(void)
{
    stale = 1;
}

/* The play loop calls it once in a pass. */
void room_fresh(void)
{
    room_now();
}

void ask_room_now(void)
{
    stale = 1;
    room_now();
}

void ask_wait(uint8_t n)
{
    frames(n);
}

/* A box over what is there. */
void ask_box_on(uint16_t box)
{
    text_box(box);
    frames(200);
    stale = 1;
}

void ask_box(uint16_t box)
{
    stale = 1;
    room_now();
    ask_box_on(box);
}

uint8_t ask_yes(uint16_t box, uint16_t icons)
{
    text_box(box);
    stale = 1;
    arg[0] = (uint8_t)icons;
    arg[1] = (uint8_t)(icons >> 8);
    return (uint8_t)(uint16_t)FAR(ui_box_yes, BANK_UI);
}

uint8_t ask_again(void)
{
    return ask_yes(0xB08A, 0xB0B8);
}

void ask_line(uint16_t a)
{
    text(a);
}

void ask_line_wait(uint16_t a)
{
    text(a);
    frames(150);
}

void ask_line_long(uint16_t a)
{
    text(a);
    frames(200);
}

void ask_sound(uint8_t n)
{
    sound_play(n);
}

void ask_moves(void)
{
    FAR(panel_moves, BANK_VIEW);
}

void ask_points(void)
{
    FAR(panel_draw, BANK_VIEW);
}

void ask_gold(void)
{
    FAR(panel_draw, BANK_VIEW);
}

void ask_ray(uint8_t x, uint8_t y)
{
    arg[0] = x;
    arg[1] = y;
    FAR(plan_ray, BANK_VIEW);
}

void ask_plan(void)
{
    FAR(plan_open, BANK_VIEW);
}

void ask_plan_again(void)
{
    FAR(plan_again, BANK_VIEW);
    frames(6);
}

void ask_fight(uint8_t by)
{
    arg[0] = by;
    FAR(fight_draw, BANK_VIEW);
    sound_play(swords > shields ? 3 : 2);
    frames(150);
}

void ask_fight_again(void)
{
}

void ask_dead(uint8_t n)
{
    FAR(figures_hide, BANK_VIEW);
    screen_clear();
    text(ORIG16(0xBB72 + 2 * n));
    frames(200);
    stale = 1;
}

/* Why nothing came of an attack. */
void ask_result(uint16_t a)
{
    FAR(figures_hide, BANK_VIEW);
    screen_clear();
    text(a);
    frames(150);
}
