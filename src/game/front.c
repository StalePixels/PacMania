/* Everything around a round: the menu, the choice of the first round, the
 * scenes, the texts and the high scores. All texts are the original's. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "game.h"
#include "../tunes/music.h"

#define KEYS_M()        (!(z80_inp(0x7FFE) & 4))
#define KEYS_H()        (!(z80_inp(0xBFFE) & 0x10))
#define KEYS_ENTER()    (!(z80_inp(0xBFFE) & 1))

#define SCORES  10
typedef struct { uint32_t score; char name[3]; } best_t;
static best_t best[SCORES];             /* the lowest first */

uint8_t keys_kind;                        /* 0 keyboard, 1 Kempston, 2 Sinclair */
uint8_t first_round;                    /* of this game */
static uint8_t bonus;                   /* for the first round, if it is a later one */

void frames_wait(uint8_t n)
{
    for (; n; --n)
        intrinsic_halt();
}

static void fire_up(void)
{
    while (keys_read() & KEY_JUMP)
        intrinsic_halt();
}

uint8_t keys_read(void)
{
    uint8_t k = 0, a;

    if (keys_kind == 1)
        k = z80_inp(0x1F) & 31;
    else if (keys_kind == 2) {
        a = z80_inp(0xEFFE);
        if (!(a & 1))
            k = KEY_JUMP;
        if (!(a & 16))
            k |= KEY_LEFT;
        if (!(a & 8))
            k |= KEY_RIGHT;
        if (!(a & 2))
            k |= KEY_UP;
        if (!(a & 4))
            k |= KEY_DOWN;
    } else {
        if (!(z80_inp(0x7FFE) & 1))
            k = KEY_JUMP;
        a = z80_inp(0xFEFE);
        if (!(a & 2))
            k |= KEY_LEFT;
        if (!(a & 4))
            k |= KEY_RIGHT;
        if (!(z80_inp(0xDFFE) & 2))
            k |= KEY_UP;
        if (!(z80_inp(0xBFFE) & 4))
            k |= KEY_DOWN;
    }
    if ((k & 3) == 3 || (k & 12) == 12)
        k = 0;                          /* the original: then also no jump */
    return k;
}

/* M turns the music on and off. Returns 1 at a change. */
uint8_t music_key(void)
{
    static uint8_t held;

    if (!KEYS_M()) {
        held = 0;
        return 0;
    }
    if (held)
        return 0;
    held = 1;
    music_on = !music_on;
    return 1;
}

void scores_take(void)
{
    uint8_t n;

    for (n = 0; n < SCORES; ++n)
        orig_copy(best + n, 0xB9FD + 7 * n, 7);
    number_put(best[SCORES - 1].score, 23, 8, 7);
}

/* --- the high scores -------------------------------------------------------*/

static void rows_cycle(uint8_t n)
{
    uint8_t r;

    for (r = 1; r < 23; ++r, n = n == 7 ? 1 : n + 1)
        text_ink[r] = n;
}

static void scores_draw(void)
{
    uint8_t n, i, row;
    const best_t *b = best + SCORES - 1;

    text_put(0xB91C, 1, 1);
    for (n = 1; n <= SCORES; ++n, --b) {
        row = 1 + 2 * n;
        if (n == 10) {
            char_put(4, row, '1', text_ink[row], 0);
            char_put(5, row, '0', text_ink[row], 0);
        } else
            char_put(4, row, '0' + n, text_ink[row], 0);
        number_put(b->score, 7, row, text_ink[row]);
        for (i = 0; i < 3; ++i)
            char_put(16 + i, row, b->name[i], text_ink[row], 0);
    }
}

void scores_show(void)
{
    uint8_t n, c = 1;

    view_clear();
    rows_cycle(c);
    scores_draw();
    fire_up();
    for (n = 250; n; --n) {
        if (keys_read() & KEY_JUMP)
            return;
        frames_wait(2);
        if (!(n & 3)) {                 /* the colours move through the rows */
            c = c == 7 ? 1 : c + 1;
            rows_cycle(c);
            scores_draw();
        }
    }
}

/* A new high score, if it is one: its place in the list, and the name. */
void score_enter(void)
{
    uint8_t n, i, k, col, row, ch;
    best_t *b = 0;

    for (n = 0; n < SCORES && best[n].score < g.score; ++n) {
        if (n)
            best[n - 1] = best[n];
        b = best + n;
    }
    if (!b)
        return;
    b->score = g.score;
    b->name[0] = b->name[1] = b->name[2] = '@';
    number_put(best[SCORES - 1].score, 23, 8, 7);
    view_clear();
    for (i = 0; i < 22; ++i)
        text_ink[i + 1] = orig(0x7663 + i);
    text_put(0xB931, 2, 3);
    row = text_row();
    col = 13;
    n = 11 - n;                         /* the rank */
    if (n == 10) {
        char_put(col, row, '1', 7, 0);
        char_put(col + 1, row, '0', 7, 0);
    } else
        char_put(col, row, '0' + n, 7, 0);
    --row;
    fire_up();
    for (i = 0; i < 3; ++i) {
        ch = '@';
        for (;;) {
            char_put(col + i, row, ch == '@' ? ' ' : ch, 7, 0);
            box_line(col + i, row);
            frames_wait(6);
            k = keys_read();
            if (k & KEY_JUMP)
                break;
            if (k & KEY_UP)
                ch = ch == 'Z' ? '@' : ch + 1;
            else if (k & KEY_DOWN)
                ch = ch == '@' ? 'Z' : ch - 1;
        }
        b->name[i] = ch == '@' ? ' ' : ch;
        char_put(col + i, row, b->name[i], 7, 0);
        fire_up();
    }
    if (b->name[0] == ' ' && b->name[1] == ' ' && b->name[2] == ' ') {
        b->name[0] = 'P';
        b->name[1] = 'A';
        b->name[2] = 'C';
    }
    scores_show();
}

/* --- the scenes ------------------------------------------------------------*/

/* Rows of one character each, from row 9 of the view on. */
static void stage(uint16_t rows, uint8_t n)
{
    uint8_t r, c, x;
    uint8_t *p = tiles;
    uint16_t i;

    for (i = 0; i < 4096; ++i)
        *p++ = 0;
    for (r = 0; r < n; ++r) {
        c = orig(rows + r);
        p = tiles + 64 * (9 + r);
        for (x = 64; x; --x)
            *p++ = c;
    }
    world_draw();
    view_clear();
    text_back = 128;                        /* the floor of the maze */
    maze_colours();
    view_draw(0, 0);
    view_show();
    view_draw(0, 0);
    for (r = 0; r < THINGS; ++r)
        shown[r].frame = FRAME_NONE;
}

static void actors(uint8_t first, uint16_t from, uint8_t n)
{
    shown_t *s = shown + first;

    for (; n; --n, ++s, from += 4) {
        s->x = orig(from);
        s->y = orig(from + 1);
        s->frame = orig(from + 2);
        s->height = orig(from + 3);
        s->group = first++;
    }
}

static uint8_t legs(uint8_t f)
{
    uint8_t n = g.pass >> 1 & 3;

    return f + (n == 3 ? 1 : n);
}

/* Shows one step: 1.75 frames, as the original took. */
static void scene_step(void)
{
    static uint8_t part;

    intrinsic_halt();
    things_show();
    part += 3;
    if (part >= 4) {
        part -= 4;
        intrinsic_halt();
    }
}

static void pac_step(uint8_t face)
{
    g.face = face;
    g.step = (g.step + 1) & 7;
    shown[0].frame = g.pac.frame = face + t.walk[g.step];
}

static void scene_block(void)           /* before round 1 */
{
    uint8_t i, x, j = 0;
    shown_t *s;

    stage(0x7D3F, 4);
    text_put(0x7C9C, 2, 1);
    tune_play(TUNE_ONCE);
    for (i = 1; i < 6; ++i) {
        shown[i].x = 0xD7 - 0x18 * (i - 1);
        shown[i].y = 0x48;
        shown[i].frame = FRAME_NONE;
        shown[i].height = 0;
        shown[i].group = i;
    }
    shown[0].y = 0x48;
    for (x = 0xFE; x != 0xB0; x += 2) {
        shown[0].x = x;
        shown[0].height = t.jump[j++];
        if (shown[0].height == 0xFF)
            j = shown[0].height = 0;
        for (i = 1; i < 6; ++i) {
            s = shown + i;
            if (s->frame == FRAME_NONE) {
                if ((uint8_t)s->x < 4)
                    s->frame = 0x1D;
            } else
                s->frame = legs(i == 3 ? 0x3C : shown[0].height >= 0x10 ? 0x33 : 0x1D);
            s->x = (uint8_t)(s->x + 2);
        }
        ++g.pass;
        pac_step(15);
        scene_step();
    }
}

static void scene_park(void)            /* before round 2 */
{
    uint8_t n, i, h, j = 0;
    shown_t *s;

    stage(0x7AB3, 14);
    text_put(0x7C52, 1, 1);
    tune_play(TUNE_ONCE);
    actors(0, 0x7BA0, 3);
    for (n = 120; n; --n) {
        for (i = 0; i < 3; ++i) {
            s = shown + i;
            if (s->x >= 2)
                s->x -= 2;
            if (i)
                s->frame = legs(0x23);
        }
        ++g.pass;
        pac_step(10);
        scene_step();
    }
    tune_play(TUNE_ONCE);
    actors(1, 0x7BAC, 11);
    for (n = 64; n; --n, ++j) {
        for (i = 0; i < 12; ++i) {
            s = shown + i;
            s->x = (uint8_t)(s->x + 4);
            if (i == 8) {
                h = t.jump[j];
                if (h == 0xFF)
                    j = 0xFF;
                else
                    s->height = h;
            }
            if (i)
                s->frame = legs(i == 11 ? 0x26 : i == 8 ? 0x3C : 0x1D);
        }
        ++g.pass;
        pac_step(15);
        scene_step();
    }
}

static void scene_jump(void)            /* before round 4 */
{
    uint8_t n, i, a, h;
    shown_t *s;

    stage(0x7D3F, 4);
    text_put(0x7C1D, 1, 2);
    tune_play(TUNE_ONCE);
    actors(1, 0x792D, 4);
    for (n = 128; n; --n) {
        ++g.pass;
        for (i = 1; i < 5; ++i) {
            s = shown + i;
            s->x = (uint8_t)(s->x + 2);
            if (g.pass >= 0x18)
                g.pass = 0;
            a = g.pass + (i & 1 ? 12 : 0);
            if (a >= 0x18)
                a -= 0x18;
            h = t.jump[a];
            if (h != 0xFF)
                s->height = h;
            s->frame = legs(0x3C);
        }
        scene_step();
    }
}

static void scene_eaten(void)           /* before round 6 */
{
    uint8_t n, i, caught = 0;
    shown_t *s;

    stage(0x7D3F, 4);
    text_put(0x7BD8, 1, 2);
    tune_play(TUNE_ONCE);
    actors(1, 0x79BF, 5);
    g.pass = 0;
    for (n = 140; n; --n) {
        pac_step(15);
        shown[0].frame = FRAME_NONE;
        for (i = 1; i < 6; ++i) {
            s = shown + i;
            if (i == 1) {
                s->frame = legs(0x3C);
                if (!caught)
                    s->x = (uint8_t)(s->x + (g.pass & 7 ? 3 : 4));
            } else if (s->frame == FRAME_NONE)
                ;
            else if (s->frame == 86 + 6) {
                if (++s->height == 12) {
                    caught = 0;
                    s->frame = FRAME_NONE;
                }
            } else {
                s->frame = g.pac.frame;
                if (!caught)
                    s->x = (uint8_t)(s->x + 2);
                if (s->x == shown[1].x) {
                    s->frame = 86 + 6;          /* 1000 */
                    caught = 1;
                }
            }
        }
        ++g.pass;
        scene_step();
    }
}

void scene(void)
{
    switch (g.round) {
    case 0: scene_block(); break;
    case 1: scene_park(); break;
    case 3: scene_jump(); break;
    case 5: scene_eaten(); break;
    default: return;
    }
    things_hide();
}

/* --- texts -----------------------------------------------------------------*/

/* After a round: the bonus of the first one, if it has one. */
void round_done(uint8_t new_maze)
{
    uint8_t n;

    view_clear();
    ink_all(6);
    text_put(0x7E5F, 1, 5);
    effect(2);
    text_go_on(new_maze ? 0x7EA8 : 0x7E82, 0);
    if (bonus) {
        text_go_on(0x7E4C, 0);
        for (n = bonus == 1 ? 14 : 30; n; --n)
            rules_call(R_SCORE, 0);
        score_show();
        bonus = 0;
    }
    for (n = 64; n; --n) {
        loud = n << 1;
        intrinsic_halt();
    }
}

void game_over(void)
{
    view_clear();
    ink_all(3);
    text_ink[11] = 5;
    text_put(0x8105, 6, 9);
    frames_wait(150);
}

void game_done(void)
{
    view_clear();
    ink_all(5);
    text_put(0x7F48, 2, 4);
    frames_wait(150);
    fire_up();
    text_go_on(0x7EFB, 0);
    while (!(keys_read() & KEY_JUMP))
        intrinsic_halt();
}

/* --- the menu --------------------------------------------------------------*/

/* The blocks at both sides, which move up. */
static void stripes(uint8_t n)
{
    uint8_t r;

    for (r = 1; r < 23; ++r) {
        box_part(1, r, n);
        box_part(20, r, n);
    }
}

static void menu_draw(void)
{
    uint8_t c;

    menu_text(0x811B, 2, 1, keys_kind + 1);
    if (!music_on) {                    /* the text ends in ON: OFF goes over it */
        c = text_col() - 2;
        char_put(c, text_row(), 'F', text_ink[text_row()], 0);
        char_put(c + 1, text_row(), 'F', text_ink[text_row()], 0);
    }
}

static uint8_t replay(void)             /* the last round again, for a credit */
{
    uint8_t n, i;

    view_clear();
    ink_all(5);
    fire_up();
    for (n = 8; n; --n) {
        text_put(0x75D8, 1, 9);
        i = text_col();                 /* the text stops at the digit */
        char_put(i, text_row(), '0' + n, 5, 0);
        text_put(0x7606, i + 1, text_row());
        for (i = 48; i; --i) {
            if (keys_read() & KEY_JUMP)
                return 1;
            intrinsic_halt();
        }
    }
    return 0;
}

static void menu(void)
{
    uint8_t n, k;

again:
    view_clear();
    for (n = 0; n < 22; ++n)
        text_ink[n + 1] = orig(0x764D + n);
    menu_draw();
    for (n = 0; ; ++n) {
        stripes(n);
        intrinsic_halt();
        if (keys_read() & KEY_JUMP)
            return;
        if (music_key())
            menu_draw();
        if (KEYS_H()) {
            scores_show();
            goto again;
        }
        k = ~z80_inp(0xF7FE);
        if (k & 1)
            return;
        k = k & 2 ? 0 : k & 4 ? 1 : k & 8 ? 2 : keys_kind;
        if (k != keys_kind) {
            keys_kind = k;
            menu_draw();
        }
    }
}

/* The blocks of the four choices. The one that is selected has its colours. */
static void blocks_draw(uint8_t from, uint8_t to, uint8_t on)
{
    uint8_t r, c;

    for (r = from; r < to; ++r)
        for (c = 0; c < 6; ++c)
            tile_put(1 + c, 1 + r, orig(0x8354 + 6 * r + c), !on);
}

static void choose(void)
{
    uint8_t n = 0, was, k;

    view_clear();
    ink_all(5);
    g.maze = 1;
    g.colour = 0x47;
    maze_colours();
    fire_up();
    blocks_draw(0, 6, 1);
    blocks_draw(6, 22, 0);
    text_ink[22] = 7;
    text_put(0x82A1, 7, 1);
    for (;;) {
        frames_wait(12);
        do {
            intrinsic_halt();
            k = keys_read();
        } while (!(k & (KEY_UP | KEY_DOWN | KEY_JUMP)));
        was = n;
        if (k & KEY_UP)
            n = n ? n - 1 : 2;
        else if (k & KEY_DOWN)
            n = n == 2 ? 0 : n + 1;
        else
            break;
        blocks_draw(6 * was, 6 * was + 6, 0);
        blocks_draw(6 * n, 6 * n + 6, 1);
    }
    bonus = n;
    g.round = orig(0x78B2 + n);
    if (!n && KEYS_ENTER() && *(uint16_t *)0x5C76 == 201)   /* RANDOMIZE 201 */
        g.round = 5;
}

/* From the title to the start of a game. */
void title(void)
{
    message(0x759F);
    g.target = FRAME_NONE;
    target_show();
    view_clear();
    credits_show();
    if (credits_left) {
        if (first_round != g.round && replay())
            goto chosen;
    } else {
        credits_left = 3;
        credits_show();
    }
    menu();
    choose();
chosen:
    first_round = g.round;
    if (g.round == LAST_ROUND)          /* after the end: the last text again, for no credit */
        return;
    view_clear();
    --credits_left;
    credits_show();
}
