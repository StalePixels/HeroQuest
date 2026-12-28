/* The rules, for bank ui. They are in another bank. */
#ifndef UI_FAR_H
#define UI_FAR_H

#include "../game.h"

#define RULE(f)       FAR(f, BANK_RULES)
#define RULE_IS(f)    ((uint8_t)(uint16_t)RULE(f))
#define RULE_U8(f, n) FAR_U8(f, n, BANK_RULES)

#define turn_begin(n)    RULE_U8(turn_begin, n)
#define turn_dice()      RULE(turn_dice)
#define turn_end()       RULE(turn_end)
#define quest_goes_on()  RULE_IS(quest_goes_on)
#define step(way)        RULE_U8(step, way)
#define trap_springs()   RULE(trap_springs)
#define room_event()     RULE(room_event)
#define doors_open()     RULE(doors_open)
#define search_begin()   RULE_IS(search_begin)
#define search_traps()   RULE(search_traps)
#define search_treasure() RULE(search_treasure)
#define attack_begin()   RULE_IS(attack_begin)
#define attack_undo()    RULE(attack_undo)
#define attack()         RULE_IS(attack)
#define spell_targets()  RULE_IS(spell_targets)
#define morcar()         RULE(morcar)
#define quest_begin()    RULE(quest_begin)
#define hero_new(n)      RULE_U8(hero_new, n)
#define walk_to_target() RULE(walk_to_target)
#define cast_at()        RULE(cast_at)

#endif
