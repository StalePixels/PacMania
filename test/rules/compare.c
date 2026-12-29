/* The rules beside the original's code, pass by pass.
 *
 *     compare SCREEN PROGRAM PASSES FIRST_SEED SEEDS
 *
 * Seed n starts in round n % 19 + 1. Run some ranges of seeds at the same time.
 *
 * The original runs in a Z80 with the keys that this program presses. The rules
 * get the same keys, and the same values of the R register. After each pass the
 * whole state is compared: places, frames, score, the map and the hints. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../z80/z80.h"
#include "../../src/rules/rules.h"

uint8_t tiles[4096], hints[4096];
game_t g;
tables_t t;
static z80_t z;
static uint8_t r_list[4096];
static uint16_t r_pc[4096];
static int r_n, r_at, r_short;
uint8_t rnd_r(void) { if (r_at >= r_n) { r_short++; return 0; } return r_list[r_at++] & 127; }
void on_pill(uint16_t c) { (void)c; }
void on_effect(uint8_t n) { (void)n; }
void on_target(void) {}
void on_score(void) {}
void on_extend(void) {}

#define B(a) (z.mem[a])
#define ORIG(a) B(a)
#include "../../src/rules/from.h"
#define W2(a) ((uint16_t)(B(a) | B((a) + 1) << 8))

static void load(const char *n, int a)
{
    FILE *f = fopen(n, "rb");
    if (!f) { perror(n); exit(2); }
    if (!fread(z.mem + a, 1, 65536 - a, f)) exit(2);
    fclose(f);
}
static void tables(void)
{
    int i;
    for (i = 0; i < 19; i++) memcpy(t.rounds[i], &B(0x7FDF + 8 * i), 8), memcpy(t.targets[i], &B(0x83D8 + 6 * i), 6);
    memcpy(t.jump, &B(0x8CCB), 24); memcpy(t.walk, &B(0x8CC3), 8); memcpy(t.places, &B(0x8FBF), 64);
    memcpy(t.born, &B(0x9431), 11);
    for (i = 0; i < 11; i++) t.scores[i] = W2(0x9665 + 2 * i);
    tables_rest();
}
/* The state of the original, in our form. */
static void take(game_t *s)
{
    int i;
    s->x = W2(0xB36A) & 0x1FF; s->y = W2(0xB36C); s->row = B(0xB3E6); s->dir = B(0xB362); s->lock = B(0xB365);
    s->jump = B(0xB351); s->face = B(0xB360); s->step = B(0xB361); s->moved = B(0xB33B); s->fast = B(0xB33F);
    s->twice = B(0xB340); s->pass = B(0xB34E); s->dead = B(0xB347); s->stop = B(0xB34C); s->chain = B(0xB34B);
    s->round = B(0xB334); s->maze = B(0xB333); s->blue_time = B(0xB348); s->colour = B(0xB336); s->chase = B(0xB349);
    s->jumpers = B(0xB344); s->pills = W2(0xB32B); s->item_in = W2(0xB32F); s->item_every = W2(0xB32D);
    s->item_n = B(0xB331); s->item_time = B(0xB343); s->things_n = B(0xB335);
    s->score = W2(0xB352) | (uint32_t)W2(0xB354) << 16; s->extended = B(0xB33C); s->lives = B(0xB35F);
    s->home = W2(0x988C) ? W2(0x988C) - 0x988E : 0; s->rnd = W2(0x9114); s->target = s->target_colour = 0;
    s->scared = s->blue_sound = s->item_points = s->ghost_points = 0;
    s->pac.x = s->pac.y = 0; s->pac.frame = B(0xB3B6); s->pac.height = B(0xB3B7);
    for (i = 0; i < 6; i++) {
        int p = 0xB372 + 6 * i, q = 0xB2E1 + 12 * i;
        s->ghost[i].x = W2(p) & 0x1FF; s->ghost[i].y = W2(p + 2); s->ghost[i].frame = B(p + 4); s->ghost[i].height = B(p + 5);
        s->mind[i].state = B(q); s->mind[i].jumps = B(q + 2) & 1; s->mind[i].dir = B(q + 4); s->mind[i].count = B(q + 5);
        s->mind[i].cell = W2(q + 6) - 0x988E; s->mind[i].moved = B(q + 8); s->mind[i].blue = B(q + 10); s->mind[i].near = B(q + 11);
    }
    for (i = 0; i < 5; i++) {
        int p = 0xB396 + 6 * i;
        s->item[i].x = W2(p); s->item[i].y = W2(p + 2); s->item[i].frame = B(p + 4); s->item[i].height = B(p + 5);
    }
    for (i = 0; i < 12; i++) memcpy(&s->thing[i], &B(0xB3B4 + 4 * i), 4);
}
static int bad;
static void diff(const char *what, int i, long a, long b) { if (a != b) { if (bad < 30) printf("    %s[%d]: rules %ld (%lx), original %ld (%lx)\n", what, i, a, a, b, b); bad++; } }
static int same(void)
{
    static game_t o; int i, before = bad;
    take(&o);
#define D(f) diff(#f, 0, g.f, o.f)
    D(x); D(y); D(row); D(dir); D(lock); D(jump); D(face); D(step); D(moved); D(fast); D(twice); D(pass); D(stop); D(chain);
    D(round); D(maze); D(blue_time); D(chase); D(jumpers); D(pills); D(item_in); D(item_every); D(item_n); D(item_time);
    D(score); D(extended); D(lives); D(home); D(rnd); D(pac.frame); D(pac.height); D(things_n);
    for (i = 0; i < 6; i++) {
#define E(f) diff(#f, i, g.f, o.f)
        E(ghost[i].x); E(ghost[i].y); E(ghost[i].frame); E(ghost[i].height);
        E(mind[i].state); E(mind[i].dir); E(mind[i].count); E(mind[i].cell); E(mind[i].moved); E(mind[i].jumps); E(mind[i].blue); E(mind[i].near);
    }
    for (i = 0; i < 5; i++) { E(item[i].x); E(item[i].y); E(item[i].frame); E(item[i].height); }
    for (i = 0; i < 12; i++) { E(thing[i].x); E(thing[i].y); E(thing[i].frame); E(thing[i].height); }
    for (i = 0; i < 4096; i++) { diff("map", i, tiles[i], B(0xD000 + i)); diff("hints", i, hints[i], B(0x988E + i)); }
    return bad == before;
}
static void keys_set(int k)
{
    memset(z.keys, 0, 8);
    if (k & KEY_RIGHT) z.keys[0] |= 4;
    if (k & KEY_LEFT) z.keys[0] |= 2;
    if (k & KEY_DOWN) z.keys[6] |= 4;
    if (k & KEY_UP) z.keys[5] |= 2;
    if (k & KEY_JUMP) z.keys[7] |= 1;
}
static void step(void)
{
    int at = z.pc, op = B(at) == 0xED && B((uint16_t)(at + 1)) == 0x5F;
    z80_step(&z);
    if (op && z.pc == (uint16_t)(at + 2)) { if (r_n < 4096) { r_pc[r_n] = at; r_list[r_n++] = z.a; } }
}
static void put_tables_noise(void) { memcpy(t.noise, &B(0x7530), sizeof t.noise); }

int main(int c, char **v)
{
    long passes = atol(v[3]), total = 0, deaths = 0, rounds = 0, blues = 0, eaten = 0, items = 0, jumps = 0;
    int from = atoi(v[4]), seeds = from + atoi(v[5]), seed;
    if (c != 6) { fputs("compare SCREEN PROGRAM PASSES FIRST_SEED SEEDS\n", stderr); return 2; }
    setvbuf(stdout, 0, _IOLBF, 0);
    for (seed = from; seed < seeds; seed++) {
        unsigned rs = seed * 7919 + 1; long n; int k = 2, hold = 0, f0 = -1, first = seed % 19, r, pending = 0;
        memset(&z, 0, sizeof z); load(v[1], 0x4000); load(v[2], 0x6000);
        z.mem[0x38] = 0xFB; z.mem[0x39] = 0xC9; z.pc = 0x7530; z.sp = 0x5FFE; z.im = 1;
        tables();
        while (z.pc != 0x86D9) {                /* the menus */
            int f = z.t / FRAME_T;
            if (f != f0) { f0 = f; memset(z.keys, 0, 8); if (f > 150 && f < 160) z.keys[3] = 1; if (f > 300 && f < 310) z.keys[7] = 1; }
            if (z.pc == 0x7ECB) B(0xB334) = B(0xB33A) = first;
            step();
        }
        memset(&g, 0, sizeof g); take(&g); memcpy(tiles, &B(0xD000), 4096); memcpy(hints, &B(0x988E), 4096);
        for (n = 0; n < passes && !bad; n++) {
            game_t was;
            if (hold-- <= 0) {
                /* Mostly to a pill or a turn that is open; sometimes anything. */
                rs = rs * 1103515245u + 12345; k = 1 << (rs >> 16 & 3); hold = rs >> 20 & 15;
                if (!(rs >> 24 & 7)) k |= KEY_JUMP;
                if (!(rs >> 27 & 7)) k |= 1 << (rs >> 12 & 3);
            }
            keys_set(k); r_n = r_at = 0; put_tables_noise(); was = g; pending = 0;
            /* To finish rounds in this test, leave few pills. */
            if ((seed & 1) && n % 500 == 400) { int i, left = 0; for (i = 0; i < 4096; i++) if (tiles[i] == TILE_PILL && left-- <= 0) { tiles[i] = B(0xD000 + i) = TILE_FLOOR; g.pills--; } g.pills = 1; { int j = (((g.y + 0x52) & 511) >> 3) * 64 + (((g.x + 0x61) & 511) >> 3); tiles[j] = B(0xD000 + j) = TILE_PILL; } B(0xB32B) = 1; B(0xB32C) = 0; }
            if (n % 700 == 350) { g.score = 99900 + n; B(0xB352) = g.score; B(0xB353) = g.score >> 8; B(0xB354) = g.score >> 16; }
            if (g.lives < 2) { g.lives = 4; B(0xB35F) = 4; }
            while (z.pc != 0x86DC) step();      /* an interrupt can come back to 86D9 */
            {
                long long limit = z.t + 6000LL * FRAME_T;       /* the longest scene is shorter */

                do {
                    if (z.pc == 0x7ECB) pending = 1;
                    step();
                } while (z.pc != 0x86D9 && z.pc != 0x7F0D && z.t < limit);
                if (z.pc == 0x7F0D) { rounds++; break; }        /* the end of the last round */
                if (z.pc != 0x86D9) { printf("seed %d pass %ld: the original stays near %04X\n", seed, n, z.pc); bad++; break; }
            }
            {
                int kk = k; if ((kk & 3) == 3 || (kk & 12) == 12) kk = 0;
                rules_move(kk);
                for (;;) {
                    r = rules_step();
                    if (r != PASS_ON) break;
                    things_set(); rules_after();
                    if (!g.stop) break;
                }
            }
            if (r == PASS_DEAD) {
                int i;
                deaths++;
                for (i = 1; i <= GHOSTS; i++) g.thing[i].frame = FRAME_NONE;
                g.pac.frame = g.thing[0].frame = 0x50;
                g.jump = g.stop = g.pac.height = g.twice = g.fast = 0; g.thing[0].height = 0;
                --g.lives;
                { static uint16_t fx[64]; int a = (int[]){0xB1A7,0xB1F7,0xB23D,0xB29B}[g.maze - 1], j = 0; do fx[j] = W2(a + 2 * j); while (fx[j++]);
                  ghosts_place(fx); round_place(); }
            } else if (r == PASS_ROUND) {
                static uint16_t fx[64]; int a, j = 0;
                rounds++;
                if (++g.round == 19) break;
                g.pass = B(0xB34E);             /* the scene moved it on */
                round_take(); memcpy(tiles, &B(0xD000), 4096);
                if (g.round < 8) { int i; g.pac.height = 0; g.row = 0; for (i = 1; i < 12; i++) memset(&g.thing[i], 0, 4); }
                a = (int[]){0xB1A7,0xB1F7,0xB23D,0xB29B}[g.maze - 1]; do fx[j] = W2(a + 2 * j); while (fx[j++]);
                ghosts_place(fx); round_place(); pills_count();
            }
            if (r == PASS_ROUND) {              /* the scene between two rounds leaves these behind */
                g.pass = B(0xB34E); g.step = B(0xB361); g.face = B(0xB360); g.pac.frame = B(0xB3B6); g.things_n = B(0xB335);
            }
            /* what only the picture or the messages change */
            g.thing[0].frame = g.pac.frame; g.thing[0].height = g.pac.height;
            total++;
            { int i; for (i = 0; i < 6; i++) { blues += g.mind[i].state == G_BLUE; eaten += was.mind[i].state == G_BLUE && g.mind[i].state == G_EYES; } items += g.item[4].frame != FRAME_NONE; jumps += g.jump > 0; }
            if (r_short || r_at != r_n) { printf("    random values: %d taken, %d missing, the original took %d\n", r_at, r_short, r_n); for (r_at = 0; r_at < r_n; r_at++) printf(" %04x:%02x", r_pc[r_at], r_list[r_at]); puts(""); bad++; }
            if (!same()) printf("  seed %d round %d pass %ld result %d keys %02x (was x %d y %d dir %d lock %d) scene %d\n", seed, g.round + 1, n, r, k, was.x, was.y, was.dir, was.lock, pending);
        }
        if (bad) break;
    }
    printf("%ld passes compared: %ld deaths, %ld rounds finished, %ld blue, %ld eaten, %ld with an item, %ld in a jump. %s\n", total, deaths, rounds, blues, eaten, items, jumps, bad ? "DIFFERENT" : "the same");
    return !!bad;
}
