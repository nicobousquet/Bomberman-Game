#include "../sources/include/player.h"
#include "../sources/include/bomb_node.h"
#include "../sources/include/monster_node.h"
#include "../sources/include/timer.h"
#include "../sources/include/cell_types.h"
#include "../sources/include/direction.h"
#include "test_framework.h"
#include <stdio.h>

/* Round-trip serialization: write to a temp file, rewind, read back, compare.
 * This guards the "no raw pointers on disk" fix (bug #3). */

static void test_timer_roundtrip(void) {
    struct timer *t = timer_new();
    timer_start(t, 1234);

    FILE *f = tmpfile();
    CHECK(f != NULL, "tmpfile created for timer");
    timer_write(t, f);
    rewind(f);
    struct timer *t2 = timer_read(f);
    fclose(f);

    CHECK_INT_EQ(timer_get_duration(t2), 1234, "timer duration survives round-trip");

    timer_free(t);
    timer_free(t2);
}

static void test_player_roundtrip(void) {
    struct player *p = player_new(3, 5, 7);
    player_inc_num_keys(p);
    player_inc_num_keys(p);
    player_inc_range_bombs(p);
    player_set_direction(p, EAST);

    FILE *f = tmpfile();
    CHECK(f != NULL, "tmpfile created for player");
    player_write(p, f);
    rewind(f);
    struct player *p2 = player_read(f);
    fclose(f);

    CHECK_INT_EQ(player_get_x(p2), 3, "player x survives");
    CHECK_INT_EQ(player_get_y(p2), 5, "player y survives");
    CHECK_INT_EQ(player_get_num_bomb(p2), 7, "player bombs survive");
    CHECK_INT_EQ(player_get_num_keys(p2), 2, "player keys survive");
    CHECK_INT_EQ(player_get_range_bombs(p2), 2, "player range survives");
    CHECK_INT_EQ(player_get_num_lives(p2), 3, "player lives survive");
    CHECK_INT_EQ(player_get_direction(p2), EAST, "player direction survives");

    player_free(p);
    player_free(p2);
}

static void test_bomb_node_roundtrip(void) {
    struct bomb_node *b = bomb_node_new(4, 6, 3);
    bomb_node_set_state(b, TTL2);
    bomb_node_set_direction_range(b, EAST, 5);
    bomb_node_set_player_owned(b, 1);

    FILE *f = tmpfile();
    CHECK(f != NULL, "tmpfile created for bomb_node");
    bomb_node_write(b, f);
    rewind(f);
    struct bomb_node *b2 = bomb_node_read(f);
    fclose(f);

    CHECK_INT_EQ(bomb_node_get_x(b2), 4, "bomb x survives");
    CHECK_INT_EQ(bomb_node_get_y(b2), 6, "bomb y survives");
    CHECK_INT_EQ(bomb_node_get_state(b2), TTL2, "bomb state survives");
    CHECK_INT_EQ(bomb_node_get_direction_range(b2, EAST), 5, "bomb east range survives");
    CHECK_INT_EQ(bomb_node_get_range(b2), 3, "bomb placement range survives");
    CHECK_INT_EQ(bomb_node_is_player_owned(b2), 1, "bomb ownership survives");
    CHECK(bomb_node_get_next(b2) == NULL, "read bomb has null next");

    bomb_node_free(b);
    bomb_node_free(b2);
}

static void test_monster_node_roundtrip(void) {
    struct monster_node *m = monster_node_new(2, 8, BFS_STRATEGY);
    monster_node_set_direction(m, SOUTH);

    FILE *f = tmpfile();
    CHECK(f != NULL, "tmpfile created for monster_node");
    monster_node_write(m, f);
    rewind(f);
    struct monster_node *m2 = monster_node_read(f);
    fclose(f);

    CHECK_INT_EQ(monster_node_get_x(m2), 2, "monster x survives");
    CHECK_INT_EQ(monster_node_get_y(m2), 8, "monster y survives");
    CHECK_INT_EQ(monster_node_get_strategy(m2), BFS_STRATEGY, "monster strategy survives");
    CHECK_INT_EQ(monster_node_get_home_x(m2), 2, "monster home x survives");
    CHECK_INT_EQ(monster_node_get_home_y(m2), 8, "monster home y survives");
    CHECK_INT_EQ(monster_node_get_direction(m2), SOUTH, "monster direction survives");
    CHECK(monster_node_get_next(m2) == NULL, "read monster has null next");

    monster_node_free(m);
    monster_node_free(m2);
}

void suite_serialization(void) {
    test_timer_roundtrip();
    test_player_roundtrip();
    test_bomb_node_roundtrip();
    test_monster_node_roundtrip();
}
