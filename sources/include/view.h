#ifndef VIEW_H
#define VIEW_H

#include "game.h"

/**
 * @brief Everything needed to draw a game: the window and the sprites.
 *
 * The game logic knows nothing about it: the view reads the game state
 * through its getters and draws it, so the logic needs no video at all.
 */
struct view;

/**
 * @brief Load the sprites. The window is opened by the first view_display.
 * @return A pointer to the new view.
 */
struct view *view_new(void);

/**
 * @brief Free the sprites. The window belongs to SDL (closed by SDL_Quit).
 * @param view A pointer to the view.
 */
void view_free(struct view *view);

/**
 * @brief Draw the current level, the player and the status banner. The
 * window is resized first if the level's size changed.
 * @param view A pointer to the view.
 * @param game A pointer to the game to draw.
 */
void view_display(struct view *view, struct game *game);

#endif /* VIEW_H */
