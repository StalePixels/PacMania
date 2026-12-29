/* The music player beside the original's: all AY registers after each interrupt.
 *
 *     music MUSIC_FILE SECONDS */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../z80/z80.h"
#include "../../src/tunes/music.h"

static z80_t z;
static uint8_t theirs[16], ours[16], data[65536];
static int sel, shape_t, shape_o, writes;
uint8_t RD(uint16_t a) { return data[a]; }
void ay(uint8_t r, uint8_t v) { ours[r & 15] = v; if (r == 13) shape_o++; }
static void port(long long t, uint16_t p, uint8_t v)
{
    (void)t;
    if (p == 0xFFFD) sel = v & 15;
    if (p == 0xBFFD) { theirs[sel] = v; writes++; if (sel == 13) shape_t++; }
}
static void call(uint16_t a, uint8_t tune, uint8_t loud)
{
    z.pc = a; z.sp = 0x7F00; z.mem[0x7F00] = 0; z.mem[0x7F01] = 0x70; z.a = tune; z.c = loud; z.iff = 0; z.d = 0;
    while (z.pc != 0x7000) { z.iff = 0; z80_step(&z); }
}
int main(int c, char **v)
{
    FILE *f = fopen(c > 2 ? v[1] : "", "rb"); int tune, bad = 0; long n, len = c > 2 ? atol(v[2]) * 50 : 0, total = 0, loudest = 0;
    size_t got;
    if (!f) return 2;
    z.out = port; got = fread(z.mem + 0xC000, 1, 0x4000, f); fclose(f);
    if (!got) return 2;
    memcpy(data, z.mem, 65536);
    for (tune = 0; tune < 4 && !bad; tune++) {
        call(0xC003, tune, 0x80); music_start(tune);
        for (n = 0; n < len && !bad; n++) {
            uint8_t loud = n < 128 ? n : n % 1000 < 60 ? 2 * (n % 1000) : 0x80; int r;
            call(0xC000, tune, loud); music_step(tune, loud);
            for (r = 0; r < 14; r++) {
                if (r == 6 && (theirs[7] & 0x38) == 0x38) continue;     /* no channel has noise */
                if (theirs[r] != ours[r]) { printf("tune %d step %ld register %d: ours %02x, original %02x\n", tune, n, r, ours[r], theirs[r]); bad++; }
            }
            if (shape_t != shape_o) { printf("tune %d step %ld: %d envelopes, original %d\n", tune, n, shape_o, shape_t); bad++; }
            total++; loudest += (theirs[8] & 15) > 0;
        }
    }
    printf("%ld steps of 4 tunes, %ld with a note on channel A, %d register writes: %s\n", total, loudest, writes, bad ? "DIFFERENT" : "the same");
    return !!bad;
}
