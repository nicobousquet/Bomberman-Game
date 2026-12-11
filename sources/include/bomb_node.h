#ifndef SOURCES_BOMB_NODE_H
#define SOURCES_BOMB_NODE_H

#include "cell_types.h"
#include "../include/direction.h"
#include <stdio.h>

/**
 * @brief Initialize a bomb node with the specified coordinates and range.
 * @param bomb A pointer to the bomb node.
 * @param x The x-coordinate of the bomb node.
 * @param y The y-coordinate of the bomb node.
 * @param range The range of the bomb node's explosion.
 */
struct bomb_node *bomb_node_new(int x, int y, int range);

/**
 * @brief Free the memory occupied by a bomb node.
 * @param bomb_node A pointer to the bomb node to be freed.
 */
void bomb_node_free(struct bomb_node *bomb_node);

/**
 * @brief Write a bomb node to a file.
 * @param bomb_node The bomb node to write.
 * @param file The file to write the bomb node to.
 */
void bomb_node_write(struct bomb_node *bomb_node, FILE *file);

/**
 * @brief Read a bomb node from a file.
 * @param file The file to read the bomb node from.
 * @return A pointer to the bomb_node read.
 */
struct bomb_node *bomb_node_read(FILE *file);

/**
 * @brief Get the next bomb node in the linked list of bombs.
 * @param bomb_node A pointer to the bomb node.
 * @return The next bomb node in the linked list.
 */
struct bomb_node *bomb_node_get_next(struct bomb_node *bomb_node);

/**
 * @brief Set the next bomb node in the linked list of bombs.
 * @param bomb_node A pointer to the bomb node.
 * @param next A pointer to the next bomb node.
 */
void bomb_node_set_next(struct bomb_node *bomb_node, struct bomb_node *next);

/**
 * @brief Get the range of a bomb node in a direction.
 * @param bomb_node A pointer to the bomb node.
 * @param direction The direction to get the range from.
 * @return The range of the bomb node in the direction.
 */
int bomb_node_get_direction_range(struct bomb_node *bomb_node, enum direction direction);

/**
 * @brief Get the explosion range fixed when the bomb was created.
 * @param bomb_node The bomb node.
 * @return The range (number of cells reached in each direction).
 */
int bomb_node_get_range(struct bomb_node *bomb_node);

/**
 * @brief Tell whether the bomb was dropped by the player (and so must go back
 * to the player's inventory once it has exploded).
 * @param bomb_node The bomb node.
 * @return 1 if the bomb belongs to the player, 0 otherwise.
 */
int bomb_node_is_player_owned(struct bomb_node *bomb_node);

/**
 * @brief Mark the bomb as dropped (or not) by the player.
 * @param bomb_node The bomb node.
 * @param is_player_owned 1 if the bomb belongs to the player, 0 otherwise.
 */
void bomb_node_set_player_owned(struct bomb_node *bomb_node, int is_player_owned);

/**
 * @brief Set the range of a bomb node in a direction.
 * @param bomb_node A pointer to the bomb node.
 * @param direction The direction to set the range from.
 * @param range The range of the bomb node to set.
 */
void bomb_node_set_direction_range(struct bomb_node *bomb_node, enum direction direction, int range);

/**
 * @brief Get the x-coordinate of the bomb node.
 * @param bomb_node A pointer to the bomb node.
 * @return The x-coordinate of the bomb node.
 */
int bomb_node_get_x(struct bomb_node *bomb_node);

/**
 * @brief Get the y-coordinate of the bomb node.
 * @param bomb_node A pointer to the bomb node.
 * @return The y-coordinate of the bomb node.
 */
int bomb_node_get_y(struct bomb_node *bomb_node);

/**
 * @brief Set the x-coordinate of the bomb node.
 * @param bomb_node A pointer to the bomb node.
 * @param x The x-coordinate to set.
 */
void bomb_node_set_x(struct bomb_node *bomb_node, int x);

/**
 * @brief Set the y-coordinate of the bomb node.
 * @param bomb_node A pointer to the bomb node.
 * @param y The y-coordinate to set.
 */
void bomb_node_set_y(struct bomb_node *bomb_node, int y);

/**
 * @brief Get the state of the bomb node.
 * @param bomb_node A pointer to the bomb node.
 * @return The state of the bomb node.
 */
enum bomb_state bomb_node_get_state(struct bomb_node *bomb_node);

/**
 * @brief Decrement the state of the bomb node.
 * @param bomb_node A pointer to the bomb node.
 */
void bomb_node_dec_state(struct bomb_node *bomb_node);

/**
 * @brief Set the state of the bomb node.
 * @param bomb_node A pointer to the bomb node.
 * @param state The state to set.
 */
void bomb_node_set_state(struct bomb_node *bomb_node, enum bomb_state state);

/**
 * @brief Get the timer of the bomb node.
 * @param bomb_node A pointer to the bomb node.
 * @return A pointer to the timer of the bomb node.
 */
struct timer *bomb_node_get_timer(struct bomb_node *bomb_node);

/**
 * @brief Set the timer for the bomb node.
 * @param bomb_node A pointer to the bomb node.
 * @param timer A pointer to the timer to set.
 */
void bomb_node_set_timer(struct bomb_node *bomb_node, struct timer *timer);

#endif // SOURCES_BOMB_NODE_H
