/* A fight: who fights, the dice, and a scene of how it ends. */
#include "view.h"

static uint8_t attacks;                 /* 1: the monster */

/* The scene for each hero that is hurt, and for each monster that dies. */
static const uint16_t hurt[5] = {
    PIC_SCENE_BARBARIAN, PIC_SCENE_DWARF, PIC_SCENE_ELF, PIC_SCENE7_WIZARD, PIC_SCENE_ELF
};
static const uint16_t dead[13] = {
    PIC_SCENE_GOBLIN, PIC_SCENE_GOBLIN, PIC_SCENE8_FIMIR, PIC_SCENE7_WARRIOR, PIC_SCENE8_SKELETON, PIC_SCENE_DEAD, PIC_SCENE_DEAD,
    PIC_SCENE_GOBLIN, PIC_SCENE_GOBLIN, PIC_SCENE_GOBLIN, PIC_SCENE8_SKELETON, PIC_SCENE8_SKELETON, PIC_SCENE8_SKELETON
};

static void portrait(uint8_t n, uint8_t x)
{
    uint8_t h = ORIG(0xC233)[4 * n];

    picture(PIC_FIGURES_FRAME00 + (n < 8 ? n : n < 16 ? 7 : n - 8), x, 136 - h);
}

/* The points and the dice: the script at 0xB1EE has a place for each number. */
static void numbers(void)
{
    uint8_t *left = ORIG(0xB220), *right = ORIG(0xB22F), i;
    uint8_t mine = attacks ? shields : swords, its = attacks ? swords : shields;

    *ORIG(0xB1F9) = hero->body + 0x30;
    *ORIG(0xB204) = hero->mind + 0x30;
    *ORIG(0xB20F) = (foe->points >> 4) + 0x30;
    *ORIG(0xB21A) = (foe->points & 15) + 0x30;
    for (i = 0; i != 10; ++i) {
        left[i] = i < mine ? (attacks ? 0x71 : 0x70) : 0x5F;
        right[i] = i < its ? (attacks ? 0x70 : 0x71) : 0x5F;
    }
    text(0xB1EE);
}

void *fight_draw(void)
{
    uint16_t name = ORIG16(0xB5B8 + 2 * foe->picture);
    uint8_t i;

    attacks = arg[0];
    figures_hide();
    screen_draw_hidden();
    screen_clear();
    text(0xAA8E);
    text_turned(script_of(*(uint16_t *)script_of(0xA47C + 2 * me)));
    portrait(lore[LORE_FACES + me], 48);
    portrait(foe->picture, 184);
    /* its name goes into the banner at 0xB23A */
    for (i = 0; i != 9; ++i)
        ORIG(0xB240)[i] = ORIG(name)[i];
    text_turned(ORIG(0xB23A));
    numbers();
    if (swords > shields) {
        picture(attacks ? hurt[me] : dead[foe->picture], 64, 16);
        text(attacks ? 0xB8E8 : 0xB91F);
    } else {
        picture(PIC_SCENE_SHIELD, 64, 16);
        text(attacks ? 0xB902 : 0xB939);
    }
    screen_show();
    return 0;
}
