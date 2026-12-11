#ifndef MONSTER_AI_H
#define MONSTER_AI_H

#include "map.h"

/**
 * @brief Let every monster of the map play its strategy (one step at most,
 * once its movement period is over).
 * @param map A pointer to the map.
 * @param player A pointer to the player.
 */
void monster_ai_update(struct map *map, struct player *player);

/**
 * @brief RANDOM strategy: step to a random free neighbouring cell.
 * @param map A pointer to the map.
 * @param monster A pointer to the monster.
 * @param player A pointer to the player.
 */
void monster_ai_move_random(struct map *map, struct monster_node *monster, struct player *player);

/**
 * @brief BFS strategy: step along a shortest path to the player, or wander
 * at random when the player cannot be reached.
 * @param map A pointer to the map.
 * @param monster A pointer to the monster.
 * @param player A pointer to the player.
 */
void monster_ai_move_chaser(struct map *map, struct monster_node *monster, struct player *player);

/**
 * @brief GUARD strategy: chase the player when the player is within
 * GUARD_AGGRO_RADIUS of the guard or GUARD_PROTECT_RADIUS of its home anchor;
 * otherwise walk back toward the home anchor.
 * @param map A pointer to the map.
 * @param monster A pointer to the monster.
 * @param player A pointer to the player.
 */
void monster_ai_move_guard(struct map *map, struct monster_node *monster, struct player *player);

/**
 * @brief Tell whether a monster can step in a direction: inside the map, onto
 * a cell that is not an obstacle and where no other monster stands.
 * @param map A pointer to the map.
 * @param monster A pointer to the monster.
 * @param direction The direction of the step.
 * @return 1 if the monster can step there, 0 otherwise.
 */
int monster_ai_can_move(struct map *map, struct monster_node *monster, enum direction direction);

/**
 * @brief Tell whether the player stands on the monster's next cell.
 * @param monster A pointer to the monster.
 * @param player A pointer to the player.
 * @param direction The direction of the step.
 * @return 1 if the step would reach the player, 0 otherwise.
 */
int monster_ai_will_meet_player(struct monster_node *monster, struct player *player, enum direction direction);

/**
 * @brief The monster attacks the player instead of stepping: it turns toward
 * them, the player loses a life, and the monster waits a movement period.
 * @param monster A pointer to the monster.
 * @param player A pointer to the player.
 * @param direction The direction of the player.
 */
void monster_ai_attack_player(struct monster_node *monster, struct player *player, enum direction direction);

#endif /* MONSTER_AI_H */
