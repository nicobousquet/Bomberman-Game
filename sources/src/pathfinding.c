// Shortest paths on a map, for the monsters chasing a target: a breadth-first
// search over the cells that are not obstacles.
#include "../include/pathfinding.h"
#include "../include/constant.h"
#include "../include/misc.h"
#include <assert.h>
#include <stdlib.h>

/**
 * @brief Order in which the neighbours of a cell are explored. Among several
 * shortest paths, it decides which one the monster takes, so it must stay
 * stable (it matches the adjacency lists of the former graph implementation).
 */
static const enum direction NEIGHBOR_ORDER[NUM_DIRECTIONS] = {WEST, EAST, SOUTH, NORTH};

/** @brief Marks a cell the search has not reached yet. */
#define NOT_VISITED (-1)

static int is_obstacle(struct map *map, int x, int y) {
    assert(map);

    if (!map_is_inside(map, x, y)) {
        return 1;
    }

    switch (cell_get_type(map_get_cell_value(map, x, y))) {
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
    return xmalloc(num_cells * sizeof(int));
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

enum path_result pathfinding_first_step(struct map *map, int start_x, int start_y, int target_x, int target_y, enum direction *first_step) {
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
