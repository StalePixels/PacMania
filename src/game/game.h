/* The game: what its files share. The code is in bank `game`, and runs with
 * 0xC000 to 0xFFFF as its own bank. It reaches everything else through MMU
 * slots 0 and 1 (what it reads) and 2 (what it writes). See AGENTS.md. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include "../rules/rules.h"
#include "spooge.h"

#define GAME_BANK       12

/* Pages of 8K. gfx/pictures.json has 48 to 63 and the panel. */
#define PAGE_PROGRAM    48      /* the original's 6000 to FFFF */
#define PAGE_L2_A       18
#define PAGE_L2_B       32
#define PAGE_WORLD      64      /* to 95: 512 x 512 pixels, 16 rows in a page */
#define PAGE_SYSVARS    10

/* The view on the screen, and the first pixel of the world in it. */
#define VIEW_X          8
#define VIEW_Y          8
#define VIEW_W          160
#define VIEW_H          176

/* --- main memory (main.c) --------------------------------------------------*/

extern volatile uint8_t frames;         /* counts video frames */
extern uint8_t hz60;
extern pic_t pic_things[4], pic_font, pic_maze[2];
extern uint16_t colours[64];            /* a palette on its way to the hardware */

/* The interrupt plays the music: tune at volume loud. */
extern volatile uint8_t music_on, tune, loud;
extern volatile uint8_t speed;          /* of the CPU, 0 or 3. The interrupt runs at 3 */
void tune_play(uint8_t n);

void *game_run(void);

/* The rules are in bank `rules`. A call for them goes through here. */
#define RULES_BANK      13
enum { R_MOVE, R_STEP, R_AFTER, R_TAKE, R_GHOSTS, R_PLACE, R_COUNT, R_SCORE };
uint8_t rules_call(uint8_t what, uint8_t keys);
void *rules_do(void *what);             /* in the bank: what + 256 * keys */

/* What they report. */
#define NO_EFFECT       0xFF
typedef struct {
    uint16_t pill[4];                   /* places in tiles */
    uint8_t pills, effect, target, score, extend;
} events_t;
extern events_t events;
extern uint16_t fixed[48];              /* the turns that the maze fixes */

/* Bytes of the original's program, by address. */
uint8_t orig(uint16_t address);
void orig_copy(void *to, uint16_t address, uint16_t n);

/* --- view.c ----------------------------------------------------------------*/

extern uint8_t hidden;                  /* first page of the hidden Layer 2 */
void world_build(void);                 /* map, from the maze of the round */
void world_draw(void);                  /* the pixels, from map */
void world_cell(uint16_t cell);         /* one character of map again */
void view_draw(uint16_t x, uint16_t y); /* to the hidden Layer 2 */
void view_show(void);                   /* flips. Right after the frame starts */
void maze_colours(void);

/* --- things.c --------------------------------------------------------------*/

void things_load(void);                 /* the patterns */
void things_show(void);                 /* the sprites, from the places below */
void things_hide(void);
typedef struct { int16_t x, y; uint8_t frame, height, group; } shown_t;
extern shown_t shown[THINGS];

/* --- panel.c: columns and rows of characters of the screen ------------------*/

extern uint8_t text_ink[24], credits_left, text_back;
void ink_all(uint8_t colour);
void view_clear(void);
void char_put(uint8_t col, uint8_t row, uint8_t c, uint8_t colour, uint8_t back);
void text_put(uint16_t a, uint8_t col, uint8_t row);
void text_go_on(uint16_t a, uint8_t marked);        /* after the last text */
void menu_text(uint16_t a, uint8_t col, uint8_t row, uint8_t marked);
uint8_t text_row(void);
uint8_t text_col(void);
void number_put(uint32_t n, uint8_t col, uint8_t row, uint8_t colour);
void tile_put(uint8_t col, uint8_t row, uint8_t c, uint8_t dim);
void box_fill(uint8_t col, uint8_t row, uint8_t w, uint8_t h, uint8_t colour);
void box_line(uint8_t col, uint8_t row);
void box_part(uint8_t col, uint8_t row, uint8_t n);
void score_show(void);
void credits_show(void);
void lives_show(void);
void target_show(void);
void target_step(uint8_t passed);
void message(uint16_t a);

/* --- front.c ---------------------------------------------------------------*/

extern uint8_t first_round;
uint8_t keys_read(void);
uint8_t music_key(void);
void frames_wait(uint8_t n);
void scores_take(void);
void score_enter(void);
void title(void);
void scene(void);
void round_done(uint8_t new_maze);
void game_over(void);
void game_done(void);

/* --- effects.c -------------------------------------------------------------*/

extern uint8_t stopped;                 /* an effect took time */
void effect(uint8_t n);
void click(uint8_t blue);

#endif
