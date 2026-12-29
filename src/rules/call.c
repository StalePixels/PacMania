/* The way into the bank of the rules, for rules_call in main memory. */
#include "rules.h"
#include "../game/game.h"

void *rules_do(void *what)
{
    uint16_t w = (uint16_t)what;
    uint8_t r = 0;

    switch ((uint8_t)w) {
    case R_MOVE: rules_move(w >> 8); break;
    case R_STEP: r = rules_step(); break;
    case R_AFTER: things_set(); rules_after(); break;
    case R_TAKE: round_take(); break;
    case R_GHOSTS: ghosts_place(fixed); break;
    case R_PLACE: round_place(); break;
    case R_COUNT: pills_count(); break;
    case R_SCORE: score_add(5000); break;
    }
    return (void *)(uint16_t)r;
}
