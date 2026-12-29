/* The player for the original's music. It reads tunes, patterns, voices and
 * notes from the player's file; docs/map.md has the format. */
#ifndef MUSIC_H
#define MUSIC_H

#include <stdint.h>

#define TUNE_BLOCK      0       /* mazes 1 and 3 */
#define TUNE_ONCE       1       /* the only one that does not start again */
#define TUNE_PARK       2
#define TUNE_STEPS      3

#define PAGE_TUNES      31      /* the code of this player */
#define PAGE_MUSIC_DATA 53      /* the original's C000 to D193 */
#define MUSIC_LOUD      0x80

void music_start(uint8_t tune);
/* Call it 50 times a second. loud is the highest volume, 0 to 0x80. */
void music_step(uint8_t tune, uint8_t loud);

/* The same for the interrupt, through sp_far8_ptr. */
void *tune_start(void *tune);
void *tune_step(void *tune_and_loud);   /* tune + 256 * loud */

#endif
