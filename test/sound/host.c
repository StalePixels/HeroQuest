/* src/tune.c on this computer, for sound.py: the registers of each frame. */
#include <stdio.h>
#include <stdlib.h>
#include "../../src/tune.h"

uint8_t music[16384];

int main(int argc, char **argv)
{
    FILE *f = fopen(argv[1], "rb");
    int song = atoi(argv[2]), sound = atoi(argv[3]), frames = atoi(argv[4]), i;

    if (argc != 5 || !f || fread(music, 1, 16382, f) != 16382)
        return 1;
    tune_start();
    tune_play(song);
    for (i = 0; i != frames; ++i) {
        if (sound >= 0 && i % 100 == 2)
            effect_start((sound + i / 100) % 9);
        tune_frame();
        fwrite(ay, 1, 11, stdout);
        fwrite(fx, 1, 11, stdout);
    }
    return 0;
}
