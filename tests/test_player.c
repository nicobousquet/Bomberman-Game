#include "../sources/include/player.h"
#include "../sources/include/constant.h"
#include "../sources/include/cell_types.h"
#include "../sources/include/events.h"
#include "test_framework.h"

void suite_player(void) {
    struct player *p = player_new(3, 5, 7);

    /* Initial state set by player_new. */
    CHECK_INT_EQ(player_get_x(p), 3, "initial x");
    CHECK_INT_EQ(player_get_y(p), 5, "initial y");
    CHECK_INT_EQ(player_get_num_bomb(p), 7, "initial bombs");
    CHECK_INT_EQ(player_get_num_lives(p), 3, "initial lives");
    CHECK_INT_EQ(player_get_range_bombs(p), 1, "initial range");
    CHECK_INT_EQ(player_get_num_keys(p), 0, "initial keys");
    CHECK_INT_EQ(player_get_direction(p), NORTH, "initial direction is north");

    /* Bomb count is clamped to [0, NUM_BOMBS_MAX]. */
    player_inc_num_bomb(p);
    player_inc_num_bomb(p);
    CHECK_INT_EQ(player_get_num_bomb(p), 9, "bombs capped at NUM_BOMBS_MAX");
    player_inc_num_bomb(p);
    CHECK_INT_EQ(player_get_num_bomb(p), NUM_BOMBS_MAX, "bombs do not exceed max");
    player_set_num_bombs(p, 0);
    player_dec_num_bomb(p);
    CHECK_INT_EQ(player_get_num_bomb(p), 0, "bombs floored at 0");
    player_set_num_bombs(p, 20);
    CHECK_INT_EQ(player_get_num_bomb(p), 0, "out-of-range set is ignored");

    /* Range is clamped to [1, RANGE_BOMBS_MAX]. */
    player_dec_range_bombs(p);
    CHECK_INT_EQ(player_get_range_bombs(p), 1, "range floored at 1");
    for (int i = 0; i < 20; i++) {
        player_inc_range_bombs(p);
    }
    CHECK_INT_EQ(player_get_range_bombs(p), RANGE_BOMBS_MAX, "range capped at max");

    /* Keys clamped to [0, NUM_KEYS_MAX]. */
    player_inc_num_keys(p);
    player_inc_num_keys(p);
    CHECK_INT_EQ(player_get_num_keys(p), 2, "keys incremented");
    player_dec_num_keys(p);
    player_dec_num_keys(p);
    player_dec_num_keys(p);
    CHECK_INT_EQ(player_get_num_keys(p), 0, "keys floored at 0");

    /* Bonuses apply the right effect. */
    player_set_num_bombs(p, 4);
    player_get_bonus(p, BONUS_BOMB_NB_INC);
    CHECK_INT_EQ(player_get_num_bomb(p), 5, "BONUS_BOMB_NB_INC adds a bomb");
    player_get_bonus(p, BONUS_BOMB_NB_DEC);
    CHECK_INT_EQ(player_get_num_bomb(p), 4, "BONUS_BOMB_NB_DEC removes a bomb");

    /* The malus never leaves the player with less than one bomb. */
    player_set_num_bombs(p, 1);
    player_get_bonus(p, BONUS_BOMB_NB_DEC);
    CHECK_INT_EQ(player_get_num_bomb(p), 1, "BONUS_BOMB_NB_DEC keeps at least one bomb");
    player_set_num_bombs(p, 4);

    int lives_before = player_get_num_lives(p);
    player_get_bonus(p, BONUS_LIFE);
    CHECK_INT_EQ(player_get_num_lives(p), lives_before + 1, "BONUS_LIFE adds a life");

    /* Losing a life is gated by the invincibility timer. */
    int lives = player_get_num_lives(p);
    events_clear();
    player_dec_num_lives(p);
    CHECK_INT_EQ(player_get_num_lives(p), lives - 1, "first hit removes a life");
    CHECK_INT_EQ(events_take(EVENT_PLAYER_HIT), 1, "the hit is reported");
    player_dec_num_lives(p);
    CHECK_INT_EQ(player_get_num_lives(p), lives - 1,
                 "immediate second hit is blocked by invincibility");
    CHECK_INT_EQ(events_take(EVENT_PLAYER_HIT), 0, "a blocked hit is not reported");

    player_free(p);
}
