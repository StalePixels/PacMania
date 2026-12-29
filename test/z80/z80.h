/* A Z80 with the memory, the timing and the ports of a 48K Spectrum. It runs
 * the player's own copy of the original, for comparison. */
#ifndef Z80_H
#define Z80_H
#include <stdint.h>

typedef struct {
    uint8_t mem[65536];
    uint8_t a, f, b, c, d, e, h, l, a2, f2, b2, c2, d2, e2, h2, l2, i, r;
    uint16_t ix, iy, sp, pc;
    uint8_t iff, im, halted;
    long long t;            /* T-states since the start */
    long long frame;        /* the frame of the last interrupt */
    uint8_t keys[8];        /* half rows from CAPS to SPACE, 1 = pressed */
    uint8_t kempston;
    void (*out)(long long t, uint16_t port, uint8_t v);
} z80_t;

#define FRAME_T 69888
void z80_step(z80_t *z);
#endif
