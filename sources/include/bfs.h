#ifndef BFS_H
#define BFS_H

#include "map.h"

void bfs_move_monster(struct map *map, struct monster_node *monster_node, struct player *player);

/**
 * @brief Move a GUARD monster one step. It chases the player when the player is
 * within GUARD_AGGRO_RADIUS of the guard or GUARD_PROTECT_RADIUS of its home
 * anchor; otherwise it leashes back toward its home anchor.
 */
void guard_move_monster(struct map *map, struct monster_node *monster_node, struct player *player);

#endif //BFS_H
