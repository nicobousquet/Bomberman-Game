#ifndef MENU_H
#define MENU_H

#include <SDL/SDL.h>

/**
 * @brief The choice made by the player in the welcome menu.
 */
enum menu_choice {
    MENU_NEW_GAME, /**< Start a fresh game. */
    MENU_CONTINUE, /**< Resume the saved game. */
    MENU_QUIT      /**< Quit the program. */
};

/**
 * @brief Run the welcome menu on the given window until the player picks an
 * entry (or closes the window).
 * @param window The window to draw the menu on.
 * @param has_save Whether a saved game exists (offers the "Continue" entry).
 * @return The chosen menu entry.
 */
enum menu_choice menu_run(SDL_Surface *window, int has_save);

/**
 * @brief Run the end-of-game screen (victory or defeat) until the player picks
 * to replay or quit.
 * @param window The window to draw the screen on.
 * @param victory Non-zero for the victory screen, zero for the defeat screen.
 * @return MENU_NEW_GAME to replay, MENU_QUIT to quit.
 */
enum menu_choice end_screen_run(SDL_Surface *window, int victory);

#endif /* MENU_H */
