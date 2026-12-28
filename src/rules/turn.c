/* The turn of a hero, and how it ends: the dice for the movement, death, and the stairs. */
#include "rules.h"

/* 0: that one has no turn. */
uint8_t turn_begin(uint8_t n)
{
    uint8_t d;

    me = n;
    hero = heroes + n;
    if (!hero->alive)
        return 0;
    once = 0;
    walk = 0;
    last_door = 0;
    dice = 0;
    ask_points();
    if (hero->flags & H_TEMPEST) {
        hero->flags &= ~H_TEMPEST;
        if (hero->flags & H_ASLEEP) {
            if (die() != 5) {
                ask_box_on(0xB010);
                return 0;
            }
            hero->flags &= ~H_ASLEEP;
        }
        ask_box_on(0xAFB9);
        return 0;
    }
    if (hero->flags & H_ASLEEP) {
        if (die() != 5) {
            ask_box_on(0xAFF0);
            return 0;
        }
        hero->flags &= ~H_ASLEEP;
    }
    view_begin();
    over = 0;
    acts = 0;
    d = 1;
    if (!(hero->armour_on & A_ARMOUR) && !(hero->armour & A_MAGNUS) && n != RAGNAR)
        d = 2;
    if (hero->items_on & I_SPEED) {
        hero->items_on &= ~I_SPEED;
        hero->items &= ~I_SPEED;
        d += d;
    }
    if (hero->flags & H_SWIFT) {
        hero->flags &= ~H_SWIFT;
        d += d;
        if (d == 8)
            d = 6;
    }
    dice = d;
    return 1;
}

void turn_dice(void)
{
    moves = move_dice(dice);
    ask_moves();
}

/* The hero has no more to do. */
void turn_end(void)
{
    hero->flags &= ~H_PASSES;
    if (hero->flags & H_PASSES_NEXT)
        hero->flags = (hero->flags | H_PASSES) & ~H_PASSES_NEXT;
    ask_sound(6);
    over = 1;
}

uint8_t quest_goes_on(void)
{
    return gone != 15 || (quest == 1 && heroes[RAGNAR].alive);
}

static void leaves(uint8_t n)
{
    if (n < 4) {
        gone |= 1 << n;
        sprung |= 1 << n;
    }
}

void hero_dies(uint8_t n)
{
    heroes[n].body = 0;
    heroes[n].alive = 0;
    leaves(n);
    ask_dead(n);
    if (n == me)
        over = 1;
}

/* --- the stairs ------------------------------------------------------------------ */

static void reward(uint16_t n, uint16_t box)
{
    gold(n);
    ask_gold();
    ask_box_on(box);
}

/* Sir Ragnar is out. */
static void rescued(void)
{
    uint8_t i, n = 0;
    uint16_t share;

    if (me != RAGNAR)
        return;
    if (!ask_yes(0xB13E, 0xB172)) {
        heroes[finder].gold += 200;
        return;
    }
    for (i = 0; i != 4; ++i)
        if (heroes[i].alive || alive_before[i])
            ++n;
    share = lore[LORE_SHARES + 2 * n] | (uint16_t)lore[LORE_SHARES + 2 * n + 1] << 8;
    for (i = 0; i != 4; ++i)
        if (heroes[i].alive || alive_before[i])
            heroes[i].gold += share;
}

static void magnus(void)
{
    if (!(hero->armour & A_MAGNUS))
        return;
    if (ask_yes(0xB0C5, 0xB0F3))
        reward(200, 0xBF69);
    else
        reward(200, 0xBF37);
    if (hoard == 3 || !ask_yes(0xB100, 0xB131))
        return;
    /* back into the mine. A fault: the quest counts the hero as out of it from now on */
    alive_before[me] = 0;
    hero->alive = 0xFF;
    over = 0;
    hero->x = 3;
    hero->y = 11;
    hero->armour &= ~A_MAGNUS;
    ask_room();
}

void hero_out(void)
{
    ask_sound(7);
    walk = 0;
    leaves(me);
    if (me < 4)
        alive_before[me] = 0xFF;
    hero->alive = 0;
    over = 1;
    ask_box(0xBBEE);
    switch (quest) {
    case 0:
        if (first_out++)
            break;
        reward(100, 0xBC12);
        break;
    case 1:
        rescued();
        break;
    case 3:
        magnus();
        break;
    case 6:
        reward(100, 0xBC12);
        break;
    case 9:
        if (gone == 15)
            ask_box_on(0xBC3C);
    }
}
