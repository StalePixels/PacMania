/* The player for the original's music. See music.h. It also compiles on a
 * computer, for test/sound. */
#include "music.h"

#ifdef __SDCC
#include <z80.h>
/* The data is at 0xE000. Addresses in it are those of the original. */
#define RD(a) (*(const uint8_t *)((a) + 0x2000))
static void ay(uint8_t r, uint8_t v)
{
    z80_outp(0xFFFD, r);
    z80_outp(0xBFFD, v);
}
#else
extern uint8_t RD(uint16_t a);
extern void ay(uint8_t r, uint8_t v);
#endif
#define RD2(a) ((uint16_t)(RD(a) | RD((a) + 1) << 8))

#define NOTES   0xC049
#define VOICES  0xCD72
#define TUNES   0xCBEB
#define PAT_LO  0xCB83
#define PAT_HI  0xCBB7
#define ARPS    0xCE32

/* A voice has 10 bytes. */
enum { V_ATTACK, V_DECAY, V_SUSTAIN, V_RELEASE, V_PEAK, V_WAIT, V_SWING, V_STEP, V_FLAGS = 9 };
#define F_TONE  1
#define F_NOISE 2
#define F_CHIP  4               /* the chip's own envelope */

enum { E_ATTACK, E_DECAY, E_HOLD, E_RELEASE };

/* One channel of the chip. */
typedef struct {
    uint16_t period, slide, step, voice;
    uint8_t volume, left, wait, swing, stage, flags;
} chan_t;

/* One list of the tune. */
typedef struct {
    uint16_t list, start, at, voice, arp_at;
    uint8_t slot[8];            /* offsets in VOICES */
    uint8_t repeat, key, ended, left, alive, note, arp, arp_wait, arp_left, arp_on;
} track_t;

enum { M_OFF, M_ENDED, M_PLAYS = 0xFF };

static chan_t chan[3];
static track_t track[3];
static uint8_t mixer = 0xBF, state;
static uint8_t noise;

static chan_t *c;
static track_t *k;
static uint8_t bit;             /* the tone bit of this channel in the mixer */

static void silence(void)
{
    uint8_t n;

    mixer |= 0x3F;
    ay(7, mixer);
    for (n = 8; n < 11; ++n)
        ay(n, 0);
    ay(11, 1);
    ay(12, 0);
    ay(13, 0);
    for (n = 0; n < 3; ++n)
        chan[n].flags = 0;
}

void music_start(uint8_t tune)
{
    uint8_t n, i;
    uint16_t a = TUNES + 6 * tune;

    silence();
    for (n = 0, k = track; n < 3; ++n, ++k, a += 2) {
        k->list = RD2(a);
        k->key = k->arp = 0;
        k->ended = k->alive = 0xFF;
        k->repeat = k->left = 1;
        k->voice = VOICES;
        for (i = 0; i < 8; ++i)
            k->slot[i] = 10 * i;
    }
    state = M_PLAYS;
}

/* --- the chip's channels ---------------------------------------------------*/

static void note_on(uint16_t period, uint8_t length)
{
    uint8_t f;
    uint16_t v = k->voice;

    c->voice = v;
    c->period = period;
    c->left = length;
    c->wait = RD(v + V_WAIT);
    f = (RD(v + V_SWING) & 0x7F) >> 1;
    c->swing = f ? f : 1;
    c->step = RD2(v + V_STEP);
    c->slide = 0;
    c->flags = f = RD(v + V_FLAGS);
    mixer |= bit | bit << 3;
    if (f & F_TONE)
        mixer &= ~bit;
    if (f & F_NOISE)
        mixer &= ~(bit << 3);
    if (f & F_CHIP) {
        ay(13, RD(v + V_ATTACK));
        ay(11, RD(v + V_PEAK));
        ay(12, 0);
        c->volume = 0xFF;
    } else
        c->stage = E_ATTACK;
}

static void chan_off(void)
{
    c->volume = 0;
    mixer |= bit | bit << 3;
    c->flags &= 0x7F;
}

static void vibrato(void)
{
    uint8_t s;

    if (c->wait) {
        if (c->wait == 0xFF || --c->wait)
            return;
    }
    c->slide += c->step;
    if (--c->swing)
        return;
    s = RD(c->voice + V_SWING);
    if (!s)
        return;
    if (s & 0x80) {
        c->wait = 0xFF;
        return;
    }
    c->swing = s;
    c->step = -c->step;
}

static void chan_step(void)
{
    uint8_t v;

    if ((mixer & (bit | bit << 3)) == (bit | bit << 3))
        return;
    if (c->left && c->left != 0xFF)
        --c->left;
    vibrato();
    if (RD(c->voice + V_FLAGS) & F_CHIP) {
        if (!c->left)
            chan_off();
        return;
    }
    switch (c->stage) {
    case E_ATTACK:
        v = c->volume + RD(c->voice + V_ATTACK);
        if (v >= RD(c->voice + V_PEAK)) {
            v = RD(c->voice + V_PEAK);
            c->stage = E_DECAY;
        }
        c->volume = v;
        break;
    case E_DECAY:
        v = c->volume + RD(c->voice + V_DECAY);
        if ((v & 0x80) || v < RD(c->voice + V_SUSTAIN)) {
            v = RD(c->voice + V_SUSTAIN);
            c->stage = E_HOLD;
        }
        c->volume = v;
        break;
    case E_HOLD:
        if (!c->left)
            c->stage = E_RELEASE;
        break;
    default:
        v = c->volume + RD(c->voice + V_RELEASE);
        if (v & 0x80)
            chan_off();
        else
            c->volume = v;
    }
}

static void chip_step(uint8_t loud)
{
    uint8_t n, v;
    uint16_t p;

    if ((mixer & 0x3F) == 0x3F)
        return;
    for (n = 0, bit = 1, c = chan; n < 3; ++n, bit <<= 1, ++c)
        chan_step();
    ay(7, mixer);
    for (n = 0, c = chan; n < 3; ++n, ++c) {
        p = c->period + c->slide;
        if (c->flags & F_NOISE)
            noise = (uint8_t)p >> 3 | (uint8_t)p << 5;
        ay(2 * n, (uint8_t)p);
        ay(2 * n + 1, p >> 8);
    }
    ay(6, noise);
    for (n = 0, c = chan; n < 3; ++n, ++c) {
        v = c->volume;
        if (v >= loud)
            v = loud;
        ay(8 + n, v >> 3);
    }
}

/* --- the lists -------------------------------------------------------------*/

/* The place in the table has 8 bits, so a very high note wraps. */
static uint16_t note_period(uint8_t note)
{
    return RD2(NOTES + (uint8_t)(note << 1));
}

static void arpeggio(void)
{
    uint16_t a;
    uint8_t v;

    if ((c->flags & 0x80) || !(k->arp_on & 0x80))
        return;
    if (!(k->arp_on & 0x3F)) {
        k->arp_on &= 0x7F;
        return;
    }
    if (!(k->arp_on & 0x40)) {
        if (--k->arp_wait)
            return;
        if (--k->arp_left) {
            v = RD(++k->arp_at);
            k->arp_wait = v & 7;
            c->period = note_period(k->note + (v >> 3));
            return;
        }
    }
    a = ARPS + (uint8_t)(k->arp_on << 3);
    v = RD(a);
    if (!(v & 0x80) && !(k->arp_on & 0x40)) {
        k->arp_left = 1;
        return;
    }
    k->arp_on &= ~0x40;
    k->arp_wait = v >> 3 & 7;
    k->arp_left = (v & 7) + 1;
    k->arp_at = a;
    c->period = note_period(k->note);
}

/* Something in a pattern that is not a note. */
static void command(uint8_t v)
{
    if (v < 0x88)
        k->voice = VOICES + k->slot[v & 7];
    else if (v == 0xFF) {
        k->ended = 0xFF;
        return;
    } else if (v < 0xC0)
        k->arp = v & 15;
    else if (v != 0xC2)
        k->at += 3;
    ++k->at;
}

/* The next pattern. Returns 0 at the end of the list. */
static uint8_t pattern_next(void)
{
    uint8_t v;
    uint16_t a;

    k->ended = 0;
    if (--k->repeat) {
        k->at = k->start;
        return 1;
    }
    k->repeat = 1;
    for (a = k->list; ; ) {
        v = RD(a++);
        if (v < 0x80) {
            k->list = a;
            k->at = k->start = RD(PAT_LO + v) | RD(PAT_HI + v) << 8;
            return 1;
        }
        if (v == 0xFE)
            k->key = RD(a++);
        else if (v == 0xFF) {
            k->alive = 0;
            k->ended = 0xFF;
            return 0;
        } else if (v < 0xC0)
            k->repeat = v & 31;
        else
            k->slot[v & 7] = RD(a++);
    }
}

static void track_step(void)
{
    uint8_t v;
    uint16_t p;

    arpeggio();
    if (k->ended && !pattern_next())
        return;
    if (--k->left) {
        v = RD(k->at);
        if (v & 0x80)
            command(v);
        return;
    }
    while ((v = RD(k->at)) & 0x80) {
        command(v);
        if (k->ended && !pattern_next())
            return;
    }
    if (v == 0x7F) {                            /* a rest */
        k->left = RD(k->at + 1);
        k->at += 2;
        return;
    }
    if (v == 0x7E) {
        p = RD2(k->at + 1);
        k->at += 2;
    } else {
        k->note = v + k->key + 12;
        p = note_period(k->note);
    }
    k->arp_on = k->arp | 0xC0;
    k->left = RD(k->at + 1);
    k->at += 2;
    if (!(c->flags & 0x80))
        note_on(p, k->left);
}

void music_step(uint8_t tune, uint8_t loud)
{
    uint8_t n;

    if (state == M_ENDED && tune != TUNE_ONCE)
        music_start(tune);
    chip_step(loud);
    if (state == M_OFF)
        return;
    if (!(track[0].alive | track[1].alive | track[2].alive)) {
        state = (mixer & 0x3F) == 0x3F ? M_OFF : M_ENDED;
        return;
    }
    state = M_PLAYS;
    for (n = 0, bit = 1, c = chan, k = track; n < 3; ++n, bit <<= 1, ++c, ++k)
        track_step();
}

void *tune_start(void *tune)
{
    music_start((uint8_t)(uintptr_t)tune);
    return 0;
}

void *tune_step(void *tune_and_loud)
{
    uint16_t v = (uint16_t)(uintptr_t)tune_and_loud;

    music_step((uint8_t)v, v >> 8);
    return 0;
}
