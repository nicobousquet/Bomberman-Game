#ifndef INPUT_H
#define INPUT_H

#include "game.h"
#include <SDL/SDL.h>

/** @brief The most commands read in one game tick. */
#define INPUT_MAX_COMMANDS 32

/**
 * @brief Tell which command a key gives.
 * @param keysym The key pressed, with its modifiers.
 * @param command Set to the command when the key gives one.
 * @return 1 if the key gives a command, 0 otherwise (command is left untouched).
 */
int input_command_of_key(SDL_keysym keysym, enum game_command *command);

/**
 * @brief Read the pending SDL events and turn them into commands, in order:
 * one per key giving a command, and COMMAND_QUIT when the window is closed.
 * Stops when there is no room left: the remaining events wait for the next call.
 * @param commands Filled with the commands.
 * @param max_commands The room in commands.
 * @return The number of commands written.
 */
int input_read(enum game_command *commands, int max_commands);

#endif /* INPUT_H */
