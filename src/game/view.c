/* The maze as pixels. The whole world of 512 x 512 is in RAM, and each picture
 * copies the view from it to the hidden Layer 2 with the DMA. */
#include <stdint.h>
#include <arch/zxn.h>

#include "game.h"
#include "ramps.h"

#define FLOOR_COLOUR    128

uint8_t hidden = PAGE_L2_B;

/* --- the world -------------------------------------------------------------*/

void world_build(void)
{
    static const uint16_t blocks[4] = { 0x612F, 0x657F, 0x6BF7, 0x70C7 };
    static const uint16_t plan[4] = { 0x642F, 0x6A9F, 0x6F7F, 0x7327 };
    static const uint16_t size[4] = { 336, 344, 328, 384 };
    static uint8_t cells[8];
    uint8_t m = g.maze - 1, n, c, floor = m ? 0x0A : 0x37, mark = 0;
    uint16_t i;

    for (i = 0; i < 4096; ++i)
        tiles[i] = 0;
    for (i = 0; i < size[m]; ++i) {
        uint16_t row = (i >> 3) << 6;
        uint8_t col = (uint8_t)((i & 7) << 3) + ((255 - (uint8_t)(i >> 3)) >> 1);

        orig_copy(cells, blocks[m] + 8 * orig(plan[m] + i), 8);
        for (n = 0; n < 8; ++n)
            tiles[row + ((col + n) & 63)] = cells[n];
    }
    for (i = 0; i < 4096; ++i) {
        c = tiles[i];
        if (c == floor)
            tiles[i] = TILE_FLOOR;
        else if (c == 0x6B && !mark) {
            tiles[i] = 0x8A;
            mark = 1;
        }
    }
}

/* A pill, 8 x 8, over the floor. 0 shows the floor. */
static const uint8_t pill[64] = {
    0,0,0,0,0,0,0,0,
    0,0,0,178,179,0,0,0,
    0,0,178,180,179,178,0,0,
    0,177,178,179,178,178,177,0,
    0,177,178,178,178,177,176,0,
    0,0,177,177,177,176,0,0,
    0,0,0,176,176,0,0,0,
    0,0,0,0,0,0,0,0
};

/* Draws a character at the window 0x4000. src is its picture, or 0. */
static void cell_put(uint8_t *to, const uint8_t *src) __z88dk_callee
{
    uint8_t x, y;

    for (y = 8; y; --y) {
        if (src)
            for (x = 8; x; --x)
                *to++ = *src++;
        else
            for (x = 8; x; --x)
                *to++ = FLOOR_COLOUR;
        to += 512 - 8;
    }
}

void world_cell(uint16_t cell)
{
    uint8_t c = tiles[cell], n;
    uint8_t *to = (uint8_t *)(0x4000 + ((cell & 63) << 3) + (cell & 64 ? 0x1000 : 0));
    const uint8_t *src = 0;

    ZXN_WRITE_MMU2(PAGE_WORLD + (uint8_t)(cell >> 7));
    if (g.maze == 4 && (c == TILE_FLOOR || c == TILE_PILL))
        n = 0x77;
    else
        n = c;
    if (n < 128) {
        if (n && n != TILE_PILL && n != 0x0A) {
            ZXN_WRITE_MMU0(pic_maze[0].page);
            src = (const uint8_t *)pic_maze[0].off + ((uint16_t)n << 6);
        }
    } else if (n < 139) {
        ZXN_WRITE_MMU0(pic_maze[1].page);
        src = (const uint8_t *)pic_maze[1].off + ((uint16_t)(n - 128) << 6);
    }
    if (n == 0x0A && g.maze == 1) {     /* only maze 1 has a picture there */
        ZXN_WRITE_MMU0(pic_maze[0].page);
        src = (const uint8_t *)pic_maze[0].off + (0x0A << 6);
    }
    cell_put(to, src);
    if (c == TILE_PILL)
        for (n = 0; n < 64; ++n)
            if (pill[n])
                to[((uint16_t)(n & 0x38) << 6) + (n & 7)] = pill[n];
}

void world_draw(void)
{
    uint16_t i;

    for (i = 0; i < 4096; ++i)
        world_cell(i);
    ZXN_WRITE_MMU0(0xFF);
    ZXN_WRITE_MMU2(PAGE_SYSVARS);
}

void maze_colours(void)
{
    static const uint8_t side_of[8] = { 0, 0, 1, 1, 2, 2, 3, 4 };
    static const uint16_t line[8] = { 0x000, 0x100, 0x104, 0x124, 0x025, 0x049, 0x16D, 0x092 };
    static const uint16_t pills[8] = { 0x068, 0x0B0, 0x0F4, 0x0FD, 0x1FF, 0x0E0, 0x1ED, 0x1FF };
    /* On the bright steps of maze 4: red. */
    static const uint16_t step_pills[8] = { 0x040, 0x080, 0x0E0, 0x1ED, 0x1FF, 0x0E0, 0x1ED, 0x1FF };
    static const uint16_t marks[8] = { 0x060, 0x0A0, 0x0E0, 0x0F0, 0x0F8, 0x1FE, 0x1FF, 0x1FF };
    const uint16_t *a = accents[(g.colour & 7) - 3], *s = sides[g.maze - 1];
    uint8_t n;

    for (n = 0; n < 4; ++n) {
        colours[n] = floors[g.maze - 1][n];
        colours[4 + n] = line[3 + n];
    }
    for (n = 0; n < 8; ++n) {
        colours[8 + n] = line[n];
        colours[16 + n] = a[n];
        colours[24 + n] = s[n];
        colours[32 + n] = s[side_of[n]];
        colours[40 + n] = n < 6 ? a[n + 2] : 0x1FF;
        colours[48 + n] = g.maze == 4 ? step_pills[n] : pills[n];
        colours[56 + n] = marks[n];
    }
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x10);     /* Layer 2, first palette, for writing */
    ZXN_NEXTREG(REG_PALETTE_INDEX, 128);
    for (n = 0; n < 64; ++n) {
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, (uint8_t)colours[n]);
        ZXN_NEXTREGA(REG_PALETTE_VALUE_16, (uint8_t)(colours[n] >> 8));
    }
}

/* --- the view --------------------------------------------------------------*/

static uint16_t v_src, v_len1, v_len2;
static uint8_t v_page, v_to;

/* Copies VIEW_H rows. A row that goes over the right edge of the world goes on
 * at its left edge: v_len2 is the length of that part. The DMA holds the CPU
 * during each copy. */
static void rows_copy(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    ld hl,rows_list
    ld bc,0x0B6B                ; 11 bytes to port 0x6B
    otir
    ld a,(_v_page)
    nextreg 0x50,a
    ld a,(_v_to)
    nextreg 0x52,a
    ld de,(_v_src)
    ld hl,0x4808                ; row 8, column 8 of the first page
    ld b,176                    ; VIEW_H
rows_next:
    push bc
    ld c,0x6B
    ld a,0x7D                   ; A start and length follow
    out (c),a
    out (c),e
    out (c),d
    ld a,(_v_len1)
    out (c),a
    ld b,a
    xor a,a
    out (c),a
    ld a,0xAD                   ; continuous, B start follows
    out (c),a
    out (c),l
    out (c),h
    ld a,0xCF
    out (c),a
    ld a,0x87
    out (c),a
    ld a,(_v_len2)
    or a,a
    jr z,rows_one
    push hl
    ld l,a
    ld a,b
    add a,8
    ld b,a                      ; the column of the second part
    ld a,0x7D
    out (c),a
    xor a,a
    out (c),a
    ld a,d
    and a,0x1E                  ; the start of the row of the world
    out (c),a
    out (c),l
    xor a,a
    out (c),a
    ld a,0xAD
    out (c),a
    out (c),b
    pop hl
    out (c),h
    ld a,0xCF
    out (c),a
    ld a,0x87
    out (c),a
rows_one:
    pop bc
    inc h
    ld a,h
    cp a,0x60
    jr nz,rows_same
    ld h,0x40
    ld a,(_v_to)
    inc a
    ld (_v_to),a
    nextreg 0x52,a
rows_same:
    inc d
    inc d
    bit 5,d
    jr z,rows_in
    res 5,d
    ld a,(_v_page)
    inc a
    cp a,96                     ; the page after the world
    jr nz,rows_page
    ld a,64                     ; PAGE_WORLD
rows_page:
    ld (_v_page),a
    nextreg 0x50,a
rows_in:
    djnz rows_next
    nextreg 0x50,0xFF
    nextreg 0x52,10             ; PAGE_SYSVARS
    ret
rows_list:
    defb 0xC3                   ; reset
    defb 0x54,0x02              ; A is memory and counts up
    defb 0x50,0x02              ; so is B
    defb 0x82                   ; stop at the end
    defb 0x83,0x83,0x83,0x83,0x83
__endasm;
}

void view_draw(uint16_t x, uint16_t y)
{
    x = (x + 8) & 511;
    y = (y + 8) & 511;
    v_page = PAGE_WORLD + (uint8_t)(y >> 4);
    v_src = ((y & 15) << 9) | x;
    v_len1 = 512 - x;
    if (v_len1 >= VIEW_W) {
        v_len1 = VIEW_W;
        v_len2 = 0;
    } else
        v_len2 = VIEW_W - v_len1;
    v_to = hidden;
    rows_copy();
}

void view_show(void)
{
    ZXN_NEXTREGA(REG_LAYER_2_RAM_BANK, hidden >> 1);
    hidden = hidden == PAGE_L2_A ? PAGE_L2_B : PAGE_L2_A;
}
