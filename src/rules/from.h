/* Numbers that are in the original's code, not in a table: where things start,
 * and the frames of a ghost. This takes them from the player's file. ORIG(a) is
 * the byte at an address of the original. */
#ifndef FROM_H
#define FROM_H

#include "rules.h"

static uint16_t orig_word(uint16_t a) { return ORIG(a) | (uint16_t)ORIG(a + 1) << 8; }

static void tables_rest(void)
{
    static const uint16_t ghosts[4] = { 0x8F0B, 0x8F13, 0x8F1C, 0x8F25 };
    static const uint16_t starts[4] = { 0x8D34, 0x8D50, 0x8D6C, 0x8D85 };
    static const uint16_t eyes[4] = { 0x9117, 0x911F, 0x9124, 0x9129 };
    static const uint16_t side[4] = { 0x9144, 0x914C, 0x9151, 0x9156 };
    static const uint16_t blue[3] = { 0x9176, 0x917B, 0x9180 };
    static const uint16_t jumper[3] = { 0x9191, 0x9197, 0x919D };
    static const uint16_t looks[3] = { 0x91AB, 0x91B0, 0x91B5 };
    uint8_t m, n;

    for (m = 0; m < 4; ++m) {
        t.ghost_start[m][0] = orig_word(ghosts[m]);
        t.ghost_start[m][1] = orig_word(ghosts[m] + 3);
        for (n = 0; n < 4; ++n)
            t.start[m][n] = orig_word(starts[m] + 6 * n);
        t.eyes[m] = ORIG(eyes[m]);
        t.side[m] = ORIG(0x9142) + ORIG(side[m]);
    }
    t.blue[0] = ORIG(0x916A) + ORIG(0x916C);
    for (n = 0; n < 3; ++n) {
        t.blue[n + 1] = ORIG(0x9174) + ORIG(blue[n]);
        t.jumper[n + 1] = ORIG(jumper[n]);
        t.looks[n + 1] = ORIG(looks[n]);
    }
}

#endif
