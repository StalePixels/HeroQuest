/* The start, the clock, and the course of the game. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "irq/irq.h"
#include "game.h"

volatile uint8_t ticks;
uint8_t arg[6];
uint16_t late;
uint8_t waits;
volatile uint8_t quiet;                 /* 1: the interrupt only counts */
char file_name[12];                     /* files.c */
hero_t card_hero;

static uint8_t vectors[32 + 31];

static void frame_interrupt(void)
{
    ++ticks;
    if (!quiet)
        sound_frame();
}

/* Waits for the next frame. At 60 Hz every sixth one does not count, so all that
 * is counted in frames has the original's speed. */
void frame(void)
{
    static uint8_t last, fast = 0xFF, sixth;
    uint8_t n = ticks;

    if (fast == 0xFF)
        fast = ZXN_READ_REG(REG_PERIPHERAL_1) & 4;
    if (n != last)
        ++late;
    while (n == ticks)
        intrinsic_halt();
    if (fast && ++sixth == 6) {
        sixth = 0;
        n = ticks;
        while (n == ticks)
            intrinsic_halt();
    }
    last = ticks;
    sprites_send();
}

void frames(uint8_t n)
{
    while (n--)
        frame();
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    FAR(files_start, BANK_UI);
    sound_start();
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & ~31), frame_interrupt);
    FAR(view_start, BANK_VIEW);
    for (;;) {
        song(2);
        FAR(menus, BANK_UI);
        FAR(quest_play, BANK_UI);
    }
}
