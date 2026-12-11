#ifndef PATHFINDING_H
#define PATHFINDING_H

#include "map.h"

/**
 * @brief The result of a path search.
 */
enum path_result {
    PATH_NONE,          /**< The target cannot be reached. */
    PATH_ALREADY_THERE, /**< The start cell is the target. */
    PATH_FOUND          /**< A path exists: its first step is given. */
};

/**
 * @brief Find the first step of a shortest path between two cells, moving only
 * through cells that are not obstacles (scenery, doors, boxes and bombs).
 * Monsters are not obstacles: callers check them before moving.
 * @param map A pointer to the map.
 * @param start_x The x coordinate of the start cell (inside the map).
 * @param start_y The y coordinate of the start cell (inside the map).
 * @param target_x The x coordinate of the target cell (inside the map).
 * @param target_y The y coordinate of the target cell (inside the map).
 * @param first_step Set to the direction of the first step when a path is found.
 * @return Whether a path exists; first_step is only set for PATH_FOUND.
 */
enum path_result pathfinding_first_step(struct map *map, int start_x, int start_y, int target_x, int target_y, enum direction *first_step);

#endif /* PATHFINDING_H */
