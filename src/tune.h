/* The original's music and sounds: docs/map.md, "Sound". */
#ifndef TUNE_H
#define TUNE_H

#include <stdint.h>

#ifdef HOST
extern uint8_t music[16384];
#define SOUND(a) (music + ((uint16_t)(a) - 0xC000U))
#else
#define SOUND(a) ((const uint8_t *)((uint16_t)(a) - 0xC000U + 0x6000U))    /* its page is in MMU3 */
#endif

extern uint8_t tune_song, tune_sound;   /* what tune_turn() starts, or 0xFF */
void *tune_turn(void);          /* the same as the next four, from another bank */
void tune_start(void);          /* once */
void tune_play(uint8_t n);      /* starts song n */
void tune_off(void);
void tune_frame(void);          /* once in a fiftieth of a second */
void effect_start(uint8_t n);

/* The registers of two AYs after a frame: the music, and the sounds. */
extern uint8_t ay[14], fx[14];

#endif
