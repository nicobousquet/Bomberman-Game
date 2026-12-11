#ifndef GAME_H
#define GAME_H

#include <stdio.h>

/**
 * @brief Create a new game.
 * @return A pointer to the newly created game.
 */
struct game *game_new(void);

/**
 * @brief Free the memory occupied by the game.
 * @param game A pointer to the game to be freed.
 */
void game_free(struct game *game);

/**
 * @brief Write the game to a file.
 * @param game The game to write.
 * @param file The file to write the game to.
 */
void game_write(struct game *game, FILE *file);

/**
 * @brief Read the game from a file written by game_write.
 * @param file The file to read the game from.
 * @return A pointer to the game read, or NULL if the file is not a save of
 * this version, is truncated, or holds invalid values.
 */
struct game *game_read(FILE *file);

/**
 * @brief Get the player of the game.
 * @param game A pointer to the game.
 * @return A pointer to the player of the game.
 */
struct player *game_get_player(struct game *game);

/**
 * @brief Get the current map of the game.
 * @param game A pointer to the game.
 * @return A pointer to the current map.
 */
struct map *game_get_current_map(struct game *game);

/**
 * @brief Set the current level of the game.
 * @param game A pointer to the game.
 * @param level The level to be set.
 */
void game_set_current_level(struct game *game, int level);

/**
 * @brief Get the current level of the game.
 * @param game A pointer to the game.
 * @return The index of the current level.
 */
int game_get_current_level(struct game *game);

/**
 * @brief Display the game on the screen.
 * @param game A pointer to the game.
 */
void game_display(struct game *game);

/**
 * @brief The outcome of a game update tick.
 */
enum game_status {
    GAME_RUNNING, /**< The game continues. */
    GAME_WON,     /**< The player reached the princess. */
    GAME_LOST,    /**< The player ran out of lives. */
    GAME_QUIT     /**< The player quit or saved the game. */
};

/**
 * @brief Update the game state.
 * @param game A pointer to the game.
 * @return The status of the game after this update tick.
 */
enum game_status game_update(struct game *game);

#endif /* GAME_H */
