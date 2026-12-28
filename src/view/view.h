/* Bank view, inside. */
#ifndef VIEW_H
#define VIEW_H

#include "../game.h"

/* Pictures of a group in the order of the tables, from the first one. */
#define PIC_PIECE(n)     (PIC_PIECES_TABLE1 + (n))
#define PIC_FURNITURE(n) (PIC_FURNITURE_TABLE1 + (n))

/* The original's colour of a room to the indexes of its set. */
void room_colours(uint8_t colour);
void figures_clear(void);
void pointer_build(void);

/* A thing of the room that can be in front of a figure. */
typedef struct {
    uint8_t depth;
    int16_t x, y;
    uint16_t picture;
} thing_t;
#define THINGS 24
extern thing_t things[THINGS];
extern uint8_t things_n;

typedef struct {
    uint8_t used, depth;
    int16_t x, y;
    uint8_t picture;                    /* its number in the original's table */
    uint8_t hero;                       /* 0xFF: a monster */
} figure_t;
#define FIGURES 10
extern figure_t figures[FIGURES];

/* A step of a figure: its legs in 12 passes, and which way it goes for south, east, west and north. */
extern const uint8_t walk_legs[12];
extern const int8_t walk_across[4], walk_down[4];

extern const uint8_t floors[12];        /* the floor cell of a thing value from 0x30 to 0x3B: the order of the pictures */
extern const uint8_t tints[8][3];       /* room.c */
extern uint8_t greys[64][3];

/* From -16 to 239: the original has -8 as 0xF8. */
#define VIEW_X(i) ((int16_t)(uint8_t)(ORIG(0xC40C)[2 * (i) + 1] + 16) - 16)
#define VIEW_Y(i) (ORIG(0xC40C)[2 * (i)])

#endif
