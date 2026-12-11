#include "../include/game.h"
#include "../include/view.h"
#include "../include/input.h"
#include "../include/menu.h"
#include "../include/sound.h"
#include "../include/window.h"
#include "../include/misc.h"
#include "../include/constant.h"
#include "../include/timer.h"
#include <stdlib.h>
#include <time.h>

#define CORRUPT_BACKUP_FILE BACKUP_FILE ".corrupt"

// Loads the saved game and consumes the save. Returns NULL if it cannot be
// read: an unreadable save is kept aside (renamed) so the menu stops offering
// it, and the caller starts a new game instead.
static struct game *load_saved_game(void) {
    FILE *backup_file = fopen(BACKUP_FILE, "rb");

    if (!backup_file) {
        fprintf(stderr, "Cannot open the saved game %s: starting a new game\n", BACKUP_FILE);
        return NULL;
    }

    struct game *game = game_read(backup_file);

    fclose(backup_file);

    if (!game) {
        fprintf(stderr, "The saved game %s is damaged or from another version: "
                        "kept as %s, starting a new game\n", BACKUP_FILE, CORRUPT_BACKUP_FILE);
        rename(BACKUP_FILE, CORRUPT_BACKUP_FILE);
        return NULL;
    }

    remove(BACKUP_FILE);

    return game;
}

int main(int argc, char *argv[]) {
    // SDL 1.2 needs this exact signature (it renames main on some platforms).
    (void) argc;
    (void) argv;

    if (SDL_Init(SDL_INIT_EVERYTHING) == -1) {
        error("Can't init SDL:  %s\n", SDL_GetError());
        exit(EXIT_FAILURE);
    }

    // Seed the random generator once for the whole program.
    srand(time(NULL));

    sound_init();
    sound_play_music();

    // Welcome menu: offer "Continue" only when a saved game exists.
    SDL_Surface *window = window_create(MENU_WIDTH, MENU_HEIGHT);

    FILE *save_probe = fopen(BACKUP_FILE, "rb");
    int has_save = (save_probe != NULL);

    if (save_probe) {
        fclose(save_probe);
    }

    enum menu_choice choice = menu_run(window, has_save);

    if (choice == MENU_QUIT) {
        sound_free();
        SDL_Quit();
        return EXIT_SUCCESS;
    }

    SDL_EnableKeyRepeat(SDL_DEFAULT_REPEAT_DELAY, SDL_DEFAULT_REPEAT_INTERVAL);

    int ideal_duration = 1000 / DEFAULT_GAME_FPS;
    struct timer *timer = timer_new();

    int continue_save = (choice == MENU_CONTINUE);
    int running = 1;
    int exit_status = EXIT_SUCCESS;

    while (running) {

        struct game *game;

        game = continue_save ? load_saved_game() : NULL;

        if (!game) {
            game = game_new();
        }

        if (!game) {
            // game_new told on stderr what is wrong with the data or a level.
            fprintf(stderr, "Cannot start a new game: check %s and the levels in %s/\n", GAME_DATA_FILE, MAPS_FOLDER);
            exit_status = EXIT_FAILURE;
            break;
        }

        continue_save = 0; // replays always start a fresh game

        struct view *view = view_new();

        enum game_status status = GAME_RUNNING;

        while (status == GAME_RUNNING) {
            timer_start(timer, ideal_duration);

            enum game_command commands[INPUT_MAX_COMMANDS];
            int num_commands = input_read(commands, INPUT_MAX_COMMANDS);

            status = game_update(game, commands, num_commands);
            sound_play_events();
            view_display(view, game);

            timer_update(timer);
            if (timer_is_over(timer) == 0) {
                SDL_Delay(timer_get_remaining(timer));
            }
        }

        view_free(view);
        game_free(game);

        if (status == GAME_QUIT) {
            running = 0;
        } else {
            // Show the victory/defeat screen and offer to replay or quit.
            window = window_create(MENU_WIDTH, MENU_HEIGHT);

            if (end_screen_run(window, status == GAME_WON) != MENU_NEW_GAME) {
                running = 0;
            }
        }
    }

    timer_free(timer);
    sound_free();
    SDL_Quit();

    return exit_status;
}
