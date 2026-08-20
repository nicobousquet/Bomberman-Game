#include "../include/game.h"
#include "../include/menu.h"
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

    struct game *game = NULL;

    // Welcome menu: offer "Continue" only when a saved game exists.
    SDL_Surface *menu_window = window_create(MENU_WIDTH, MENU_HEIGHT);

    FILE *save_probe = fopen(BACKUP_FILE, "rb");
    int has_save = (save_probe != NULL);

    if (save_probe) {
        fclose(save_probe);
    }

    enum menu_choice choice = menu_run(menu_window, has_save);

    if (choice == MENU_QUIT) {
        SDL_Quit();
        return EXIT_SUCCESS;
    }

    if (choice == MENU_CONTINUE) {
        FILE *backup_file = fopen(BACKUP_FILE, "rb");
        game = game_read(backup_file);
        fclose(backup_file);
        remove(BACKUP_FILE);
    } else {
        game = game_new();
    }

    SDL_EnableKeyRepeat(SDL_DEFAULT_REPEAT_DELAY, SDL_DEFAULT_REPEAT_INTERVAL);

    int ideal_duration = 1000 / DEFAULT_GAME_FPS;

    struct timer *timer = timer_new();
    int done = 0;

    while (!done) {
        timer_start(timer, ideal_duration);

        done = game_update(game);
        game_display(game);

        timer_update(timer);
        if (timer_is_over(timer) == 0) {
            SDL_Delay(timer_get_remaining(timer));
        }
    }

    timer_free(timer);
    game_free(game);

    SDL_Quit();

    return EXIT_SUCCESS;
}
