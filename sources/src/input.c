// The keyboard (and the window's close button) turned into game commands.
#include "../include/input.h"
#include <assert.h>

int input_command_of_key(SDL_keysym keysym, enum game_command *command) {
    assert(command);

    switch (keysym.sym) {
        case SDLK_UP:
            *command = COMMAND_MOVE_NORTH;
            return 1;

        case SDLK_DOWN:
            *command = COMMAND_MOVE_SOUTH;
            return 1;

        case SDLK_RIGHT:
            *command = COMMAND_MOVE_EAST;
            return 1;

        case SDLK_LEFT:
            *command = COMMAND_MOVE_WEST;
            return 1;

        case SDLK_SPACE:
            *command = COMMAND_DROP_BOMB;
            return 1;

        case SDLK_RETURN:
            *command = COMMAND_OPEN_DOOR;
            return 1;

        case SDLK_p:
            *command = COMMAND_PAUSE;
            return 1;

        case SDLK_s:
            if (keysym.mod & KMOD_CTRL) {
                *command = COMMAND_SAVE;
                return 1;
            }

            return 0;

        default:
            return 0;
    }
}

// The command given by an event, if any: a key, or closing the window.
static int command_of_event(const SDL_Event *event, enum game_command *command) {
    if (event->type == SDL_QUIT) {
        *command = COMMAND_QUIT;
        return 1;
    }

    if (event->type == SDL_KEYDOWN) {
        return input_command_of_key(event->key.keysym, command);
    }

    return 0;
}

int input_read(enum game_command *commands, int max_commands) {
    assert(commands);
    assert(max_commands > 0);

    int count = 0;
    SDL_Event event;

    // Checked before polling, so that no event is taken without room for it.
    while (count < max_commands && SDL_PollEvent(&event)) {
        if (command_of_event(&event, &commands[count])) {
            count++;
        }
    }

    return count;
}
