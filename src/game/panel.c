/* Text and the panel: score, lives, credits, the target and messages. It draws
 * on both Layer 2, so that each picture has them. */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>

#include "game.h"

#define ROW_VIEW    22          /* characters: the view is 1 to 20 and 1 to 22 */

uint8_t text_ink[ROW_VIEW + 2];      /* the colour of text in each row of the view */
uint8_t credits_left;
uint8_t text_back;                  /* behind the text of the view: 0, or the floor in a scene */
static uint8_t target_time, target_on;

/* The original's colour n is a ramp of 8 at 8n. */
static const uint8_t item_colours[16] = {
    0, 1, 18, 0, 20, 22, 33, 37, 63, 51, 53, 49, 30, 55, 12, 46 };

static void window(uint8_t buffer, uint8_t row)
{
    ZXN_WRITE_MMU2((buffer ? PAGE_L2_B : PAGE_L2_A) + (row >> 2));
}

static uint8_t *place(uint8_t col, uint8_t row)
{
    return (uint8_t *)(0x4000 + ((uint16_t)(row & 3) << 11) + (col << 3));
}

static void slots_back(void)
{
    ZXN_WRITE_MMU0(0xFF);
    ZXN_WRITE_MMU2(PAGE_SYSVARS);
}

/* back: the colour behind the character. Colour 0 is black. */
void char_put(uint8_t col, uint8_t row, uint8_t c, uint8_t colour, uint8_t back)
{
    const uint8_t *s, *from = (const uint8_t *)pic_font.off + ((uint16_t)(uint8_t)(c - ' ') << 6);
    uint8_t *d, n, x, y, v;

    colour <<= 3;
    ZXN_WRITE_MMU0(pic_font.page);
    for (n = 0; n < 2; ++n) {
        window(n, row);
        d = place(col, row);
        for (s = from, y = 8; y; --y) {
            for (x = 8; x; --x) {
                v = *s++;
                *d++ = !v ? back : colour ? colour + (v & 7) : 0;
            }
            d += 248;
        }
    }
    slots_back();
}

/* A text of the original, from its address. Returns the row and column after it:
 * the original goes on there. marked: the line of the menu that is inverse. */
static uint8_t end_col, end_row, start_col;

void text_go_on(uint16_t a, uint8_t marked)
{
    uint8_t c, on = 0, colour, col = end_col;

    while ((c = orig(a++)) != 0) {
        if (c == 0x0D) {
            col = start_col;
            ++end_row;
            on = 0;
        } else if (c == 0x02)
            on = marked && !--marked;
        else if (c != 0x0C) {
            colour = col < 22 ? text_ink[end_row] : 7;
            if (on)
                char_put(col++, end_row, c, 0, 61);
            else
                {
                char_put(col, end_row, c, colour, col < 22 ? text_back : 0);
                ++col;
            }
        }
    }
    end_col = col;
}

void text_put(uint16_t a, uint8_t col, uint8_t row)
{
    end_col = start_col = col;
    end_row = row;
    text_go_on(a, 0);
}

void menu_text(uint16_t a, uint8_t col, uint8_t row, uint8_t marked)
{
    end_col = start_col = col;
    end_row = row;
    text_go_on(a, marked);
}

uint8_t text_row(void) { return end_row; }
uint8_t text_col(void) { return end_col; }

void ink_all(uint8_t colour)
{
    uint8_t n;

    for (n = 0; n < sizeof text_ink; ++n)
        text_ink[n] = colour;
}

/* A rectangle of characters in one colour. */
void box_fill(uint8_t col, uint8_t row, uint8_t w, uint8_t h, uint8_t colour)
{
    uint8_t n, y, r;
    uint8_t *d;

    for (n = 0; n < 2; ++n)
        for (r = row; r < row + h; ++r) {
            window(n, r);
            d = place(col, r);
            for (y = 8; y; --y, d += 256)
                memset(d, colour, w << 3);
        }
    slots_back();
}

void view_clear(void)
{
    things_hide();
    text_back = 0;
    box_fill(1, 1, 20, ROW_VIEW, 0);
}

/* A picture of the mazes at a place of characters. dim: in dark tones only. */
void tile_put(uint8_t col, uint8_t row, uint8_t c, uint8_t dim)
{
    const pic_t *p = pic_maze + (c >> 7);
    const uint8_t *s;
    uint8_t *d, n, x, y;

    ZXN_WRITE_MMU0(p->page);
    for (n = 0; n < 2; ++n) {
        s = (const uint8_t *)p->off + ((uint16_t)(c & 127) << 6);
        window(n, row);
        d = place(col, row);
        for (y = 8; y; --y) {
            for (x = 8; x; --x, ++s)
                *d++ = dim && *s >= 144 ? 160 + (*s & 7) : *s;
            d += 248;
        }
    }
    slots_back();
}

/* A line under a character: the letter to change. */
void box_line(uint8_t col, uint8_t row)
{
    uint8_t n, x;
    uint8_t *d;

    for (n = 0; n < 2; ++n) {
        window(n, row);
        d = place(col, row) + 7 * 256;
        for (x = 8; x; --x)
            *d++ = 63;
    }
    slots_back();
}

/* One character of the moving blocks beside the menu. */
void box_part(uint8_t col, uint8_t row, uint8_t n)
{
    uint8_t *d, b, x, y, v;

    for (b = 0; b < 2; ++b) {
        window(b, row);
        d = place(col, row);
        for (y = 0; y < 8; ++y) {
            v = (uint8_t)(n - y - (row << 3)) & 8 ? 0 : 52;
            for (x = 8; x; --x)
                *d++ = v;
            d += 248;
        }
    }
    slots_back();
}

/* --- numbers ---------------------------------------------------------------*/

/* 8 places, with no zeros before the number. */
void number_put(uint32_t n, uint8_t col, uint8_t row, uint8_t colour)
{
    uint8_t digits[8], i, some = 0;

    for (i = 8; i; ) {
        digits[--i] = n % 10;
        n /= 10;
    }
    for (i = 0; i < 8; ++i) {
        some |= digits[i];
        if (some || i == 7)
            char_put(col++, row, '0' + digits[i], colour, 0);
    }
    for (; col < 31 && row < 10 && col >= 23; ++col)
        char_put(col, row, ' ', 7, 0);
}

/* Only the digits that changed, because this runs with each pill. */
void score_show(void)
{
    static uint8_t was[8];
    uint8_t now[8], i, some = 0, at = 0;
    uint32_t n = g.score;

    for (i = 8; i; ) {
        now[--i] = n % 10;
        n /= 10;
    }
    for (i = 0; i < 8; ++i) {
        some |= now[i];
        if (some || i == 7)
            now[at++] = '0' + now[i];
    }
    while (at < 8)
        now[at++] = ' ';
    for (i = 0; i < 8; ++i)
        if (now[i] != was[i])
            char_put(23 + i, 6, was[i] = now[i], 7, 0);
}

void credits_show(void)
{
    text_put(0x7642, 22, 9);
    char_put(30, 9, '0' + credits_left, 7, 0);
}

/* --- pictures --------------------------------------------------------------*/

/* A thing of 16 x 16 on Layer 2, in the common colours. */
static void thing_put(uint8_t col, uint8_t row, uint8_t frame)
{
    const pic_t *p = pic_things + (frame >> 5);
    const uint8_t *s, *from = (const uint8_t *)p->off + ((uint16_t)(frame & 31) << 8);
    uint8_t *d = 0, n, x, y, v;

    for (n = 0; n < 2; ++n) {
        s = from;
        for (y = 0; y < 16; ++y) {
            if (!(y & 7)) {
                window(n, row + (y >> 3));
                d = place(col, row + (y >> 3));
            }
            ZXN_WRITE_MMU0(p->page);
            ZXN_WRITE_MMU1(p->page + 1);
            for (x = 16; x; --x) {
                v = *s++;
                if (v == PIC_TRANSPARENT)
                    v = 0;
                else if (v >= 144)
                    v = item_colours[v & 15];
                else
                    v = v & 15 ? 48 + (v & 7) : 0;      /* Pac-Man: the yellow ramp */
                *d++ = v;
            }
            d += 240;
        }
    }
    ZXN_WRITE_MMU1(0xFF);
    slots_back();
}

/* The lives in store, 5 at most. */
void lives_show(void)
{
    uint8_t n;

    for (n = 0; n < 5; ++n)
        if (n < g.lives)
            thing_put(22 + 2 * n, 10, 0);
        else
            box_fill(22 + 2 * n, 10, 2, 2, 0);
}

static void target_draw(uint8_t on)
{
    if (on && g.target != FRAME_NONE)
        thing_put(26, 17, g.target & 0x7F);
    else
        box_fill(26, 17, 2, 2, 0);
}

void target_show(void)
{
    text_put(g.target & 0x80 ? 0x8281 : g.target == FRAME_NONE ? 0x8291 : 0x8271, 24, 13);
    target_draw(1);
    target_time = 100;
    target_on = 1;
}

/* Once a picture: a new target flashes. */
void target_step(uint8_t passed)
{
    uint8_t on;

    if (!target_time)
        return;
    target_time = target_time > passed ? target_time - passed : 0;
    on = !target_time || !(target_time & 4);
    if (on != target_on) {
        target_on = on;
        target_draw(on);
    }
}

/* The line under the box: a text of the original of 10 characters. */
void message(uint16_t a) { text_put(a, 22, 20); }
