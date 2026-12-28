/* A player for the original's own format. Its songs, instruments, tables and
 * sounds are in the player's file: docs/map.md, "Sound". */
#include "tune.h"

#define WORD(p) ((uint16_t)((p)[0] | (uint16_t)(p)[1] << 8))

#ifdef HOST
uint8_t ay[14], fx[14];
uint8_t tune_song, tune_sound;
#endif

/* The mixer has a bit for the tone and one for the noise of each channel. 1: off. */
static uint8_t mixer, effects_mixer = 0x3F;
static uint8_t stopped = 0xFF, speed = 6, count;

typedef struct {
    uint16_t list, list_at;             /* of patterns */
    uint16_t at;                        /* in the pattern */
    uint16_t stack[8];                  /* loops and calls: the last one first */
    uint8_t depth;
    uint8_t length, left, up;           /* of a note; transpose */
    uint8_t loudest;
    uint8_t note, tone_on, noise_on, click;
    uint16_t pitch, noise, loud;        /* the lists of the instrument, from the start */
    uint16_t pitch_at, noise_at, loud_at;
    uint16_t period, out;               /* of the tone, and with the vibrato */
    uint8_t slides, slide_wait, slide_down;
    uint16_t slide_step, slide_to;
    uint8_t wobble, wobbles, wobble_wait, wobble_left, wobble_big, wobble_size, wobble_time, wobble_count, wobble_side;
    uint8_t click_time, click_left, click_noise;
    uint8_t noise_index, noise_out, loud_time, volume;
} voice_t;
static voice_t voices[3];

typedef struct {
    uint8_t on, life;
    uint16_t pitch, noise, loud, pitch_at, noise_at, loud_at;
    uint8_t pitch_wait, noise_wait, loud_wait;
    int8_t slide;                       /* each value is a step of the period */
    int8_t way, noise_slide, noise_way;
    uint8_t note, noise_index, noise_out, volume;
    uint16_t period;
} effect_t;
/* The original has three of them, and uses only the last. It starts with a 1 in each
 * field, and what a sound does not set comes from the one before. */
static effect_t effect;


static uint16_t note_period(uint8_t n)
{
    return WORD(SOUND(0xDC08) + 2 * n);
}

/* --- songs -------------------------------------------------------------------------- */

void tune_off(void)
{
    stopped = 0xFF;
    mixer = 0x3F;
    ay[7] = mixer;
    ay[8] = ay[9] = ay[10] = 0;
}

void tune_start(void)
{
    effect.slide = effect.noise_slide = 1;
    effect.noise_wait = effect.note = effect.noise_index = effect.noise_out = effect.volume = 1;
    fx[7] = 0x3F;
}

void tune_play(uint8_t n)
{
    const uint8_t *s = SOUND(WORD(SOUND(WORD(SOUND(0xC000))) + 2 * n));
    voice_t *v;
    uint8_t i, *p;

    for (i = 0, v = voices; i != 3; ++i, ++v, s += 2) {
        uint8_t k;

        for (p = (uint8_t *)v, k = sizeof(voice_t); k; --k)
            *p++ = 0;
        v->list = WORD(s);
        v->at = WORD(SOUND(v->list));
        v->list_at = v->list + 2;
        v->loudest = 15;
    }
    count = 0;
    stopped = 0;
    mixer = 0x3F;
    ay[7] = 0x3F;
    ay[8] = ay[9] = ay[10] = 0;
}

static void push(voice_t *v, uint16_t w)
{
    if (v->depth < 8)
        v->stack[v->depth++] = w;
}

static void instrument(voice_t *v, uint8_t n, uint8_t c)
{
    const uint8_t *p = SOUND(WORD(SOUND(WORD(SOUND(0xC004)) + 2 * n)));

    v->click = 0;
    if (!(p[6] | p[7]) && p[0] | p[1]) {
        v->click = 1;
        v->click_time = v->click_left = p[0];
        v->click_noise = v->noise_out = SOUND(0xDCC8)[p[1]];
        mixer &= ~(8 << c);
    }
    v->wobble = (p[2] | p[3]) != 0;
    if (v->wobble) {
        v->wobbles |= 1;
        v->wobble_time = v->wobble_count = p[2] & 15;
        v->wobble_big = p[2] >> 4;
        v->wobble_wait = v->wobble_left = p[3];
        v->wobble_side = 0;
    }
    v->tone_on = (p[4] | p[5]) != 0;
    if (v->tone_on) {
        v->pitch = v->pitch_at = WORD(p + 4);
        mixer &= ~(1 << c);
    } else
        mixer |= 1 << c;
    v->noise_on = (p[6] | p[7]) != 0;
    if (v->noise_on) {
        v->noise = v->noise_at = WORD(p + 6);
        mixer &= ~(8 << c);
    } else if (!v->click)
        mixer |= 8 << c;
    v->loud = v->loud_at = WORD(p + 8);
    if (!v->loud)
        v->volume = 0;
}

/* From the note a to b, n frames after its start. */
static uint8_t slide(voice_t *v, const uint8_t *p)
{
    uint8_t wait = p[0] & 15;
    uint16_t from, to, time, size;
    uint8_t steep = 16 - (p[0] >> 4);

    v->slides = 1;
    v->slide_wait = wait * speed;
    time = (uint16_t)(uint8_t)(v->length - wait) * speed;
    from = note_period(p[2] + v->up);
    to = note_period(p[1] + v->up);
    v->slide_to = to;
    v->slide_down = from > to;
    size = from > to ? from - to : to - from;
    if (!size)
        size = 1;
    size = time ? size / time : 0xFFFF;
    if (!size)
        size = 1;
    size *= steep;
    v->slide_step = v->slide_down ? (uint16_t)-size : size;
    return p[2];
}

static void note_start(voice_t *v, uint8_t n)
{
    uint8_t s;
    uint16_t size;

    v->loud_time = 0;
    v->note = n + v->up;
    v->period = v->out = note_period(v->note);
    if (v->noise_on) {
        v->noise_index = v->note;
        v->noise_out = SOUND(0xDCC8)[v->note];
    }
    v->left = v->length;
    if (!v->wobble)
        return;
    v->wobble_side = 0;
    /* a high note wobbles less, a low one more */
    s = v->note < 60 ? SOUND(0xDD28)[v->note] : 0x42;
    size = v->wobble_big;
    if (s & 15) {
        if (s & 0x80)
            size = size < (s & 15) ? size : (s & 15);
        else if (s & 0x40)
            size >>= s & 15;
        else
            size <<= s & 15;
    }
    v->wobble_size = (uint8_t)size;
}

/* The next note of a channel. */
static void voice_note(voice_t *v, uint8_t c)
{
    const uint8_t *p;
    uint8_t b;
    uint16_t w;

    v->loud_at = v->loud;
    v->pitch_at = v->pitch;
    v->noise_at = v->noise;
    v->wobble_left = v->wobble_wait;
    v->wobbles = v->wobble;
    v->click_left = v->click_time;
    if (v->click) {
        mixer &= ~(8 << c);
        v->noise_out = v->click_noise;
    }
    v->slides = 0;
    v->noise_index = 0;
    p = SOUND(v->at);
    for (;;) {
        b = *p++;
        if (b < 0x60)
            break;
        if (b == 0xFF) {
            if (v->depth) {
                p = SOUND(v->stack[--v->depth]);
                continue;
            }
            w = WORD(SOUND(v->list_at));
            if (w == 0xFFFF) {
                stopped = 0xFF;
                return;
            }
            v->list_at += 2;
            if (!w) {
                w = WORD(SOUND(v->list));
                v->list_at = v->list + 2;
            }
            p = SOUND(w);
        } else if (b == 0x65)
            continue;
        else if (b > 0x65) {
            if (b < 0xC0)
                v->length = b - 0x7F;
            else if (b < 0xE0)
                instrument(v, b - 0xC0, c);
            else if (b == 0xE0) {
                b = slide(v, p);
                p += 3;
                break;
            } else if (b < 0xF0)
                v->loudest = b - 0xE0;
            else
                speed = b - 0xEF;
        } else if (b == 0x64)
            v->up = *p++;
        else if (b == 0x63)
            p = SOUND(WORD(p));
        else if (b == 0x62) {
            w = WORD(p);
            push(v, (uint16_t)(p + 2 - SOUND(0xC000)) + 0xC000);
            p = SOUND(w);
        } else if (b == 0x61) {
            b = *p++;
            push(v, (uint16_t)(p - SOUND(0xC000)) + 0xC000);
            push(v, b);
        } else if (v->depth > 1) {              /* 0x60: the end of a loop */
            if ((int8_t)--v->stack[v->depth - 1] > 0)
                p = SOUND(v->stack[v->depth - 2]);
            else
                v->depth -= 2;
        }
    }
    v->at = (uint16_t)(p - SOUND(0xC000)) + 0xC000;
    note_start(v, b);
}

/* What the instrument does in each frame. */
static void voice_frame(voice_t *v, uint8_t c)
{
    const uint8_t *p;
    uint8_t b;
    uint16_t w;

    if (v->click) {
        if (!v->click_left)
            mixer |= 8 << c;
        --v->click_left;
    }
    if (v->tone_on) {
        p = SOUND(v->pitch_at);
        while ((b = *p++) == 0x81)
            p = SOUND(v->pitch + *p);
        if (b != 0x80) {
            v->pitch_at = (uint16_t)(p - SOUND(0xC000)) + 0xC000;
            v->note += b;
            v->period = v->out = note_period(v->note);
        }
    }
    if (v->noise_on) {
        p = SOUND(v->noise_at);
        while ((b = *p++) == 0x81)
            p = SOUND(v->noise + *p);
        if (b != 0x80) {
            v->noise_at = (uint16_t)(p - SOUND(0xC000)) + 0xC000;
            v->noise_index += b;
            v->noise_out = SOUND(0xDCC8)[v->noise_index];
        }
    }
    if (v->wobbles & 2) {
        if (v->wobble_count)
            --v->wobble_count;
        else {
            v->wobble_side ^= v->wobble_size;
            w = v->period;
            v->out = w - v->wobble_side;
            v->wobble_count = v->wobble_time;
        }
    }
    if (!v->loud)
        return;
    if (v->loud_time) {
        --v->loud_time;
        return;
    }
    p = SOUND(v->loud_at);
    b = p[0];
    if (b == 0xFF)
        return;
    v->loud_time = b;
    v->volume = p[1] < v->loudest ? p[1] : v->loudest;
    v->loud_at += 2;
}

static void voice_slide(voice_t *v)
{
    uint16_t w;

    if (v->wobbles & 1) {
        if (v->wobble_left)
            --v->wobble_left;
        else
            v->wobbles = (v->wobbles & ~1) | 2;
    }
    if (!v->slides)
        return;
    if (v->slide_wait) {
        --v->slide_wait;
        return;
    }
    w = v->period + v->slide_step;
    if (v->slide_down ? w < v->slide_to || w > v->period : w >= v->slide_to)
        w = v->slide_to;
    v->period = v->out = w;
}

/* --- sounds ----------------------------------------------------------------------------
 *
 * The original plays them on the third channel, and only when the music is off.
 * Here they have an AY of their own. */

#define TONE_OFF()  (effects_mixer |= 4)
#define TONE_ON()   (effects_mixer &= ~4)
#define NOISE_OFF() (effects_mixer |= 0x20)
#define NOISE_ON()  (effects_mixer &= ~0x20)
#define PLACE(p)    ((uint16_t)((p) - SOUND(0xC000)) + 0xC000U)

void effect_start(uint8_t n)
{
    const uint8_t *p = SOUND(WORD(SOUND(WORD(SOUND(0xC002)) + 2 * n)));
    effect_t *e = &effect;

    e->on = 1;
    e->life = p[2];
    e->pitch = e->pitch_at = WORD(p + 4);
    e->noise = e->noise_at = WORD(p + 6);
    e->loud = e->loud_at = WORD(p + 8);
    e->pitch_wait = e->loud_wait = 0;
    e->way = e->noise_way = 0;          /* the slides stay as the last sound left them */
    if (e->pitch)
        TONE_ON();
    else
        TONE_OFF();
    if (e->noise)
        NOISE_ON();
    else
        NOISE_OFF();
}

static void effect_note(effect_t *e, uint8_t n)
{
    e->note = n;
    e->period = note_period(n);
}

static void effect_pitch(effect_t *e)
{
    const uint8_t *p = SOUND(e->pitch_at);
    uint8_t b;

    if (!e->pitch)
        return;
    if (e->pitch_wait) {
        --e->pitch_wait;
        return;
    }
    for (;;) {
        b = *p++;
        if (b < 0x80) {
            if (e->slide)
                e->period = e->slide < 0 ? e->period + b : e->period - b;
            else
                effect_note(e, e->way < 0 ? e->note - b : e->note + b);
            break;
        }
        if (b == 0x80) {
            effect_note(e, *p++);
            break;
        }
        if (b == 0x85) {
            e->pitch_wait = *p;
            e->pitch_at = PLACE(p + 1);
            return;
        }
        if (b < 0x85) {
            e->slide = b == 0x83 ? 1 : b == 0x84 ? -1 : 0;
            e->way = b == 0x81 ? 1 : b == 0x82 ? -1 : 0;
        } else if (b == 0xFD)
            p = SOUND(e->pitch + *p);
        else if (b >= 0xFE) {
            if (b == 0xFE)
                e->life = 0;
            e->pitch = 0;
            TONE_OFF();
            return;
        } else if (b == 0xD0)
            NOISE_OFF();
        else if (b == 0xD1)
            TONE_ON();
    }
    e->pitch_at = PLACE(p);
    fx[4] = (uint8_t)e->period;
    fx[5] = (uint8_t)(e->period >> 8);
}

static void effect_noise(effect_t *e)
{
    const uint8_t *p;
    uint8_t b;

    if (!e->noise)
        return;
    if (e->noise_wait) {
        --e->noise_wait;
        return;
    }
    for (;;) {
        p = SOUND(e->noise_at);
        b = *p++;
        /* a fault: the high half of the new place goes where the low half belongs */
        e->noise_at = (e->noise_at & 0xFF00) | (uint8_t)(PLACE(p) >> 8);
        if (b < 0x80) {
            if (e->noise_slide)
                e->noise_out += e->noise_slide < 0 ? b : (uint8_t)-b;
            else {
                e->noise_index += e->noise_way < 0 ? (uint8_t)-b : b;
                e->noise_out = SOUND(0xDCC8)[e->noise_index];
            }
            break;
        }
        if (b == 0x80) {
            e->noise_index = *p;
            e->noise_out = SOUND(0xDCC8)[e->noise_index];
            e->noise_at = PLACE(p + 1);
            break;
        }
        if (b == 0x81 || b == 0x82) {
            e->noise_slide = 0;
            e->noise_way = b == 0x81 ? 1 : -1;
        } else if (b == 0x83) {
            e->noise_way = 0;
            e->slide = 1;               /* a fault: this is the slide of the tone */
        } else if (b == 0x84) {
            e->noise_way = 0;
            e->noise_slide = -1;
        } else if (b == 0x85) {
            e->noise_wait = *p;
            e->noise_at = PLACE(p + 1);
            return;
        } else if (b == 0xFD)
            e->noise_at = e->noise + *p;
        else if (b >= 0xFE) {
            if (b == 0xFE)
                e->life = 0;
            e->noise = 0;
            NOISE_OFF();
            return;
        } else if (b == 0xD0)
            NOISE_OFF();
        else if (b == 0xD1)
            NOISE_ON();
    }
    fx[6] = e->noise_out;
}

static void effect_frame(void)
{
    effect_t *e = &effect;
    const uint8_t *p;

    if (!e->on)
        return;
    if (!--e->life) {
        e->on = 0;
        effects_mixer |= 0x24;
        fx[7] = effects_mixer;
        fx[10] = 0;
        return;
    }
    effect_pitch(e);
    effect_noise(e);
    fx[7] = effects_mixer;
    if (!e->loud)
        return;
    if (e->loud_wait)
        --e->loud_wait;
    else {
        p = SOUND(e->loud_at);
        if (*p == 0xFF)
            return;
        e->loud_wait = p[0];
        e->volume = p[1];
        e->loud_at += 2;
    }
    fx[10] = e->volume;
}

/* --- a frame -------------------------------------------------------------------------------- */

void tune_frame(void)
{
    voice_t *v;
    uint8_t c;

    effect_frame();
    if (stopped)
        return;
    if (!count) {
        for (c = 0, v = voices; c != 3; ++c, ++v) {
            if (!v->left)
                voice_note(v, c);
            --v->left;
        }
        count = speed;
    }
    /* the instruments go on twice in each frame */
    for (c = 0, v = voices; c != 3; ++c, ++v) {
        voice_slide(v);
        voice_frame(v, c);
    }
    --count;
    if (stopped) {
        tune_off();
        return;
    }
    for (c = 0, v = voices; c != 3; ++c, ++v)
        voice_frame(v, c);
    ay[7] = mixer;
    for (c = 0, v = voices; c != 3; ++c, ++v) {
        ay[8 + c] = v->volume;
        ay[2 * c] = (uint8_t)v->out;
        ay[2 * c + 1] = (uint8_t)(v->out >> 8);
        if (v->noise_on || (v->click && v->click_left))
            ay[6] = v->noise_out;
    }
}

/* One frame, for the interrupt. */
void *tune_turn(void)
{
    static uint8_t started;

    if (!started) {
        started = 1;
        tune_start();
    }
    if (tune_song != 0xFF) {
        tune_play(tune_song);
        tune_song = 0xFF;
    }
    if (tune_sound != 0xFF) {
        effect_start(tune_sound);
        tune_sound = 0xFF;
    }
    tune_frame();
    return 0;
}
