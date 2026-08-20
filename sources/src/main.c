#include "../include/game.h"
#include "../include/menu.h"
#include "../include/sound.h"
#include "../include/window.h"
#include "../include/misc.h"
#include "../include/constant.h"
#include "../include/timer.h"
#include <stdlib.h>
#include <time.h>

int main(int argc, char *argv[]) {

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

    while (running) {

        struct game *game;

        if (continue_save) {
            FILE *backup_file = fopen(BACKUP_FILE, "rb");
            game = game_read(backup_file);
            fclose(backup_file);
            remove(BACKUP_FILE);
        } else {
            game = game_new();
        }

        continue_save = 0; // replays always start a fresh game

        enum game_status status = GAME_RUNNING;

        while (status == GAME_RUNNING) {
            timer_start(timer, ideal_duration);

            status = game_update(game);
            game_display(game);

            timer_update(timer);
            if (timer_is_over(timer) == 0) {
                SDL_Delay(timer_get_remaining(timer));
            }
        }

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

    return EXIT_SUCCESS;
}
