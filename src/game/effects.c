/* The original's beeper effects. The game stops for each one, as in the
 * original: the CPU goes at 3.5 MHz, and the loops take the original's time.
 * The music goes on in the interrupt. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "game.h"

uint8_t stopped;                /* an effect took time: count frames again */
static uint8_t walk;
static uint8_t t_count, t_flips, t_pad;

/* t_flips times: t_count rounds of a loop, then the speaker changes. A round
 * takes 24 + 4 * t_pad T-states. The pads are NOPs that the loop jumps over. */
static void tone(void) __naked __preserves_regs(d,e,iyl,iyh)
{
__asm
    ld a,(_t_pad)
    ld c,a
    ld a,20
    sub a,c
    ld c,a
    ld b,0
    ld hl,tone_pads
    add hl,bc
    ld (tone_jump+1),hl
    ld a,(_t_flips)
    ld c,a
    xor a,a
tone_flip:
    ld hl,_t_count
    ld b,(hl)
tone_round:
    out (0xFE),a
tone_jump:
    jp tone_pads
tone_pads:
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    djnz tone_round
    xor a,0x10
    dec c
    jr nz,tone_flip
    ret
__endasm;
}

/* The JP takes 10 T-states, so t is 34 or more, or it gets a little lower. */
static void sound(uint8_t count, uint8_t t, uint8_t flips)
{
    t_count = count;
    t_flips = flips;
    t_pad = t > 34 ? (t - 34) >> 2 : 0;
    tone();
}

static void slow(void) { speed = 0; ZXN_NEXTREG(REG_TURBO_MODE, 0x00); }
static void fast(void) { speed = 3; ZXN_NEXTREG(REG_TURBO_MODE, 0x03); stopped = 1; }

void effect(uint8_t n)
{
    uint8_t h, i;
    uint16_t d;

    if (n == 3) {
        walk = 0;
        return;
    }
    slow();
    switch (n) {
    case 0:
        for (h = 3; h != 0xFF; h = h << 1 | 1)
            sound(h, 62, 10);
        break;
    case 1:
        for (h = 0xFF; h >= 0x18; ) {
            h -= 0x18;
            sound((uint8_t)(((uint16_t)h * 271) >> 8), 34, 8);      /* rounds of 36 */
        }
        break;
    case 2:                     /* rounds of 24. With 34, a shorter count */
        for (i = 8; i; --i)
            for (h = 0xFE; h > 1; h -= 2)
                sound((uint8_t)(((uint16_t)h * 181) >> 8) + 1, 34, 2);
        break;
    case 4:
        h = orig(0xBABC + walk);
        if (h == 0xFF) {
            for (d = 9000; d; --d)
                intrinsic_nop();
            break;
        }
        ++walk;
        sound((uint8_t)(((uint16_t)h * 241) >> 8), 34, 40);
        break;
    case 5:
        for (i = 2; i; --i)
            for (h = 3; h != 0xFF; h = h << 1 | 1)
                sound(h, 110, 14);      /* 100, and the waits of its stack in slow memory */
        break;
    }
    fast();
}

/* The short click of a pill, and that of a blue ghost. */
void click(uint8_t blue)
{
    slow();
    if (blue)
        sound(2, 50, 3);
    else
        sound(16, 46, 8);
    speed = 3;
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);
}
