/* Small tables and state of the banks. They are in main memory, where z80asm has no
 * warning for the high byte of an array. */
#include "game.h"
#include "view/view.h"

/* --- bank view --- */

uint8_t view_cells[30];
thing_t things[THINGS];
uint8_t things_n;
figure_t figures[FIGURES];
const uint8_t walk_legs[12] = { 0, 0, 1, 1, 2, 2, 1, 1, 0, 0, 1, 1 };
const int8_t walk_across[4] = { -1, 1, -1, 1 }, walk_down[4] = { 1, 1, -1, -1 };
const uint8_t tints[8][3] = {
    { 5, 5, 6 }, { 4, 5, 8 }, { 8, 5, 4 }, { 7, 5, 7 }, { 5, 8, 5 }, { 5, 7, 8 }, { 8, 7, 5 }, { 7, 7, 7 }
};
const uint8_t floors[12] = { 6, 6, 0, 5, 0, 0, 0, 0, 2, 1, 3, 4 };
uint8_t greys[64][3];

/* --- bank ui --- */

uint8_t sets[4];
const uint16_t hero_lines[3] = { 0x6BF2, 0x6C02, 0x6C0A };
const uint8_t place_groups[8] = {
    GROUP_ITEMS, GROUP_FINDS, GROUP_WEAPONS, GROUP_SPELLS, GROUP_ARMOUR, GROUP_SPELLS, GROUP_WEAPONS, GROUP_TOOLKIT
};

uint8_t thing_use(void)
{
    return (uint8_t)(uint16_t)FAR(use_thing, BANK_RULES);
}
