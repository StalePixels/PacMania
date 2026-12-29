/* Start-up, then the game. Main memory has what must always be there: the
 * interrupt, and what reads the original's data. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "spooge.h"
#include "game/game.h"
#include "tunes/music.h"

/* At a multiple of 32, for the interrupt table. */
static uint8_t table_space[63];

volatile uint8_t frames;
uint8_t hz60;
pic_t pic_things[4], pic_font, pic_maze[2];
uint16_t colours[64];

volatile uint8_t music_on = 1, tune, loud, speed = 3;
static volatile uint8_t tune_new;

/* The state of the game: both banks, and the tests, read it. */
game_t g;
tables_t t;
events_t events;
uint16_t fixed[48];

uint8_t rnd_r(void) __naked
{
__asm
    ld a,r
    and a,0x7F
    ld l,a
    ret
__endasm;
}

void on_pill(uint16_t cell)
{
    if (events.pills < 4)
        events.pill[events.pills++] = cell;
}
void on_effect(uint8_t n) { events.effect = n; }
void on_target(void) { events.target = 1; }
void on_score(void) { events.score = 1; }
void on_extend(void) { events.extend = 1; }

uint8_t rules_call(uint8_t what, uint8_t keys)
{
    return (uint8_t)(uint16_t)sp_far16_ptr(rules_do, (void *)(what | (uint16_t)keys << 8), SP_BANK16(RULES_BANK));
}

/* The music runs 50 times a second. It is in MMU slot 6, with its data in 7. */
static void frame(void)
{
    static uint8_t sixth;
    uint8_t old7;

    ++frames;
    if (hz60 && ++sixth == 6) {
        sixth = 0;
        return;
    }
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);
    old7 = sp_mmu_slot_get(7);
    ZXN_WRITE_MMU7(PAGE_MUSIC_DATA);
    if (tune_new) {
        tune_new = 0;
        sp_far8_ptr(tune_start, (void *)(uint16_t)tune, PAGE_TUNES);
    }
    sp_far8_ptr(tune_step, (void *)(tune | (uint16_t)(music_on ? loud : 0) << 8), PAGE_TUNES);
    ZXN_WRITE_MMU7(old7);
    ZXN_NEXTREGA(REG_TURBO_MODE, speed);
}

void tune_play(uint8_t n)
{
    tune = n;
    tune_new = 1;
}

uint8_t orig(uint16_t address)
{
    return sp_peek(address - 0x6000, PAGE_PROGRAM);
}

void orig_copy(void *to, uint16_t address, uint16_t n)
{
    uint8_t *p = to;

    for (; n; --n)
        *p++ = orig(address++);
}

/* The panel, on both Layer 2. */
static void panel_put(void)
{
    static const uint8_t to[2] = { PAGE_L2_A, PAGE_L2_B };
    uint8_t old2 = sp_mmu_slot_get(2), n, i;
    pic_t p;

    pic_get(PIC_PANEL_SCREEN, &p);
    for (n = 0; n < 2; ++n)
        for (i = 0; i < 6; ++i) {
            const uint8_t *s = (const uint8_t *)0xE000;
            uint8_t *d = (uint8_t *)0x4000;
            uint16_t k;

            ZXN_WRITE_MMU7(p.page + i);
            ZXN_WRITE_MMU2(to[n] + i);
            for (k = 0x2000; k; --k)
                *d++ = *s++;
        }
    ZXN_WRITE_MMU2(old2);
}

static uint8_t load(void)
{
    if (load_group(GROUP_PANEL) != SPO_OK)
        return 0;
    load_palette(SET_COMMON, RPC_SELECT_LAYER_2_PALETTE_0);
    panel_put();
    if (load_group(GROUP_MAIN) != SPO_OK || load_group(GROUP_MUSIC) != SPO_OK)
        return 0;
    load_palette(SET_THINGS, RPC_SELECT_SPRITES_PALETTE_0);
    pic_get(PIC_THINGS_00, pic_things);
    pic_get(PIC_THINGS_20, pic_things + 1);
    pic_get(PIC_THINGS_40, pic_things + 2);
    pic_get(PIC_THINGS_POINTS, pic_things + 3);
    pic_get(PIC_TEXT_FONT, &pic_font);
    pic_get(PIC_MAZE_00, pic_maze);
    pic_get(PIC_MAZE_80, pic_maze + 1);
    return 1;
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    hz60 = sp_video_is_60hz();
    events.effect = NO_EFFECT;
    if (load()) {
        sp_irq_im2_on((void *)(((uint16_t)table_space + 31) & 0xFFE0), frame);
        sp_far16(game_run, SP_BANK16(GAME_BANK));
    }
    for (;;)
        ;
}
