/* Pac-Man, the ghosts and the items on hardware sprites. All pictures are in
 * pattern RAM at 4 bits: the 86 frames of the original, then the points. */
#include <stdint.h>
#include <arch/zxn.h>

#include "sprite/sprite.h"
#include "game.h"

#define POINTS  86              /* the first pattern of the points */

shown_t shown[THINGS];
static uint8_t pattern[128];

void things_load(void)
{
    uint8_t n, i;
    const uint8_t *p;
    const pic_t *s;

    for (n = 0; n < POINTS + 16; ++n) {
        s = n < 86 ? pic_things + (n >> 5) : pic_things + 3;
        p = (const uint8_t *)s->off + (n < 86 ? (uint16_t)(n & 31) << 8 : (uint16_t)(n - 86) << 7);
        ZXN_WRITE_MMU0(s->page);
        ZXN_WRITE_MMU1(s->page + 1);
        for (i = 0; i < 128; ++i, p += 2)
            pattern[i] = n >= 86 && i >= 64 ? 0x33 : (p[0] << 4) | (p[1] & 15);
        sp_spr_4bpp_pattern_upload(n, 1, pattern);
    }
    ZXN_WRITE_MMU0(0xFF);
    ZXN_WRITE_MMU1(0xFF);
}

/* The 16 colours of a frame. */
static uint8_t group_of(uint8_t f, uint8_t ghost)
{
    if (f < 0x14 || (f >= 0x29 && f <= 0x2C))
        return 0;
    if (f >= 0x43 && f <= 0x4B)
        return 9;
    if ((f >= 0x20 && f <= 0x28) || (f >= 0x52 && f <= 0x54))
        return 7;
    if ((f >= 0x3F && f <= 0x42) || f >= POINTS)
        return 8;
    return ghost;
}

void things_show(void)
{
    uint8_t n, i, k, slot = 0, order[THINGS], count = 0;
    const shown_t *s;
    int16_t x, y;

    for (n = 0; n < THINGS; ++n) {
        if (shown[n].frame == FRAME_NONE || shown[n].frame == FRAME_EATEN)
            continue;
        for (i = count++; i && shown[order[i - 1]].y < shown[n].y; --i)
            order[i] = order[i - 1];
        order[i] = n;
    }
    for (i = 0; i < count; ++i) {       /* the lowest on the screen is in front */
        k = order[i];
        s = shown + k;
        x = s->x - 8 + 32;
        y = s->y - s->height + 32;
        if (x < 0 || y < 0 || x > 255 || y > 255)
            continue;
        n = s->frame;
        sp_spr_attr5_set(slot++, x, y, n, SP_SPR_VISIBLE | SP_SPR_PALETTE(group_of(n, s->group)), SP_SPR_4BPP);
    }
    for (; slot < THINGS; ++slot)
        sp_spr_attr5_set(slot, 0, 0, 0, 0, SP_SPR_4BPP);
}

void things_hide(void)
{
    sp_spr_hide_all(0, 0);
}
