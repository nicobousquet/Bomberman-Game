#include "../sources/include/player.h"
#include "../sources/include/bomb_node.h"
#include "../sources/include/monster_node.h"
#include "../sources/include/timer.h"
#include "../sources/include/cell_types.h"
#include "../sources/include/direction.h"
#include "../sources/include/map.h"
#include "test_framework.h"
#include <stdio.h>

#define FIX_MAP "fixtures/empty7.map"

/* ---- helpers to damage a serialized record ---- */

static long file_length(FILE *f) {
    fseek(f, 0, SEEK_END);
    long length = ftell(f);
    rewind(f);
    return length;
}

/* New temp file holding the first `length` bytes of src, rewound. */
static FILE *truncated_copy(FILE *src, long length) {
    FILE *dst = tmpfile();

    rewind(src);
    for (long i = 0; i < length; i++) {
        fputc(fgetc(src), dst);
    }

    rewind(src);
    rewind(dst);
    return dst;
}

/* Overwrites the int stored at `offset`, then rewinds. */
static void patch_int(FILE *f, long offset, int value) {
    fseek(f, offset, SEEK_SET);
    fwrite(&value, sizeof(value), 1, f);
    rewind(f);
}

/* Each reader below returns 1 if it accepted the data (and frees it). */
static int accepts_timer(FILE *f) {
    struct timer *t = timer_read(f);
    if (t) timer_free(t);
    return t != NULL;
}

static int accepts_player(FILE *f) {
    struct player *p = player_read(f);
    if (p) player_free(p);
    return p != NULL;
}

static int accepts_bomb(FILE *f) {
    struct bomb_node *b = bomb_node_read(f);
    if (b) bomb_node_free(b);
    return b != NULL;
}

static int accepts_monster(FILE *f) {
    struct monster_node *m = monster_node_read(f);
    if (m) monster_node_free(m);
    return m != NULL;
}

static int accepts_map(FILE *f) {
    struct map *m = map_read(f);
    if (m) map_free(m);
    return m != NULL;
}

/* The full record must be accepted, and every truncated prefix rejected. */
static void check_truncations(FILE *full, int (*accepts)(FILE *), const char *what) {
    long length = file_length(full);
    int rejected = 0;

    for (long cut = 0; cut < length; cut++) {
        FILE *f = truncated_copy(full, cut);
        rejected += !accepts(f);
        fclose(f);
    }

    CHECK_INT_EQ(rejected, length, what);
    CHECK_INT_EQ(accepts(full), 1, "the complete record is still accepted");
    rewind(full);
}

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
    bomb_node_set_direction_range(b, EAST, 2); /* a blast never exceeds the bomb's range (3) */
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
    CHECK_INT_EQ(bomb_node_get_direction_range(b2, EAST), 2, "bomb east range survives");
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

/* Field offsets in the records written by the *_write functions (ints). */
#define PLAYER_DIRECTION_OFFSET 8
#define PLAYER_RANGE_OFFSET 16
#define PLAYER_LIVES_OFFSET 20
#define BOMB_STATE_OFFSET 8
#define BOMB_RANGE_OFFSET 12
#define MONSTER_STRATEGY_OFFSET 20
#define MAP_WIDTH_OFFSET 0
#define MAP_HEIGHT_OFFSET 4
#define MAP_FIRST_CELL_OFFSET 8

static void test_truncated_records_are_rejected(void) {
    FILE *f = tmpfile();
    struct timer *t = timer_new();
    timer_write(t, f);
    check_truncations(f, accepts_timer, "every truncated timer is rejected");
    timer_free(t);
    fclose(f);

    f = tmpfile();
    struct player *p = player_new(2, 3, 4);
    player_write(p, f);
    check_truncations(f, accepts_player, "every truncated player is rejected");
    player_free(p);
    fclose(f);

    f = tmpfile();
    struct bomb_node *b = bomb_node_new(1, 1, 2);
    bomb_node_write(b, f);
    check_truncations(f, accepts_bomb, "every truncated bomb is rejected");
    bomb_node_free(b);
    fclose(f);

    f = tmpfile();
    struct monster_node *m = monster_node_new(1, 1, GUARD_STRATEGY);
    monster_node_write(m, f);
    check_truncations(f, accepts_monster, "every truncated monster is rejected");
    monster_node_free(m);
    fclose(f);

    f = tmpfile();
    struct map *map = map_new(FIX_MAP);
    map_add_bomb_node(map, bomb_node_new(2, 2, 1));
    map_add_monster_node(map, monster_node_new(4, 4, RANDOM_STRATEGY));
    map_write(map, f);
    check_truncations(f, accepts_map, "every truncated map is rejected");
    map_free(map);
    fclose(f);
}

static void test_out_of_range_values_are_rejected(void) {
    struct player *p = player_new(2, 3, 4);
    FILE *f = tmpfile();
    player_write(p, f);
    player_free(p);

    patch_int(f, PLAYER_DIRECTION_OFFSET, 7);
    CHECK_INT_EQ(accepts_player(f), 0, "unknown player direction is rejected");
    patch_int(f, PLAYER_DIRECTION_OFFSET, EAST);
    patch_int(f, PLAYER_RANGE_OFFSET, 0);
    CHECK_INT_EQ(accepts_player(f), 0, "null bomb range is rejected");
    patch_int(f, PLAYER_RANGE_OFFSET, 1);
    patch_int(f, PLAYER_LIVES_OFFSET, 50);
    CHECK_INT_EQ(accepts_player(f), 0, "too many lives is rejected");
    fclose(f);

    struct bomb_node *b = bomb_node_new(1, 1, 2);
    f = tmpfile();
    bomb_node_write(b, f);
    bomb_node_free(b);

    patch_int(f, BOMB_STATE_OFFSET, 42);
    CHECK_INT_EQ(accepts_bomb(f), 0, "unknown bomb state is rejected");
    patch_int(f, BOMB_STATE_OFFSET, TTL2);
    patch_int(f, BOMB_RANGE_OFFSET, -3);
    CHECK_INT_EQ(accepts_bomb(f), 0, "negative bomb range is rejected");
    fclose(f);

    struct monster_node *m = monster_node_new(1, 1, BFS_STRATEGY);
    f = tmpfile();
    monster_node_write(m, f);
    monster_node_free(m);

    patch_int(f, MONSTER_STRATEGY_OFFSET, 9);
    CHECK_INT_EQ(accepts_monster(f), 0, "unknown monster strategy is rejected");
    fclose(f);

    struct map *map = map_new(FIX_MAP);
    f = tmpfile();
    map_write(map, f);
    map_free(map);

    patch_int(f, MAP_WIDTH_OFFSET, -1);
    CHECK_INT_EQ(accepts_map(f), 0, "negative map width is rejected");
    patch_int(f, MAP_WIDTH_OFFSET, 7);
    patch_int(f, MAP_HEIGHT_OFFSET, 100000);
    CHECK_INT_EQ(accepts_map(f), 0, "huge map height is rejected");
    patch_int(f, MAP_HEIGHT_OFFSET, 7);
    CHECK_INT_EQ(accepts_map(f), 1, "restored map is accepted again");

    unsigned char bad_cell = CELL_BONUS | RANDOM; /* no sprite, no effect */
    fseek(f, MAP_FIRST_CELL_OFFSET, SEEK_SET);
    fwrite(&bad_cell, 1, 1, f);
    rewind(f);
    CHECK_INT_EQ(accepts_map(f), 0, "a meaningless cell value is rejected");
    fclose(f);
}

static void test_items_outside_the_map_are_rejected(void) {
    struct map *map = map_new(FIX_MAP);
    FILE *f = tmpfile();
    map_add_bomb_node(map, bomb_node_new(10, 10, 1)); /* map is 7x7 */
    map_write(map, f);
    rewind(f);
    CHECK_INT_EQ(accepts_map(f), 0, "bomb outside the map is rejected");
    map_free(map);
    fclose(f);

    map = map_new(FIX_MAP);
    f = tmpfile();
    map_add_monster_node(map, monster_node_new(3, -1, RANDOM_STRATEGY));
    map_write(map, f);
    rewind(f);
    CHECK_INT_EQ(accepts_map(f), 0, "monster outside the map is rejected");
    map_free(map);
    fclose(f);
}

void suite_serialization(void) {
    test_timer_roundtrip();
    test_player_roundtrip();
    test_bomb_node_roundtrip();
    test_monster_node_roundtrip();
    test_truncated_records_are_rejected();
    test_out_of_range_values_are_rejected();
    test_items_outside_the_map_are_rejected();
}
