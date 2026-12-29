/* The rules of the game: state only. Nothing here draws, sounds or waits.
 * docs/map.md has the rules and the names that the original's addresses have.
 *
 * It also compiles on a computer, for test/rules, which runs it beside the
 * original. So it includes nothing of the Next. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

#define GHOSTS      6
#define PILLS       4           /* the power pills of a maze */
#define THINGS      12          /* Pac-Man, the ghosts, the power pills, the item */
#define THING_ITEM  11
#define LAST_ROUND  19

/* Keys, as the original's port reads give them. */
#define KEY_RIGHT   0x01
#define KEY_LEFT    0x02
#define KEY_DOWN    0x04
#define KEY_UP      0x08
#define KEY_JUMP    0x10

/* Frames are numbers of the original's sprites. */
#define FRAME_NONE  0x50
#define FRAME_EATEN 0xFF
#define FRAME_GHOST_SCORE 0x51
#define FRAME_ITEM_SCORE  0x55

/* Codes in the map. */
#define TILE_PILL   0x09
#define TILE_FLOOR  0xFF

/* States of a ghost. */
enum { G_NORMAL, G_STILL, G_EYES, G_BLUE, G_BORN, G_EATEN, G_WAIT };

/* What is drawn: a place in the view of 160 x 176, and a height above it. */
typedef struct { uint8_t x, y, frame, height; } thing_t;

typedef struct {
    uint16_t x, y;              /* 0 to 511 */
    uint8_t frame, height;
} actor_t;

typedef struct {
    uint8_t state;
    uint8_t jumps;              /* 1: jumps with Pac-Man, from round 4 on */
    uint8_t dir;                /* 0 up, 1 right, 2 down, 3 left */
    uint8_t count;              /* the side of the last turn, or a time */
    uint16_t cell;              /* its place in hints */
    uint8_t moved;
    uint8_t blue;               /* passes that it stays blue */
    uint8_t near;               /* passes that it still looks at Pac-Man */
} ghost_t;

typedef struct {
    /* Pac-Man is always in the middle of the view, so the view has his place. */
    uint16_t x, y;
    uint8_t row;                /* rows that the view moved, 0 to 191 */
    uint8_t dir;                /* KEY_* bits of his direction */
    uint8_t lock;               /* no turn until the next place for one */
    uint8_t jump;               /* place in the table of the jump, 0: on the floor */
    uint8_t face;               /* first frame of his direction */
    uint8_t step;               /* 0 to 7 */
    uint8_t moved;              /* he moved in this pass */
    uint8_t fast;               /* passes with two moves */
    uint8_t twice;              /* ghosts count double */
    uint8_t pass;               /* counts passes */
    uint8_t dead;
    uint8_t stop;               /* only the eaten ghost and its score move */
    uint8_t scared;             /* ghosts turn blue in this pass: 1, or 0xFF for longer */
    uint8_t chain;              /* ghosts eaten since the last power pill, 5 at most */
    uint8_t ghost_points;       /* the picture of the last ghost's points: 0 to 5 */
    uint8_t item_points;        /* the picture of the item's points: 0 to 10 */
    uint8_t blue_sound;

    uint8_t round;              /* 0 to 18 */
    uint8_t maze;               /* 1 to 4 */
    uint8_t blue_time, colour, chase, jumpers;
    uint16_t pills;
    uint16_t item_in, item_every;   /* pills to the next item */
    uint8_t item_n;             /* items so far in this round */
    uint8_t item_time;
    uint8_t things_n;           /* 7 and one for each item in view */

    uint32_t score;
    uint8_t extended;
    uint8_t lives;

    uint16_t home;              /* the cell where ghosts come back, 0: not set */
    uint16_t rnd;
    uint8_t target, target_colour;

    actor_t pac;                /* only frame and height */
    actor_t ghost[GHOSTS];
    actor_t item[PILLS + 1];
    ghost_t mind[GHOSTS];
    thing_t thing[THINGS];
} game_t;

/* Tables from the player's file. tables_take copies them. */
typedef struct {
    uint8_t rounds[LAST_ROUND][8];
    uint8_t jump[24];
    uint8_t walk[8];
    uint8_t places[4][16];
    uint8_t targets[LAST_ROUND][6];
    uint8_t born[11];
    uint16_t scores[11];
    uint16_t ghost_start[4][2]; /* x, y, for each maze */
    uint16_t start[4][4];       /* the view, then the item */
    uint8_t eyes[4], side[4], blue[4], jumper[4], looks[4];     /* first frames, by direction */
    uint8_t noise[1032];        /* the bytes that it takes its random bits from */
} tables_t;

extern game_t g;
extern tables_t t;
/* 64 x 64 characters, and 64 x 64 ways that the ghosts take. On the Next they
 * are page 11, which is always in MMU slot 3. */
#ifdef __SCCZ80
#error the rules need zsdcc
#endif
#ifdef __SDCC
#define tiles   ((uint8_t *)0x6000)
#define hints ((uint8_t *)0x7000)
#else
extern uint8_t tiles[4096], hints[4096];
#endif

/* From outside. */
uint8_t rnd_r(void);                    /* the R register: 0 to 127 */
void on_pill(uint16_t cell);            /* a pill went from this place in map */
void on_effect(uint8_t n);              /* a sound of the original, 0 to 5 */
void on_target(void);                   /* g.target or its colour changed */
void on_score(void);
void on_extend(void);

/* One pass is rules_move, then rules_step. With PASS_ON, things_set, a picture
 * and rules_after come next. While g.stop is not 0 after rules_after, only
 * rules_step to rules_after run again. */
enum { PASS_ON, PASS_DEAD, PASS_ROUND };
void rules_move(uint8_t keys);
uint8_t rules_step(void);
void rules_after(void);

void score_add(uint16_t points);
void game_new(void);                    /* score and lives */
void round_take(void);                  /* the settings of g.round */
void ghosts_place(const uint16_t *fixed);
void round_place(void);                 /* everything to its start */
void pills_count(void);
void things_set(void);                  /* g.thing from the places */

#endif
