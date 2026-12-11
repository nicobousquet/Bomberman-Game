#ifndef MAP_H
#define MAP_H

#include "player.h"
#include "window.h"
#include "bomb_node.h"
#include "monster_node.h"

/* ------------------------------------------------------------------------- */
/* The map, its lists and its cells (map.c)                                  */
/* ------------------------------------------------------------------------- */

/**
 * @brief Create a new map from the file filename.
 * @param filename The filename to read the map from.
 * @return A pointer to the newly created map.
 */
struct map *map_new(char *filename);

/**
 * @brief Free the memory occupied by a map.
 * @param map A pointer to the map to be freed.
 */
void map_free(struct map *map);

/**
 * @brief Write a map to a file.
 * @param map The map to write.
 * @param file The file to write the map to.
 */
void map_write(struct map *map, FILE *file);

/**
 * @brief Read a map from a file.
 * @param file The file to read the map from.
 * @return A pointer to the map read.
 */
struct map *map_read(FILE *file);

/**
 * @brief Get the width of the map.
 * @param map A pointer to the map.
 * @return The width of the map.
 */
int map_get_width(struct map *map);

/**
 * @brief Get the height of the map.
 * @param map A pointer to the map.
 * @return The height of the map.
 */
int map_get_height(struct map *map);

/**
 * @brief Add a bomb on the map.
 * @param map A pointer to the map.
 * @param to_add A pointer to the bomb to add.
 */
void map_add_bomb_node(struct map *map, struct bomb_node *to_add);

/**
 * @brief Remove a bomb from the map and free it.
 * @param map A pointer to the map.
 * @param to_remove A pointer to the bomb to remove.
 */
void map_remove_bomb_node(struct map *map, struct bomb_node *to_remove);

/**
 * @brief Add a monster on the map.
 * @param map A pointer to the map.
 * @param to_add A pointer to the monster to add.
 */
void map_add_monster_node(struct map *map, struct monster_node *to_add);

/**
 * @brief Remove a monster on the map.
 * @param map A pointer to the map.
 * @param to_remove A pointer to the monster to remove.
 */
void map_remove_monster_node(struct map *map, struct monster_node *to_remove);

/**
 * @brief Get the head of the bombs' linked list on the map.
 * @param map A pointer to the map.
 * @return A pointer to the list of bombs.
 */
struct bomb_node *map_get_bomb_head(struct map *map);

/**
 * @brief Get the head of the monsters' linked list on the map.
 * @param map A pointer to the map.
 * @return A pointer to the list of monsters.
 */
struct monster_node *map_get_monster_head(struct map *map);

/**
 * @brief Find a monster standing on a cell.
 * @param map A pointer to the map.
 * @param x The x-coordinate.
 * @param y The y-coordinate.
 * @return The first monster of the list standing on (x, y), or NULL if none.
 */
struct monster_node *map_get_monster_at(struct map *map, int x, int y);

/**
 * @brief Test if the specified coordinates (x, y) are within the map boundaries.
 * @param map A pointer to the map.
 * @param x The x-coordinate.
 * @param y The y-coordinate.
 * @return 1 if the coordinates are inside the map, 0 otherwise.
 */
int map_is_inside(struct map *map, int x, int y);

/**
 * @brief Get the value of the cell at the specified coordinates (x, y).
 * @param map A pointer to the map.
 * @param x The x-coordinate.
 * @param y The y-coordinate.
 * @return The value of the cell.
 */
unsigned char map_get_cell_value(struct map *map, int x, int y);

/**
 * @brief Set the value of the cell at the specified coordinates (x, y).
 * @param map A pointer to the map.
 * @param x The x-coordinate.
 * @param y The y-coordinate.
 * @param value The value to set for the cell.
 */
void map_set_cell_value(struct map *map, int x, int y, unsigned char value);

/**
@brief Tell whether a byte is a meaningful cell value: a known cell type with
a subtype the game can display and handle (see cell_types.h).
@param value The cell value.
@return 1 if the value is valid, 0 otherwise.
*/
int map_is_cell_value_valid(unsigned char value);

/**
@brief Delay the timers of every bomb and monster of the map (used to leave
out the time the game spent in pause).
@param map A pointer to the map.
@param delay The delay in milliseconds.
*/
void map_delay_timers(struct map *map, int delay);

/**
@brief Find a door leading to the given level.
@param map A pointer to the map.
@param level The level the door must lead to.
@param x Set to the door's x coordinate when found.
@param y Set to the door's y coordinate when found.
@return 1 if such a door exists, 0 otherwise (x and y are left untouched).
*/
int map_find_door_to_level(struct map *map, int level, int *x, int *y);

/**
@brief Tell whether the player can be placed on a cell: inside the map,
empty, and with no monster on it.
@param map A pointer to the map.
@param x The x coordinate.
@param y The y coordinate.
@return 1 if the cell is free, 0 otherwise.
*/
int map_is_free_cell(struct map *map, int x, int y);

/**
@brief Find the first free cell of the map (row by row, from the top left).
@param map A pointer to the map.
@param x Set to the cell's x coordinate when found.
@param y Set to the cell's y coordinate when found.
@return 1 if a free cell exists, 0 otherwise (x and y are left untouched).
*/
int map_find_free_cell(struct map *map, int *x, int *y);

/* ------------------------------------------------------------------------- */
/* Bombs and explosions (map_bombs.c)                                        */
/* ------------------------------------------------------------------------- */

/**
@brief Set a bomb on the map at the player's current position.
@param map A pointer to the map.
@param player A pointer to the player.
*/
void map_set_bomb(struct map *map, struct player *player);

/**
@brief Update the state of bombs on the map.
Bombs keep ticking on every level, not only on the one being played.
@param map A pointer to the map.
@param player A pointer to the player (gets back the bombs they dropped).
@param is_player_on_map 1 if the player is on this map: only then can the
explosions hurt them (and be heard).
*/
void map_update_bombs(struct map *map, struct player *player, int is_player_on_map);

/* ------------------------------------------------------------------------- */
/* Player moves (map_player.c)                                               */
/* ------------------------------------------------------------------------- */

/**
@brief Move the player on the map.
@param map A pointer to the map.
@param player A pointer to the player.
@param direction The direction where the player is moving.
@return 1 if player really moved, 0 otherwise.
*/
int map_move_player(struct map *map, struct player *player, enum direction direction);

/* ------------------------------------------------------------------------- */
/* Monster moves (map_monsters.c)                                            */
/* ------------------------------------------------------------------------- */

/**
@brief Move every monster of the map one step, following its strategy.
@param map A pointer to the map.
@param player A pointer to the player.
*/
void map_update_monsters(struct map *map, struct player *player);

/**
@brief Checks if a monster_node will meet the player on the next move.
@param monster A pointer to the monster_node.
@param player A pointer to the player.
@param monster_direction The direction of the monster_node.
@return 1 if the monster's next cell is the player's, 0 otherwise.
*/
int map_will_monster_meet_player(struct monster_node *monster, struct player *player, enum direction monster_direction);

/**
@brief Checks if a monster_node will step on another monster on its next move.
@param current_monster A pointer to the moving monster_node.
@param monster_head The head of the map's monsters list.
@param current_monster_direction The direction of the moving monster_node.
@return 1 if a monster stands on the next cell, 0 otherwise.
*/
int map_will_monster_meet_other_monsters(struct monster_node *current_monster, struct monster_node *monster_head, enum direction current_monster_direction);

/**
@brief Checks if a monster_node can move.
@param map A pointer to the map.
@param player A pointer to the player.
@param monster A pointer to the monster_node.
@param monster_direction The direction of the monster_node.
@return 1 if current monster_node can move, 0 otherwise.
*/
int map_can_monster_move(struct map *map, struct player *player, struct monster_node *monster, enum direction monster_direction);

/**
@brief Meeting between a monster_node and the player.
@param monster A pointer to the monster_node.
@param player A pointer to the player.
@param monster_direction The direction of the monster_node.
*/
void map_monster_meeting_player(struct monster_node *monster, struct player *player, enum direction monster_direction);

/* ------------------------------------------------------------------------- */
/* Drawing (map_display.c)                                                   */
/* ------------------------------------------------------------------------- */

/**
 * @brief Display the map, then its monsters, on the screen.
 * @param map A pointer to the map.
 * @param window The window to draw in.
 * @param sprites The game's sprites.
 */
void map_display(struct map *map, SDL_Surface *window, struct sprites *sprites);

#endif /* MAP_H */
