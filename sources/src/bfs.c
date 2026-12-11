#include "../include/bfs.h"
#include "../include/random.h"
#include "../include/constant.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

/**
 * @brief Order in which the neighbours of a cell are explored. Among several
 * shortest paths, it decides which one the monster takes, so it must stay
 * stable (it matches the adjacency lists of the former graph implementation).
 */
static const enum direction NEIGHBOR_ORDER[NUM_DIRECTIONS] = {WEST, EAST, SOUTH, NORTH};

/** @brief Marks a cell the search has not reached yet. */
#define NOT_VISITED (-1)

enum path_result {
    PATH_NONE,          /**< The target cannot be reached. */
    PATH_ALREADY_THERE, /**< The start cell is the target. */
    PATH_FOUND          /**< A path exists: its first step is given. */
};

static int is_obstacle(struct map *map, int x, int y) {
    assert(map);

    if (!map_is_inside(map, x, y)) {
        return 1;
    }

    switch (map_get_cell_value(map, x, y) & 0xf0) {
        case CELL_SCENERY:
        case CELL_DOOR:
        case CELL_BOX:
        case CELL_BOMB:
            return 1;

        default:
            return 0;
    }
}

static int *alloc_cells(int num_cells) {
    int *cells = malloc(num_cells * sizeof(int));

    if (!cells) {
        fprintf(stderr, "Malloc failed line %d, file %s\n", __LINE__, __FILE__);
        exit(EXIT_FAILURE);
    }

    return cells;
}

// Breadth-first search over the grid, from `start` until `target` is reached.
// Every step costs 1, so a FIFO queue visits cells by increasing distance and
// the first time a cell is reached is through a shortest path. Fills
// `previous` (cell index -> the cell it was reached from, NOT_VISITED if
// unreached; the start points to itself).
static void search(struct map *map, int start, int target, int *previous) {
    int width = map_get_width(map);
    int num_cells = width * map_get_height(map);
    int *queue = alloc_cells(num_cells);
    int head = 0;
    int tail = 0;

    for (int i = 0; i < num_cells; i++) {
        previous[i] = NOT_VISITED;
    }

    previous[start] = start;
    queue[tail++] = start;

    while (head < tail) {
        int current = queue[head++];

        if (current == target) {
            break;
        }

        for (int d = 0; d < NUM_DIRECTIONS; d++) {
            int x = direction_get_x(NEIGHBOR_ORDER[d], current % width, 1);
            int y = direction_get_y(NEIGHBOR_ORDER[d], current / width, 1);

            if (is_obstacle(map, x, y)) {
                continue;
            }

            int neighbor = x + y * width;

            if (previous[neighbor] == NOT_VISITED) {
                previous[neighbor] = current;
                queue[tail++] = neighbor;
            }
        }
    }

    free(queue);
}

// Finds the first step of a shortest path from (start_x, start_y) to
// (target_x, target_y), moving only through cells that are not obstacles.
static enum path_result find_first_step(struct map *map, int start_x, int start_y, int target_x, int target_y, enum direction *first_step) {
    assert(map_is_inside(map, start_x, start_y));
    assert(map_is_inside(map, target_x, target_y));

    if (start_x == target_x && start_y == target_y) {
        return PATH_ALREADY_THERE;
    }

    if (is_obstacle(map, start_x, start_y) || is_obstacle(map, target_x, target_y)) {
        return PATH_NONE;
    }

    int width = map_get_width(map);
    int start = start_x + start_y * width;
    int target = target_x + target_y * width;
    int *previous = alloc_cells(width * map_get_height(map));

    search(map, start, target, previous);

    if (previous[target] == NOT_VISITED) {
        free(previous);
        return PATH_NONE;
    }

    // Walk the path back from the target to the cell right after the start.
    int step = target;

    while (previous[step] != start) {
        step = previous[step];
    }

    *first_step = direction_get_from_coordinates(start_x, start_y, step % width, step / width);

    free(previous);

    return PATH_FOUND;
}

// Moves the monster one step along a shortest path to (target_x, target_y),
// attacking the player if they stand on that step. Returns 1 if the target is
// reachable (the monster moved, attacked, was blocked by another monster, or
// was already there), 0 if it is unreachable.
static int bfs_step_toward(struct map *map, struct monster_node *monster_node, struct player *player, int target_x, int target_y) {
    enum direction next_dir = NORTH;
    enum path_result result = find_first_step(map, monster_node_get_x(monster_node), monster_node_get_y(monster_node), target_x, target_y, &next_dir);

    if (result == PATH_NONE) {
        return 0;
    }

    // Other monsters are not obstacles for the search: check them now.
    if (result == PATH_FOUND && map_can_monster_move(map, player, monster_node, next_dir)) {
        if (map_will_monster_meet_player(monster_node, player, next_dir)) {
            map_monster_meeting_player(monster_node, player, next_dir);
        } else {
            monster_node_move(monster_node, next_dir);
        }
    }

    return 1;
}

void bfs_move_monster(struct map *map, struct monster_node *monster_node, struct player *player) {
    assert(map);
    assert(player);

    timer_update(monster_node_get_timer(monster_node));

    if (timer_is_over(monster_node_get_timer(monster_node)) == 0) {
        return;
    }

    // Chase the player; if unreachable, fall back to random wandering.
    if (!bfs_step_toward(map, monster_node, player, player_get_x(player), player_get_y(player))) {
        random_move_monster(map, monster_node, player);
    }

    // One decision per movement period, even when the monster could not move
    // (blocked by another monster, or no way out): never search every frame.
    timer_start(monster_node_get_timer(monster_node), DURATION_MONSTER_MOVE);
}

void guard_move_monster(struct map *map, struct monster_node *monster_node, struct player *player) {
    assert(map);
    assert(player);

    timer_update(monster_node_get_timer(monster_node));

    if (timer_is_over(monster_node_get_timer(monster_node)) == 0) {
        return;
    }

    int monster_x = monster_node_get_x(monster_node);
    int monster_y = monster_node_get_y(monster_node);
    int home_x = monster_node_get_home_x(monster_node);
    int home_y = monster_node_get_home_y(monster_node);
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

    bfs_step_toward(map, monster_node, player, target_x, target_y);

    // Throttle to one decision per movement period, even when holding position
    // (already home or target unreachable), to avoid recomputing every frame.
    timer_start(monster_node_get_timer(monster_node), DURATION_MONSTER_MOVE);
}
