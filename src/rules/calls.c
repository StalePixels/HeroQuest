/* Calls from another bank with more than one argument. */
#include "../game.h"

void walk_to_target(void)
{
    walk_to(arg[0], arg[1]);
}

uint8_t use_thing(void)
{
    return use(arg[0], arg[1]);
}

void cast_at(void)
{
    cast(arg[0], arg[1] | (uint16_t)arg[2] << 8);
}
