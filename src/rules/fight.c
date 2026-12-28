/* Attacks: of a hero on a monster, and of a monster on a hero. */
#include "rules.h"


uint8_t kind_of_attack;
static uint8_t acts_before, moves_before;

#define ACROSS 0x80                     /* bits of a weapon */
#define THROWN 0x20
#define FAR_OFF 0x50

/* An attack is an act: it ends the movement when the hero has moved. */
uint8_t attack_begin(void)
{
    if (me == RAGNAR || hero->armour & A_HOARD)
        return 0;
    moves_before = moves;
    acts_before = acts;
    if (acts & ACT_DONE)
        return 0;
    if (acts & ACT_MOVED) {
        acts |= ACT_STOP;
        moves = 0;
    }
    acts |= ACT_DONE;
    ask_sound(6);
    return 1;
}

void attack_undo(void)
{
    acts = acts_before;
    moves = moves_before;
}

/* The dice of what the hero attacks with. */
static void weapon_dice(void)
{
    const uint8_t *w = ORIG(0xAA8D);
    uint8_t bits = hero->weapon_on;

    attack_dice = hero->attack;
    if (bits & 127) {
        for (; !(bits & 1); bits >>= 1)
            --w;
        kind_of_attack = *w;
        attack_dice = (kind_of_attack & 3) + 1;
    } else if (hero->finds_on & F_BANE) {
        kind_of_attack = 0;
        attack_dice = 2;
    } else if (hero->finds_on & F_BLADE) {
        kind_of_attack = 0;
        attack_dice = foe->picture >= 4 && foe->picture <= 6 ? 4 : 3;
    }
}

/* A hand axe and a spear do not come back. */
static void thrown(void)
{
    if (!(kind_of_attack & THROWN))
        return;
    hero->weapons ^= hero->weapon_on;
    hero->weapon_on = 0;
}

/* Can the hero hit the foe from here? */
static uint8_t reach(void)
{
    const uint8_t *way = lore + LORE_BESIDE + 2;
    uint8_t i, beside = 0;

    if (!in_sight(foe->x, foe->y)) {
        thrown();
        return HIT_HIDDEN;
    }
    for (i = 0; i != 8; ++i, way += 2)
        if ((uint8_t)(hero->x + way[0]) == foe->x && (uint8_t)(hero->y + way[1]) == foe->y) {
            beside = i < 4 ? 2 : 4;
            break;
        }
    if (beside == 2 || (beside == 4 && kind_of_attack & ACROSS))
        return hero->weapon_on & W_CROSSBOW ? HIT_CLOSE : HIT_YES;
    if (!(kind_of_attack & FAR_OFF))
        return HIT_FAR;
    thrown();
    return HIT_YES;
}

static void hero_attack_dice(void)
{
    if (((foe->kind + 1) & 0xFE) == 12 && !(hero->finds_on & F_BLADE)) {
        attack_dice = 0;                /* only the spirit blade harms a Witch Lord */
        return;
    }
    if (hero->items_on & I_STRENGTH) {
        attack_dice += 2;
        hero->items_on &= ~I_STRENGTH;
        hero->items &= ~I_STRENGTH;
    }
    if (hero->flags & H_COURAGE) {
        hero->flags &= ~H_COURAGE;
        attack_dice += 2;
    }
}

/* Orc's Bane strikes an orc again, once in a turn. */
static uint8_t bane_again(void)
{
    if (!(hero->finds_on & F_BANE) || once & 1)
        return 0;
    once |= 1;
    return 1;
}

uint8_t attack(void)
{
    uint8_t r;

    ask_sound(2);
    weapon_dice();
    r = reach();
    if (!(foe->flags & M_ACTS)) {
        ask_result(0xB96E);
        return 0;
    }
    if (r == HIT_FAR) {
        ask_result(0xB985);
        return 0;
    }
    if (r == HIT_CLOSE) {
        ask_result(0xB9A8);
        return 0;
    }
    if (r == HIT_HIDDEN) {
        ask_result(0xB951);
        return 0;
    }
    hero_attack_dice();
    defend_dice = ORIG(0xAA92)[5 * foe->kind + 2];
    swords = skulls(attack_dice);
    shields = blacks(defend_dice);
    ask_fight(0);
    if (swords > shields)
        monster_dies(foe);
    ask_fight_again();
    if (hero->items_on & I_BREW) {
        hero->items_on &= ~I_BREW;
        hero->items &= ~I_BREW;
        return ask_again();
    }
    if (foe->picture == 1 && bane_again())
        return ask_again();
    ask_wait(150);
    return 0;
}

/* --- a monster attacks ------------------------------------------------------------ */

static void hero_defend_dice(void)
{
    uint8_t d = 0;

    if (!(hero->armour & A_HOARD)) {
        d = hero->defend;
        if (hero->finds_on & F_BORIN || hero->armour_on & A_ARMOUR)
            d = 4;
        else if (hero->armour_on & A_CHAIN)
            d = 3;
        if (hero->armour_on & A_SHIELD)
            ++d;
        if (hero->armour_on & A_HELMET)
            ++d;
        if (hero->items_on & I_RESIL) {
            d += 2;
            hero->items_on &= ~I_RESIL;
            hero->items &= ~I_RESIL;
        }
        if (hero->flags & H_ROCKSKIN) {
            hero->flags &= ~H_ROCKSKIN;
            d += 2;
        }
    }
    defend_dice = d;
}

void attacked(monster_t *m, hero_t *h)
{
    hero_t *was = hero;
    uint8_t was_me = me;

    foe = m;
    hero = h;
    hero_defend_dice();
    attack_dice = ORIG(0xAA92)[5 * m->kind + 1];
    shields = whites(defend_dice);
    swords = skulls(attack_dice);
    me = h->id;
    ask_fight(1);
    me = was_me;
    if (swords > shields) {
        uint8_t n = swords - shields;

        if (h->body <= n)
            hero_dies(h->id);
        else
            h->body -= n;
    }
    hero = was;
}
