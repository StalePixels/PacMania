/* A game: rounds, passes and pictures. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "sprite/sprite.h"
#include "game.h"
#define ORIG(a) orig(a)
#include "../rules/from.h"
#include "../tunes/music.h"

/* A pass is 3.5 frames of 50 Hz. */
#define PASS_TIME   42
#define STEP_50     12
#define STEP_60     10

static uint8_t time;                    /* in this pass, 0 to PASS_TIME - 1 */
uint16_t latepics;                          /* pictures that took more than a frame */
uint16_t pictures;

/* What the rules reported since the last call. The rules are in another bank, so
 * they leave it in main memory. */
static void events_do(void)
{
    uint8_t n;

    for (n = 0; n < events.pills; ++n) {
        world_cell(events.pill[n]);
        ZXN_WRITE_MMU0(0xFF);
        ZXN_WRITE_MMU2(PAGE_SYSVARS);
        click(0);
    }
    events.pills = 0;
    if (events.score)
        score_show();
    if (events.target)
        target_show();
    if (events.extend) {
        lives_show();
        message(0xB5DC);
    }
    if (events.effect != NO_EFFECT)
        effect(events.effect);
    events.score = events.target = events.extend = 0;
    events.effect = NO_EFFECT;
}

static void tables_take(void)
{
    orig_copy(t.rounds, 0x7FDF, sizeof t.rounds);
    orig_copy(t.jump, 0x8CCB, sizeof t.jump);
    orig_copy(t.walk, 0x8CC3, sizeof t.walk);
    orig_copy(t.places, 0x8FBF, sizeof t.places);
    orig_copy(t.targets, 0x83D8, sizeof t.targets);
    orig_copy(t.born, 0x9431, sizeof t.born);
    orig_copy(t.scores, 0x9665, sizeof t.scores);
    orig_copy(t.noise, 0x7530, sizeof t.noise);
    tables_rest();
}

static void fixed_take(void)
{
    static const uint16_t lists[4] = { 0xB1A7, 0xB1F7, 0xB23D, 0xB29B };

    orig_copy(fixed, lists[g.maze - 1], 2 * 47);
    fixed[47] = 0;
}

static void round_start(void)
{
    fixed_take();
    world_build();
    world_draw();
    maze_colours();
    rules_call(R_GHOSTS, 0);
    rules_call(R_PLACE, 0);
    rules_call(R_COUNT, 0);
    g.thing[0].x = 0x5F;
    g.thing[0].y = 0x48;
}

/* --- between two passes ----------------------------------------------------*/

typedef struct { uint16_t x, y; uint8_t height; } place_t;
static place_t before[1 + GHOSTS];      /* the view, with Pac-Man's height, and the ghosts */

static void places_keep(void)
{
    uint8_t n;

    before[0].x = g.x;
    before[0].y = g.y;
    before[0].height = g.pac.height;
    for (n = 0; n < GHOSTS; ++n) {
        before[n + 1].x = g.ghost[n].x;
        before[n + 1].y = g.ghost[n].y;
        before[n + 1].height = g.ghost[n].height;
    }
}

/* From a to b, in a world of 512, when part/256 of the pass is over. */
static uint16_t between(uint16_t a, uint16_t b, uint8_t part)
{
    int16_t d = (b - a) & 511;

    if (d >= 256)
        d -= 512;
    if (d > 24 || d < -24)
        return b;
    return (a + ((d * part + 128) >> 8)) & 511;
}

static uint8_t frame_shown(uint8_t f)
{
    if (f == FRAME_GHOST_SCORE)
        return 86 + g.ghost_points;
    if (f == FRAME_ITEM_SCORE)
        return 86 + 6 + g.item_points;
    return f;
}

static void picture(void)
{
    uint8_t n, part = (uint8_t)(((uint16_t)time * 390) >> 6);     /* 256 / PASS_TIME */
    uint16_t x = between(before[0].x, g.x, part), y = between(before[0].y, g.y, part);
    const actor_t *p;
    shown_t *s = shown;

    view_draw(x, y);
    s->x = 0x5F;
    s->y = 0x48;
    s->frame = g.pac.frame;
    s->height = before[0].height + (((int16_t)g.pac.height - before[0].height) * part + 128 >> 8);
    s->group = 0;
    ++s;
    for (n = 0; n < GHOSTS + PILLS + 1; ++n, ++s) {
        p = n < GHOSTS ? g.ghost + n : g.item + (n - GHOSTS);
        s->frame = frame_shown(p->frame);
        s->height = p->height;
        s->group = 1 + n;
        if (n < GHOSTS) {
            s->x = between(before[n + 1].x, p->x, part) - x;
            s->y = between(before[n + 1].y, p->y, part) - y;
            s->height = before[n + 1].height + (((int16_t)p->height - before[n + 1].height) * part + 128 >> 8);
        } else {
            s->x = p->x - x;
            s->y = p->y - y;
        }
        s->x &= 511;
        s->y &= 511;
        if (s->y >= 0x180)
            s->y -= 512;
        if (s->x >= 0x1C0)
            s->x -= 512;
        if (n < GHOSTS && g.maze == 2)
            s->x -= 2;
        if (s->x >= 0xB0 || s->y >= 0xD8)
            s->frame = FRAME_NONE;
    }
}

/* --- the loop --------------------------------------------------------------*/

/* CAPS SHIFT with P: the game waits for P. CAPS SHIFT with Q: 1, the end. */
static uint8_t pause_or_quit(void)
{
    uint8_t n;

    if (z80_inp(0xFEFE) & 1)
        return 0;
    if (!(z80_inp(0xDFFE) & 1)) {
        while (!(z80_inp(0xDFFE) & 1))
            ;
        for (n = 0; z80_inp(0xDFFE) & 1; ++n) {
            if (!(n & 63))
                message(n & 64 ? 0x759F : 0x7594);
            intrinsic_halt();
        }
        message(0x759F);
        stopped = 1;
    }
    return !(z80_inp(0xFBFE) & 1);
}

static uint8_t pass(void)
{
    uint8_t r;

    places_keep();
    if (!g.stop)
        rules_call(R_MOVE, keys_read());
    r = rules_call(R_STEP, 0);
    if (r == PASS_ON) {
        rules_call(R_AFTER, 0);
    }
    if (g.blue_sound)
        click(1);
    events_do();
    return r;
}

#define PASS_QUIT 0xFF

static uint8_t round_play(void)
{
    uint8_t f, r, n;

    time = 0;
    places_keep();
    f = frames;
    for (;;) {
        picture();
        if (frames != f)
            ++latepics;
        while (frames == f)
            intrinsic_halt();
        view_show();
        things_show();
        ++pictures;
        n = frames - f;
        f += n;
        if (n > 4)
            n = 4;                      /* after a stop, go on from here */
        target_step(n);
        for (; n; --n)
            time += hz60 ? STEP_60 : STEP_50;
        while (time >= PASS_TIME) {
            time -= PASS_TIME;
            r = pass();
            if (r != PASS_ON)
                return r;
            music_key();
            if (pause_or_quit())
                return PASS_QUIT;
            if (stopped) {
                stopped = 0;
                f = frames;
                time = 0;
                break;
            }
        }
    }
}

/* Pac-Man goes away. */
static void death(void)
{
    uint8_t n, f;

    message(0x759F);
    time = PASS_TIME - 1;
    places_keep();
    for (n = 128; n; --n) {             /* the music goes down */
        loud = n;
        intrinsic_halt();
    }
    effect(3);
    for (n = 1; n <= GHOSTS; ++n)
        shown[n].frame = FRAME_NONE;
    for (n = 0; (f = orig(0x8967 + n)) != 0; ++n) {
        shown[0].frame = f;
        intrinsic_halt();
        things_show();
        frames_wait(2);
        effect(4);
    }
    effect(5);
    stopped = 0;
    for (n = 1; n <= GHOSTS; ++n)
        g.thing[n].frame = FRAME_NONE;
    g.jump = g.stop = g.pac.height = g.twice = 0;
}

static void round_begin(void)
{
    static const uint8_t tunes[4] = { TUNE_BLOCK, TUNE_PARK, TUNE_BLOCK, TUNE_STEPS };

    rules_call(R_TAKE, 0);
    maze_colours();
    if (g.round == 0 || g.round == 1 || g.round == 3 || g.round == 5)
        scene();
    round_start();
    score_show();
    tune_play(tunes[g.maze - 1]);
    loud = MUSIC_LOUD;
}

void *game_run(void)
{
    uint8_t r, maze;

    tables_take();
    things_load();
    sp_spr_hide_all(0, 0);
    sp_spr_clip_set(VIEW_X, (uint8_t)(VIEW_X + VIEW_W - 1), VIEW_Y, (uint8_t)(VIEW_Y + VIEW_H - 1));
    sp_spr_layers_set(RSLS_SPRITES_VISIBLE | RSLS_LAYER_PRIORITY_SLU | 0x40);
    scores_take();
    for (;;) {
        g.score = 0;
        g.extended = 0;
        for (;;) {                      /* the last text of the game keeps the score */
            g.lives = 0;
            lives_show();
            g.jump = g.stop = g.twice = g.pac.height = 0;
            tune_play(TUNE_BLOCK);
            loud = MUSIC_LOUD;
            title();
            if (g.round == LAST_ROUND) {
                game_done();
                score_enter();
                continue;
            }
            score_show();
            events.score = 0;
            g.lives = 4;
            lives_show();
            round_begin();
            for (;;) {
                r = round_play();
                if (r == PASS_ROUND) {
                    maze = g.maze;
                    if (++g.round == LAST_ROUND)
                        break;
                    rules_call(R_TAKE, 0);
                    round_done(g.maze != maze);
                    round_begin();
                } else if (r == PASS_DEAD) {
                    death();
                    if (!g.lives)
                        break;
                    --g.lives;
                    lives_show();
                    rules_call(R_GHOSTS, 0);
                    rules_call(R_PLACE, 0);
                    loud = MUSIC_LOUD;
                } else
                    break;
            }
            things_hide();
            if (r != PASS_ROUND)
                break;
            game_done();
            score_enter();
        }
        if (r == PASS_QUIT)
            g.round = first_round;      /* no offer to play this one again */
        if (r == PASS_DEAD) {
            game_over();
            score_enter();
        }
    }
}
