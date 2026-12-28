/* The keys of the original, its Kempston joystick, and the pointer. */
/* 110: zsdcc says that it has turned a condition round. There is nothing to correct. */
#pragma disable_warning 110
#include <stdint.h>
#include <z80.h>
#include "game.h"

uint8_t kempston, keys;
int16_t point_x = 0x80, point_y = 0x78;

#define DOWN(port, mask) (!(z80_inp(port) & (mask)))

void keys_read(void)
{
    if (kempston) {
        keys = z80_inp(0x001F) & 31;
        return;
    }
    keys = 0;
    if (DOWN(0x7FFE, 1))
        keys |= KEY_FIRE;
    if (DOWN(0xFEFE, 2))
        keys |= KEY_LEFT;
    if (DOWN(0xFEFE, 4))
        keys |= KEY_RIGHT;
    if (DOWN(0xDFFE, 2))
        keys |= KEY_UP;
    if (DOWN(0xBFFE, 4))
        keys |= KEY_DOWN;
}

void keys_wait_off(void)
{
    do {
        frame();
        keys_read();
    } while (keys);
}

void fire_wait_off(void)
{
    do {
        frame();
        keys_read();
    } while (keys & KEY_FIRE);
}

/* The original moves the pointer 4 pixels across or 2 down in a pass, and twice as
 * many after 6 passes. In frames, with the rest of the division kept. */
static uint8_t held_x, held_y;
static uint8_t part_x, part_y;

static uint8_t part(uint8_t *rest, uint8_t *held, uint8_t speed)
{
    uint8_t sum = *rest + speed;

    if (*held == 6 * PASS_FRAMES)
        sum += speed;
    else
        ++*held;
    *rest = sum % PASS_FRAMES;
    return sum / PASS_FRAMES;
}

void pointer_move(void)
{
    keys_read();
    if (keys & (KEY_RIGHT | KEY_LEFT)) {
        uint8_t n = part(&part_x, &held_x, 4);

        if (keys & KEY_RIGHT) {
            point_x += n;
            if (point_x > 0xFC)
                point_x = 0xFC;
        } else {
            point_x -= n;
            if (point_x < 0x10)
                point_x = 0x10;
        }
    } else
        held_x = part_x = 0;
    if (keys & (KEY_UP | KEY_DOWN)) {
        uint8_t n = part(&part_y, &held_y, 2);

        if (keys & KEY_UP) {
            point_y -= n;
            if (point_y < 0x0A)
                point_y = 0x0A;
        } else {
            point_y += n;
            if (point_y > 0xAE)
                point_y = 0xAE;
        }
    } else
        held_y = part_y = 0;
    sprites[0].x = point_x - 12;
    sprites[0].y = point_y + 8;
}

/* The character under the pointer, as the lists of icons count them. */
uint8_t pointer_cell_x(void)
{
    return (uint8_t)(point_x - 12) >> 3;
}

uint8_t pointer_cell_y(void)
{
    return (uint8_t)(point_y - 2) >> 3;
}
