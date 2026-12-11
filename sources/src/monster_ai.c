// How monsters move: the rules of a monster's step, and its three strategies
// (random wandering, chasing the player, guarding a spot).
#include "../include/monster_ai.h"
#include "../include/pathfinding.h"
#include "../include/constant.h"
#include <assert.h>
#include <stdlib.h>

/** @brief A monster strategy: decides and plays the monster's next step. */
typedef void (*monster_strategy)(struct map *map, struct monster_node *monster, struct player *player);

int monster_ai_can_move(struct map *map, struct monster_node *monster, enum direction direction) {
    assert(map);
    assert(monster);

    int x = direction_get_x(direction, monster_node_get_x(monster), 1);
    int y = direction_get_y(direction, monster_node_get_y(monster), 1);

    if (!map_is_inside(map, x, y)) {
        return 0;
    }

    if (map_get_monster_at(map, x, y) != NULL) {
        return 0;
    }

    switch (cell_get_type(map_get_cell_value(map, x, y))) {

        case CELL_SCENERY:
        case CELL_BOMB:
        case CELL_DOOR:
        case CELL_BOX:
            return 0;

        default:
            return 1;
    }
}

int monster_ai_will_meet_player(struct monster_node *monster, struct player *player, enum direction direction) {
    assert(player);
    assert(monster);

    if (direction_get_x(direction, monster_node_get_x(monster), 1) == player_get_x(player) && direction_get_y(direction, monster_node_get_y(monster), 1) == player_get_y(player)) {
        return 1;
    }

    return 0;
}

void monster_ai_attack_player(struct monster_node *monster, struct player *player, enum direction direction) {
    assert(monster);
    assert(player);

    monster_node_set_direction(monster, direction);

    player_dec_num_lives(player);

    timer_start(monster_node_get_timer(monster), DURATION_MONSTER_MOVE);
}

// Steps in the direction, or attacks the player standing there.
static void step_or_attack(struct monster_node *monster, struct player *player, enum direction direction) {
    if (monster_ai_will_meet_player(monster, player, direction)) {
        monster_ai_attack_player(monster, player, direction);
    } else {
        monster_node_move(monster, direction);
    }
}

void monster_ai_move_random(struct map *map, struct monster_node *monster, struct player *player) {
    assert(map);
    assert(monster);
    assert(player);

    timer_update(monster_node_get_timer(monster));

    if (timer_is_over(monster_node_get_timer(monster)) == 0) {
        return;
    }

    // Try the directions in a random order until one is possible.
    int visited_directions[NUM_DIRECTIONS] = {0, 0, 0, 0};

    while (visited_directions[NORTH] != 1 || visited_directions[SOUTH] != 1 || visited_directions[EAST] != 1 || visited_directions[WEST] != 1) {
        enum direction directions[NUM_DIRECTIONS] = {NORTH, SOUTH, EAST, WEST};
        enum direction direction = directions[rand() % NUM_DIRECTIONS];

        if (visited_directions[direction] == 1) {
            continue;
        }

        if (monster_ai_can_move(map, monster, direction)) {
            step_or_attack(monster, player, direction);
            return;
        }

        visited_directions[direction] = 1;
    }
}

// Moves the monster one step along a shortest path to (target_x, target_y),
// attacking the player if they stand on that step. Returns 1 if the target is
// reachable (the monster moved, attacked, was blocked by another monster, or
// was already there), 0 if it is unreachable.
static int step_toward(struct map *map, struct monster_node *monster, struct player *player, int target_x, int target_y) {
    enum direction next_dir = NORTH;
    enum path_result result = pathfinding_first_step(map, monster_node_get_x(monster), monster_node_get_y(monster), target_x, target_y, &next_dir);

    if (result == PATH_NONE) {
        return 0;
    }

    // Other monsters are not obstacles for the search: check them now.
    if (result == PATH_FOUND && monster_ai_can_move(map, monster, next_dir)) {
        step_or_attack(monster, player, next_dir);
    }

    return 1;
}

void monster_ai_move_chaser(struct map *map, struct monster_node *monster, struct player *player) {
    assert(map);
    assert(player);

    timer_update(monster_node_get_timer(monster));

    if (timer_is_over(monster_node_get_timer(monster)) == 0) {
        return;
    }

    // Chase the player; if unreachable, fall back to random wandering.
    if (!step_toward(map, monster, player, player_get_x(player), player_get_y(player))) {
        monster_ai_move_random(map, monster, player);
    }

    // One decision per movement period, even when the monster could not move
    // (blocked by another monster, or no way out): never search every frame.
    timer_start(monster_node_get_timer(monster), DURATION_MONSTER_MOVE);
}

void monster_ai_move_guard(struct map *map, struct monster_node *monster, struct player *player) {
    assert(map);
    assert(player);

    timer_update(monster_node_get_timer(monster));

    if (timer_is_over(monster_node_get_timer(monster)) == 0) {
        return;
    }

    int monster_x = monster_node_get_x(monster);
    int monster_y = monster_node_get_y(monster);
    int home_x = monster_node_get_home_x(monster);
    int home_y = monster_node_get_home_y(monster);
    int px = player_get_x(player);
    int py = player_get_y(player);

    int dist_to_guard = abs(px - monster_x) + abs(py - monster_y);
    int dist_to_home = abs(px - home_x) + abs(py - home_y);

    // Aggro: chase if the player is close to the guard, or is threatening the
    // guarded spot (close to the home anchor). Otherwise, leash back home.
    int target_x = home_x;
    int target_y = home_y;

    if (dist_to_guard <= GUARD_AGGRO_RADIUS || dist_to_home <= GUARD_PROTECT_RADIUS) {
        target_x = px;
        target_y = py;
    }

    step_toward(map, monster, player, target_x, target_y);

    // Throttle to one decision per movement period, even when holding position
    // (already home or target unreachable), to avoid recomputing every frame.
    timer_start(monster_node_get_timer(monster), DURATION_MONSTER_MOVE);
}

/** @brief The strategy played by each kind of monster. */
static const monster_strategy STRATEGIES[] = {
    [RANDOM_STRATEGY] = monster_ai_move_random,
    [BFS_STRATEGY] = monster_ai_move_chaser,
    [GUARD_STRATEGY] = monster_ai_move_guard
};

#define NUM_STRATEGIES ((int) (sizeof(STRATEGIES) / sizeof(STRATEGIES[0])))

void monster_ai_update(struct map *map, struct player *player) {
    assert(map);
    assert(player);

    for (struct monster_node *current = map_get_monster_head(map); current != NULL; current = monster_node_get_next(current)) {
        int strategy = monster_node_get_strategy(current);

        // An unknown strategy chases the player, as the game always did.
        if (strategy < 0 || strategy >= NUM_STRATEGIES) {
            strategy = BFS_STRATEGY;
        }

        STRATEGIES[strategy](map, current, player);
    }
}
