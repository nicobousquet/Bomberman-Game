#include "../sources/include/map.h"
#include "../sources/include/monster_ai.h"
#include "../sources/include/pathfinding.h"
#include "../sources/include/monster_node.h"
#include "../sources/include/player.h"
#include "../sources/include/cell_types.h"
#include "../sources/include/direction.h"
#include "../sources/include/timer.h"
#include "test_framework.h"
#include <stdlib.h>

#define FIX "fixtures/empty7.map"

static int manhattan(int ax, int ay, int bx, int by) {
    return abs(ax - bx) + abs(ay - by);
}

/* Make the monster's movement timer elapsed so the next move is taken now. */
static void force_ready(struct monster_node *m) {
    timer_set_start_time(monster_node_get_timer(m), -100000);
}

static void test_bfs_chaser_steps_closer(void) {
    struct map *m = map_new(FIX);
    struct player *p = player_new(0, 3, 5);
    struct monster_node *mon = monster_node_new(6, 3, BFS_STRATEGY);
    map_add_monster_node(m, mon);

    int before = manhattan(6, 3, 0, 3);
    force_ready(mon);
    monster_ai_move_chaser(m, mon, p);
    int after = manhattan(monster_node_get_x(mon), monster_node_get_y(mon), 0, 3);

    CHECK_INT_EQ(after, before - 1, "BFS chaser steps one cell closer to the player");

    player_free(p);
    map_free(m);
}

static void test_guard_chases_when_player_is_near(void) {
    struct map *m = map_new(FIX);
    struct player *p = player_new(2, 4, 5);
    struct monster_node *g = monster_node_new(2, 2, GUARD_STRATEGY); /* home (2,2) */
    map_add_monster_node(m, g);

    int before = manhattan(2, 2, 2, 4); /* 2, within aggro radius */
    force_ready(g);
    monster_ai_move_guard(m, g, p);
    int after = manhattan(monster_node_get_x(g), monster_node_get_y(g), 2, 4);

    CHECK_INT_EQ(after, before - 1, "guard steps toward the player when near");

    player_free(p);
    map_free(m);
}

static void test_guard_leashes_home_when_player_is_far(void) {
    struct map *m = map_new(FIX);
    struct player *p = player_new(6, 6, 5); /* far from both guard and its home */
    struct monster_node *g = monster_node_new(1, 1, GUARD_STRATEGY); /* home (1,1) */
    /* Displace the guard away from its home so it must walk back. */
    monster_node_set_x(g, 3);
    monster_node_set_y(g, 1);
    map_add_monster_node(m, g);

    int before = manhattan(3, 1, 1, 1); /* distance to home = 2 */
    force_ready(g);
    monster_ai_move_guard(m, g, p);
    int after = manhattan(monster_node_get_x(g), monster_node_get_y(g), 1, 1);

    CHECK_INT_EQ(after, before - 1, "guard walks back toward home when player is far");

    player_free(p);
    map_free(m);
}

static void test_random_monster_steps_to_adjacent_cell(void) {
    struct map *m = map_new(FIX);
    struct player *p = player_new(0, 0, 5);          /* player kept out of the way */
    struct monster_node *mon = monster_node_new(3, 3, RANDOM_STRATEGY);
    map_add_monster_node(m, mon);

    force_ready(mon);
    monster_ai_move_random(m, mon, p);
    int d = manhattan(3, 3, monster_node_get_x(mon), monster_node_get_y(mon));

    CHECK_INT_EQ(d, 1, "random monster steps to an adjacent free cell");

    player_free(p);
    map_free(m);
}

static void test_monster_can_move_rules(void) {
    struct map *m = map_new(FIX);
    struct player *p = player_new(0, 0, 5);
    struct monster_node *mon = monster_node_new(3, 3, RANDOM_STRATEGY);
    map_add_monster_node(m, mon);

    CHECK_INT_EQ(monster_ai_can_move(m, mon, NORTH), 1, "can move into an empty cell");

    map_set_cell_value(m, 3, 2, CELL_BOX);
    CHECK_INT_EQ(monster_ai_can_move(m, mon, NORTH), 0, "a box blocks the monster");
    map_set_cell_value(m, 4, 3, CELL_SCENERY | SCENERY_STONE);
    CHECK_INT_EQ(monster_ai_can_move(m, mon, EAST), 0, "scenery blocks the monster");

    struct monster_node *edge = monster_node_new(0, 3, RANDOM_STRATEGY);
    map_add_monster_node(m, edge);
    CHECK_INT_EQ(monster_ai_can_move(m, edge, WEST), 0, "the border blocks the monster");

    player_free(p);
    map_free(m);
}

static void test_monster_meeting_player_costs_a_life(void) {
    struct map *m = map_new(FIX);
    struct player *p = player_new(3, 4, 5);
    struct monster_node *mon = monster_node_new(3, 3, RANDOM_STRATEGY);
    map_add_monster_node(m, mon);

    /* The player sits just south of the monster. */
    CHECK_INT_EQ(monster_ai_will_meet_player(mon, p, SOUTH), 1, "monster detects the player ahead");
    CHECK_INT_EQ(monster_ai_will_meet_player(mon, p, NORTH), 0, "no player to the north");

    int lives = player_get_num_lives(p);
    monster_ai_attack_player(mon, p, SOUTH);
    CHECK_INT_EQ(player_get_num_lives(p), lives - 1, "meeting the player costs a life");

    player_free(p);
    map_free(m);
}

/* ---- characterization: the BFS refactoring must not change these ---- */

static void test_bfs_tie_break_in_open_field(void) {
    /* Several shortest paths exist: the current choice is to go east first. */
    struct map *m = map_new(FIX);
    struct player *p = player_new(3, 3, 5);
    struct monster_node *mon = monster_node_new(1, 1, BFS_STRATEGY);
    map_add_monster_node(m, mon);

    force_ready(mon);
    monster_ai_move_chaser(m, mon, p);

    CHECK_INT_EQ(monster_node_get_x(mon), 2, "tie broken towards the east (x)");
    CHECK_INT_EQ(monster_node_get_y(mon), 1, "tie broken towards the east (y)");

    player_free(p);
    map_free(m);
}

static void test_bfs_goes_around_a_wall(void) {
    /* Wall on column 3 except at the bottom row: the only way is via (3,6). */
    struct map *m = map_new(FIX);
    for (int y = 0; y < 6; y++) {
        map_set_cell_value(m, 3, y, CELL_SCENERY | SCENERY_STONE);
    }
    struct player *p = player_new(5, 1, 5);
    struct monster_node *mon = monster_node_new(1, 1, BFS_STRATEGY);
    map_add_monster_node(m, mon);

    for (int step = 0; step < 14 && !(monster_node_get_x(mon) == 3 && monster_node_get_y(mon) == 6); step++) {
        force_ready(mon);
        monster_ai_move_chaser(m, mon, p);
    }

    CHECK_INT_EQ(monster_node_get_x(mon), 3, "the chaser reaches the gap in the wall (x)");
    CHECK_INT_EQ(monster_node_get_y(mon), 6, "the chaser reaches the gap in the wall (y)");

    player_free(p);
    map_free(m);
}

static void test_bfs_unreachable_player_falls_back_to_random(void) {
    struct map *m = map_new(FIX);
    /* Player walled in at (5,5). */
    map_set_cell_value(m, 4, 5, CELL_SCENERY | SCENERY_STONE);
    map_set_cell_value(m, 6, 5, CELL_SCENERY | SCENERY_STONE);
    map_set_cell_value(m, 5, 4, CELL_SCENERY | SCENERY_STONE);
    map_set_cell_value(m, 5, 6, CELL_SCENERY | SCENERY_STONE);
    struct player *p = player_new(5, 5, 5);
    struct monster_node *mon = monster_node_new(1, 1, BFS_STRATEGY);
    map_add_monster_node(m, mon);

    force_ready(mon);
    monster_ai_move_chaser(m, mon, p);

    CHECK_INT_EQ(manhattan(monster_node_get_x(mon), monster_node_get_y(mon), 1, 1), 1,
                 "unreachable player: the monster wanders one cell");

    player_free(p);
    map_free(m);
}

/* ---- the chaser must not recompute its path on every frame ---- */

static void test_blocked_chaser_waits_before_retrying(void) {
    /* Corridor on row 3; another monster stands in the way. */
    struct map *m = map_new(FIX);
    for (int x = 0; x < 7; x++) {
        map_set_cell_value(m, x, 2, CELL_SCENERY | SCENERY_STONE);
        map_set_cell_value(m, x, 4, CELL_SCENERY | SCENERY_STONE);
    }
    struct player *p = player_new(5, 3, 5);
    struct monster_node *chaser = monster_node_new(1, 3, BFS_STRATEGY);
    map_add_monster_node(m, chaser);
    map_add_monster_node(m, monster_node_new(2, 3, RANDOM_STRATEGY));

    force_ready(chaser);
    monster_ai_move_chaser(m, chaser, p);

    CHECK_INT_EQ(monster_node_get_x(chaser), 1, "the blocked chaser stays put");
    timer_update(monster_node_get_timer(chaser));
    CHECK_INT_EQ(timer_is_over(monster_node_get_timer(chaser)), 0,
                 "the blocked chaser waits a move period before searching again");

    player_free(p);
    map_free(m);
}

/* ---- pathfinding on its own ---- */

static void test_pathfinding_first_step(void) {
    struct map *m = map_new(FIX);
    enum direction step = NORTH;

    CHECK_INT_EQ(pathfinding_first_step(m, 1, 1, 1, 1, &step), PATH_ALREADY_THERE, "start and target are the same cell");
    CHECK_INT_EQ(pathfinding_first_step(m, 1, 1, 1, 4, &step), PATH_FOUND, "an open target is reachable");
    CHECK_INT_EQ(step, SOUTH, "the first step goes towards the target");

    /* Target walled in at (5,5). */
    map_set_cell_value(m, 4, 5, CELL_SCENERY | SCENERY_STONE);
    map_set_cell_value(m, 6, 5, CELL_SCENERY | SCENERY_STONE);
    map_set_cell_value(m, 5, 4, CELL_SCENERY | SCENERY_STONE);
    map_set_cell_value(m, 5, 6, CELL_SCENERY | SCENERY_STONE);
    step = NORTH;
    CHECK_INT_EQ(pathfinding_first_step(m, 1, 1, 5, 5, &step), PATH_NONE, "a walled-in target is unreachable");
    CHECK_INT_EQ(step, NORTH, "no step is given when there is no path");

    map_free(m);
}

/* ---- every monster plays its own strategy ---- */

static void test_update_moves_each_monster_by_its_strategy(void) {
    struct map *m = map_new(FIX);
    struct player *p = player_new(0, 3, 5);
    struct monster_node *chaser = monster_node_new(6, 3, BFS_STRATEGY);
    struct monster_node *wanderer = monster_node_new(3, 6, RANDOM_STRATEGY);
    map_add_monster_node(m, chaser);
    map_add_monster_node(m, wanderer);

    force_ready(chaser);
    force_ready(wanderer);
    monster_ai_update(m, p);

    CHECK_INT_EQ(manhattan(monster_node_get_x(chaser), monster_node_get_y(chaser), 0, 3), 5,
                 "the chaser stepped towards the player");
    CHECK_INT_EQ(manhattan(monster_node_get_x(wanderer), monster_node_get_y(wanderer), 3, 6), 1,
                 "the wanderer stepped to a neighbouring cell");

    player_free(p);
    map_free(m);
}

void suite_monster_ai(void) {
    test_pathfinding_first_step();
    test_update_moves_each_monster_by_its_strategy();
    test_bfs_chaser_steps_closer();
    test_guard_chases_when_player_is_near();
    test_guard_leashes_home_when_player_is_far();
    test_random_monster_steps_to_adjacent_cell();
    test_monster_can_move_rules();
    test_monster_meeting_player_costs_a_life();
    test_bfs_tie_break_in_open_field();
    test_bfs_goes_around_a_wall();
    test_bfs_unreachable_player_falls_back_to_random();
    test_blocked_chaser_waits_before_retrying();
}
