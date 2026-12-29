/* The rules of the game. See rules.h, and "How the game behaves" in docs/map.md. */
#include "rules.h"

static uint8_t tile_code;
static uint16_t tile_cell;

/* --- the map ---------------------------------------------------------------*/

/* Is the character at this place open to all? */
static uint8_t open_at(uint16_t x, uint16_t y)
{
    tile_cell = ((y >> 3 << 6) + (uint8_t)((x & 0x1FF) >> 3)) & 0xFFF;
    tile_code = tiles[tile_cell];
    return tile_code == TILE_FLOOR || tile_code == 0x7D || tile_code == TILE_PILL;
}

static uint16_t cell_of(uint16_t x, uint16_t y)
{
    return ((y >> 3 << 6) + (uint8_t)((x & 0x1FF) >> 3)) & 0xFFF;
}

/* --- score -----------------------------------------------------------------*/

void score_add(uint16_t points)
{
    g.score += points;
    on_score();
    /* The original's test: it is right for 100000 to 131071 only. */
    if (!g.extended && (uint16_t)(g.score >> 16) && (uint16_t)g.score >= 0x86A0) {
        ++g.lives;
        g.extended = 1;
        on_extend();
    }
}

/* --- Pac-Man ---------------------------------------------------------------*/

static void target_set(uint8_t frame, uint8_t colour)
{
    g.target = frame;
    g.target_colour = colour;
    on_target();
}

static void pill_eat(void)
{
    const uint8_t *p;

    if (g.pac.height || g.jump)
        return;
    tiles[tile_cell] = TILE_FLOOR;
    on_pill(tile_cell);
    score_add(60);
    --g.pills;
    if (--g.item_in)
        return;
    g.item_in = g.item_every;
    g.item_time = 200;
    p = t.targets[g.round] + 2 * g.item_n++;
    g.item[PILLS].frame = p[0] & 0x7F;
    g.item[PILLS].height = 0;
    target_set(p[0], p[1]);
}

static uint8_t pac_right(void)
{
    uint8_t n, c = 0x61;

    for (n = 3; n; --n, c += 8)
        if (open_at(g.x + c, g.y + 0x52)) {
            if (tile_code == TILE_PILL && n == 3 && !(g.x & 7) && !(g.y & 7))
                pill_eat();
            return 1;
        }
    g.lock = 0;
    return 0;
}

static uint8_t pac_left(void)
{
    uint8_t n, c = 0x57;

    for (n = 3; n; --n, c -= 8)
        if (open_at(g.x + c, g.y + 0x52)) {
            if (tile_code == TILE_PILL && n == 3 && !(g.x & 7) && !(g.y & 7))
                pill_eat();
            return 1;
        }
    g.lock = 0;
    return 0;
}

static uint8_t pac_down(void)
{
    open_at(g.x + 0x5C, g.y + 0x54);
    if (tile_code == TILE_PILL && (g.x & 7) == 2 && (g.y & 7) == 4)
        pill_eat();
    if (open_at(g.x + 0x57, g.y + 0x59) || open_at(g.x + 0x57, g.y + 0x61))
        return 1;
    g.lock = 0;
    return 0;
}

static uint8_t pac_up(void)
{
    if (open_at(g.x + 0x60, g.y + 0x4F)) {
        if (tile_code == TILE_PILL && (g.x & 7) == 4 && !(g.y & 7))
            pill_eat();
        return 1;
    }
    if (open_at(g.x + 0x60, g.y + 0x47))
        return 1;
    g.lock = 0;
    return 0;
}

/* The way that Pac-Man took. Ghosts follow it. */
static void trail(uint8_t dir)
{
    uint8_t *p = hints + cell_of(g.x + 0x5F, g.y + 0x49);

    *p = (*p & 0xE0) | dir | 0x1C;
}

static uint8_t way_open(uint8_t k)
{
    if (k & KEY_DOWN)
        return pac_down();
    if (k & KEY_UP)
        return pac_up();
    if (k & KEY_RIGHT)
        return pac_right();
    return pac_left();
}

static void one_move(uint8_t keys)
{
    uint8_t a, k;

    g.moved = 0;
    if (g.jump || (keys & KEY_JUMP)) {
        a = t.jump[g.jump++];
        if (a == 0xFF)
            g.jump = 0;
        else
            g.pac.height = a;
    }
    a = g.dir;
    if (!g.lock) {
        k = keys & 0x0F;
        if (k && k != a) {
            if (way_open(k))
                a = k;
            g.dir = a;
        }
    } else
        a = g.lock;
    g.lock = a &= 0x0F;

    if (a & KEY_DOWN) {
        g.face = 0;
        if (!pac_down())
            return;
        trail(2);
        g.x = (g.x - 1) & 0x1FF;
        g.y += 2;
        g.row = g.row >= 190 ? 0 : g.row + 2;
    } else if (a & KEY_UP) {
        g.face = 5;
        if (!pac_up())
            return;
        trail(0);
        g.x = (g.x + 1) & 0x1FF;
        g.y -= 2;
        g.row = g.row < 2 ? 190 : g.row - 2;
    } else if (a & KEY_RIGHT) {
        g.face = 15;
        if (!pac_right())
            return;
        trail(1);
        g.x = (g.x + 4) & 0x1FF;
    } else if (a & KEY_LEFT) {
        g.face = 10;
        if (!pac_left())
            return;
        trail(3);
        g.x = (g.x - 4) & 0x1FF;
    } else
        return;
    g.moved = 1;
    if (!(g.x & 7) || ((a & (KEY_UP | KEY_DOWN)) && !(g.row & 7) && !(g.y & 7)))
        g.lock = 0;
}

void rules_move(uint8_t keys)
{
    if (g.fast) {
        --g.fast;
        one_move(keys);
    }
    one_move(keys);
}

/* --- ghosts ----------------------------------------------------------------*/

/* Hits are found with the places of the last picture. */
static uint8_t over;            /* above or below Pac-Man, at any height */

static uint8_t hit(const thing_t *a)
{
    const thing_t *p = g.thing;                 /* its height is g.pac's */
    uint8_t d;

    over = 0;
    if (a->frame == FRAME_NONE || a->frame == FRAME_EATEN)
        return 0;
    d = p->x >= a->x ? p->x - a->x : a->x - p->x;
    if (d >= 14)
        return 0;
    d = p->y >= a->y ? p->y - a->y : a->y - p->y;
    if (d >= 6)
        return 0;
    over = 1;
    d = a->height >= g.pac.height ? a->height - g.pac.height : g.pac.height - a->height;
    return d < 8;
}

static void items_hit(void)
{
    thing_t *a = g.thing + 1 + GHOSTS;
    uint8_t n, f;

    for (n = PILLS + 1; n; --n, ++a) {
        if (!hit(a))
            continue;
        f = a->frame;
        if (f < 0x43 || f >= 0x4C)
            continue;
        if (f == 0x4B) {                        /* a power pill */
            a->frame = FRAME_EATEN;
            g.scared = 1;
            score_add(300);
            for (n = 0; n < GHOSTS; ++n)
                if (g.mind[n].state == G_BLUE)
                    return;
            g.chain = 0;
            return;
        }
        if (f == 0x49) {
            g.fast = 200;
            f = 0;
        } else if (f == 0x4A) {
            g.scared = 0xFF;
            g.twice = 1;
            f = 1;
        } else
            f -= 0x41;
        score_add(t.scores[f]);
        g.item[PILLS].frame = FRAME_ITEM_SCORE;
        g.item_points = f;
        on_effect(1);
        target_set(FRAME_NONE, 0);
        return;
    }
}

static actor_t *a;              /* the ghost, */
static ghost_t *m;              /* and its mind */

static uint8_t open_ghost(uint16_t x, uint16_t y)
{
    return open_at(x, y) || tile_code == 0xFD || tile_code == 0x6A || tile_code == 0x6B;
}

/* One step in m->dir. Returns 0 at a wall. */
static uint8_t ghost_step(void)
{
    uint8_t n, c;
    int16_t d;

    if (m->dir & 1) {
        d = m->dir == 1 ? 2 : -8;
        for (n = 3; ; --n) {
            if (!n)
                return 0;
            if (open_at(a->x + d, a->y + 9) || tile_code == 0xFD)
                break;
            if (m->dir == 1) {
                if (tile_code == 0x70)
                    return 0;
                d += 8;
            } else
                d -= 8;
        }
        m->moved = 1;
        c = (a->x & 6) == 0 || (a->x & 6) == 4 || m->state == G_BLUE ? 2 : 4;
        a->x = (m->dir == 1 ? a->x + c : a->x - c) & 0x1FF;
        return 1;
    }
    if (!m->dir) {
        if (!open_ghost(a->x + 1, a->y + 6) && !open_ghost(a->x + 1, a->y - 2))
            return 0;
        if (m->state == G_BLUE && !(g.pass & 3))
            return 1;
        a->x = (a->x + 1) & 0x1FF;
        a->y = (a->y - 2) & 0x1FF;
    } else {
        if (!open_ghost(a->x - 8, a->y + 16) && !open_ghost(a->x - 8, a->y + 24))
            return 0;
        if (m->state == G_BLUE && !(g.pass & 3))
            return 1;
        a->x = (a->x - 1) & 0x1FF;
        a->y = (a->y + 2) & 0x1FF;
    }
    m->moved = 1;
    return 1;
}

/* Turns to the other side than the last time, and steps. */
static uint8_t ghost_turn(void)
{
    m->count = (m->count ^ 1) & 1;
    m->dir = (m->dir + (m->count ? 1 : 3)) & 3;
    if (ghost_step())
        return 1;
    m->dir ^= 2;
    return 0;
}

static uint8_t at_corner(void)
{
    return !(a->y & 6) && (a->x & 6) == 6;
}

/* Takes the way in the hint of its cell, which gets weaker. Blue ghosts go the
 * other way. */
static void hint_take(uint8_t v, uint8_t *p)
{
    *p = v | (*p & 0xE0);
    m->dir = v & 3;
    if (m->state == G_BLUE)
        m->dir ^= 2;
}

static void ghost_walk(void)
{
    uint8_t *p = hints + m->cell;
    uint8_t v, dir, count, ok, chase = m->state == G_BLUE ? 0 : g.chase;
    uint16_t x, y;

    if (at_corner()) {
        v = *p & 0x1F;
        if (chase && !g.jump && v >= 4)
            m->dir = v & 3;
        x = a->x, y = a->y, dir = m->dir, count = m->count;
        ok = ghost_turn();                      /* only to see if there is a way */
        m->moved = 0;
        a->x = x, a->y = y, m->dir = dir, m->count = count;
        if (ok && v >= 5) {
            if (!(chase & 1))
                v -= 4;
            if (v >= 12 || chase || !(rnd_r() & 1)) {
                hint_take(v, p);
                goto step;
            }
        }
    }
    g.rnd = (g.rnd + 1) & 0x3FF;
    if (!(t.noise[g.rnd + (rnd_r() & 7)] & 1) && at_corner()) {
        dir = m->dir, count = m->count;
        if (ghost_turn())
            return;
        m->dir = dir, m->count = count;
    }
step:
    if (ghost_step())
        return;
    v = *p & 0x1F;
    if (v < 5) {
        ghost_turn();
        return;
    }
    if (!(chase & 1))
        v -= 4;
    hint_take(v, p);
}

static void ghost_eyes(void)
{
    uint8_t v;

    if (at_corner()) {
        if (m->cell == g.home) {
            m->state = G_BORN;
            m->count = 0;
            return;
        }
        v = hints[m->cell];
        if (!(v & 0x20)) {
            ghost_walk();
            return;
        }
        m->dir = v >> 6;
    }
    if (!ghost_step())
        ghost_walk();
}

static void ghost_eaten(void)
{
    if (!m->count++) {
        if (g.twice && g.chain != 5)
            ++g.chain;
        g.ghost_points = g.chain;
        if (g.chain != 5)
            ++g.chain;
        score_add(g.ghost_points == 5 ? 7650 : 200 << g.ghost_points);
        return;
    }
    if (m->count == 17) {
        m->state = G_EYES;
        g.stop = 0;
        a->height = 0;
        return;
    }
    ++a->height;
}

static void ghost_act(void)
{
    uint8_t v;

    switch (m->state) {
    case G_BLUE:
        g.blue_sound = 1;
        if (!--m->blue)
            m->state = G_NORMAL;
        /* and on */
    case G_NORMAL:
        ghost_walk();
        break;
    case G_EYES:
        ghost_eyes();
        break;
    case G_BORN:
        v = t.born[m->count++ >> 1];
        if (v == 0xFF)
            m->count = 0, m->state = G_NORMAL;
        else
            a->frame = v;
        break;
    case G_EATEN:
        ghost_eaten();
        break;
    case G_WAIT:
        if (!--m->count)
            m->state = G_NORMAL;
        break;
    }
}

static void ghost_frame(void)
{
    uint8_t n;

    if (m->state == G_BORN)
        return;
    if (m->state == G_EATEN) {
        a->frame = FRAME_GHOST_SCORE;
        return;
    }
    if (m->state == G_EYES) {
        a->frame = t.eyes[m->dir];
        return;
    }
    if (m->state == G_BLUE && (m->blue >= 0x20 || (m->blue & 1)))
        n = t.blue[m->dir];
    else if (m->state != G_BLUE && m->dir && m->near)
        n = t.looks[m->dir];
    else if (m->state != G_BLUE && m->dir && m->jumps)
        n = t.jumper[m->dir];
    else
        n = t.side[m->dir];
    a->frame = n + ((g.pass >> 1 & 3) == 3 ? 1 : g.pass >> 1 & 3);
}

static void ghost_hit(const thing_t *s)
{
    uint8_t f = s->frame, r;

    if (g.stop)
        return;
    if (m->near)
        --m->near;
    if (!(f < 0x3F || (f >= 0x52 && f <= 0x54)))
        return;
    r = hit(s);
    if (over)
        m->near = 10;
    if (!r || m->state == G_EYES)
        return;
    if (m->state == G_BLUE) {
        if (g.dead)
            return;
        m->state = G_EATEN;
        m->count = 0;
        g.stop = 1;
        return;
    }
    ++g.dead;
    g.stop = 0;
    on_effect(0);
}

static void ghosts_move(void)
{
    uint8_t n, *p;

    if (!g.stop)
        g.blue_sound = 0;
    g.scared = 0;
    items_hit();
    a = g.ghost;
    m = g.mind;
    for (n = 0; n < GHOSTS; ++n, ++a, ++m) {
        m->cell = cell_of(a->x, a->y);
        if (g.scared && (m->state == G_BLUE || m->state == G_NORMAL)) {
            /* The longer time is only for a ghost that is not blue yet. */
            m->blue = m->state == G_NORMAL && (g.scared & 0x80) ? 0x34 : g.blue_time;
            m->state = G_BLUE;
            m->dir ^= 2;
        }
        ghost_hit(g.thing + 1 + n);
        if (!g.home)
            g.home = m->cell;
        if (!g.stop || m->state == G_EYES || m->state == G_EATEN) {
            ghost_act();
            ghost_frame();
        }
        if (m->state != G_EYES && m->state != G_EATEN && g.round >= 3 && (m->jumps & 1))
            a->height = g.pac.height >= 7 ? g.pac.height - 7 : 0;
        if (m->state != G_EYES && m->moved) {   /* the way back, for eyes */
            p = hints + cell_of(a->x, a->y);
            if (!(*p & 0x20))
                *p |= 0x20 | (m->dir ^ 2) << 6;
        }
    }
}

/* --- a pass ----------------------------------------------------------------*/

static uint8_t in_view(const actor_t *p, thing_t *s, uint8_t less)
{
    uint16_t d = p->x - g.x;
    uint8_t x = d;

    if (d & 0x100)
        return 0;
    x -= less;
    d = p->y - g.y;
    if (d & 0x100) {
        if ((uint8_t)d < 0xF8) {
            s->x = x;
            return 0;
        }
        d -= 0x40;
    } else if ((uint8_t)d >= 0xB8) {
        s->x = x;
        return 0;
    }
    s->x = x;
    s->y = d;
    return 1;
}

void things_set(void)
{
    thing_t *s = g.thing + 1;
    actor_t *p = g.ghost;
    uint8_t n;

    g.thing[0].frame = g.pac.frame;
    g.thing[0].height = g.pac.height;
    g.things_n = 7;
    for (n = 0; n < GHOSTS; ++n, ++p, ++s)
        if (in_view(p, s, g.maze == 2 ? 2 : 0)) {
            s->frame = p->frame;
            s->height = p->height;
        } else {
            s->x = s->y = 0;
            s->frame = FRAME_NONE;
        }
    /* An item out of view keeps its place, and a power pill that was eaten is
     * taken from the map when it is in view. */
    p = g.item;
    for (n = 0; n <= PILLS; ++n, ++s)
        if (s->frame != FRAME_EATEN)
            s->frame = FRAME_NONE;
    s = g.thing + 1 + GHOSTS;
    for (n = 0; n <= PILLS; ++n, ++p)
        if (in_view(p, s, 0)) {
            if (s->frame == FRAME_EATEN)
                p->frame = FRAME_NONE;
            s->frame = p->frame;
            s->height = p->height;
            ++s;
            ++g.things_n;
        }
}

uint8_t rules_step(void)
{
    ++g.pass;
    g.step = (g.step + 1) & 7;
    g.pac.frame = g.face + t.walk[g.step];
    g.dead = 0;
    ghosts_move();
    if (g.dead)
        return PASS_DEAD;
    return g.pills ? PASS_ON : PASS_ROUND;
}

void rules_after(void)
{
    if (g.item[PILLS].frame == FRAME_ITEM_SCORE && ++g.item[PILLS].height == 16) {
        g.stop = 0;
        g.item[PILLS].height = 0;
        g.item[PILLS].frame = FRAME_NONE;
    }
    if (!g.stop && (g.pass & 1) && g.item_time && !--g.item_time) {
        g.item[PILLS].frame = FRAME_NONE;
        target_set(FRAME_NONE, 0);
    }
}

/* --- the start of a round --------------------------------------------------*/

void game_new(void)
{
    g.score = 0;
    g.extended = 0;
    g.lives = 4;
}

void round_take(void)
{
    const uint8_t *p = t.rounds[g.round];

    g.blue_time = p[0];
    g.colour = p[1];
    g.maze = p[2];
    g.chase = p[3];
    g.jumpers = p[5];
    p = t.places[g.maze - 1];
    {
        uint8_t n;

        for (n = 0; n < PILLS; ++n, p += 4) {
            g.item[n].x = p[0] | p[1] << 8;
            g.item[n].y = p[2] | p[3] << 8;
            g.item[n].frame = 0x4B;
            g.item[n].height = 0;
        }
    }
}

void pills_count(void)
{
    uint16_t n;

    g.pills = 0;
    for (n = 0; n < 4096; ++n)
        if (tiles[n] == TILE_PILL)
            ++g.pills;
    g.item_in = g.item_every = (g.pills >> 2) + 1;
    g.item_n = 0;
}

/* The ghosts at their start, and no trail. At the start of a round they already
 * moved for 20 passes. fixed: the turns that this maze always has, to a 0. */
void ghosts_place(const uint16_t *fixed)
{
    uint16_t n;
    uint8_t i, chase;

    for (n = 0; n < 4096; ++n)
        hints[n] = 0;
    g.home = 0;
    for (i = 0; i < GHOSTS; ++i) {
        g.ghost[i].x = t.ghost_start[g.maze - 1][0];
        g.ghost[i].y = t.ghost_start[g.maze - 1][1];
        g.ghost[i].height = 0;
        g.mind[i].jumps = i < g.jumpers;
        g.mind[i].state = G_WAIT;
        g.mind[i].count = (rnd_r() & 15) + 1;
        g.mind[i].dir = 0;
    }
    i = g.dead;
    g.dead = 0;
    if (!i) {
        g.rnd = 0x200;
        chase = g.chase;
        g.chase = 0;
        for (i = 0; i < 20; ++i)
            ghosts_move();
        g.chase = chase;
    }
    for (; (n = *fixed) != 0; ++fixed)
        hints[n & 0xFFF] = (n >> 12 & 3) << 6;  /* a fault: the way is in bits 14 and 15 */
}

void round_place(void)
{
    const uint16_t *p = t.start[g.maze - 1];

    g.item[PILLS].frame = FRAME_NONE;
    g.item[PILLS].height = 0;
    g.fast = 0;
    target_set(FRAME_NONE, 0);
    g.row = g.lock = 0;
    g.dir = KEY_LEFT;
    g.x = p[0];
    g.y = p[1];
    g.item[PILLS].x = p[2];
    g.item[PILLS].y = p[3];
}
