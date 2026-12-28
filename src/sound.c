/* Sound on two AYs: the music on the first and the sounds on the second. The
 * interrupt plays both, 50 times in a second. */
#include <stdint.h>
#include <arch/zxn.h>
#include <z80.h>
#include "game.h"
#include "tune.h"

uint8_t music_on = 1;

uint8_t ay[14], fx[14];                 /* tune.c */
uint8_t tune_song = 0xFF, tune_sound = 0xFF;

static uint8_t fast, sixth;             /* 60 Hz: every sixth frame has no sound */
static uint8_t playing;                 /* the pages are there */

void sound_start(void)
{
    ZXN_NEXTREGA(REG_PERIPHERAL_3, ZXN_READ_REG(REG_PERIPHERAL_3) | RP3_ENABLE_TURBOSOUND);
    fast = ZXN_READ_REG(REG_PERIPHERAL_1) & 4;
    playing = 1;
}

void sound_play(uint8_t n)
{
    tune_sound = n;
}

/* 1: a quest, 2: the menus. With the music off, song 0 is silence. */
void song(uint8_t n)
{
    tune_song = music_on ? n : 0;
}

static void chip(uint8_t which, const uint8_t *r)
{
    uint8_t i;

    IO_FFFD = which;
    for (i = 0; i != 11; ++i) {
        IO_FFFD = i;
        IO_BFFD = *r++;
    }
}

void sound_frame(void)
{
    uint8_t window;

    if (!playing)
        return;
    if (fast && ++sixth == 6) {
        sixth = 0;
        return;
    }
    window = ZXN_READ_REG(REG_MMU3);
    in_window(PAGE_MUSIC);
    sp_far8(tune_turn, PAGE_TUNE);
    in_window(window);
    chip(0xFF, ay);
    chip(0xFE, fx);
}
