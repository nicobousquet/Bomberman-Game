#include <SDL/SDL.h>
#include "test_framework.h"

int tests_run = 0;
int tests_failed = 0;

void suite_events(void);
void suite_input(void);
void suite_direction(void);
void suite_timer(void);
void suite_player(void);
void suite_bomb_node(void);
void suite_monster_node(void);
void suite_serialization(void);
void suite_map(void);
void suite_monster_ai(void);
void suite_game(void);

int main(void) {
    /* The timer subsystem is enough for the logic under test: no window or
     * audio device is opened, so the tests run headless. */
    if (SDL_Init(SDL_INIT_TIMER) != 0) {
        printf("SDL_Init(TIMER) a echoue: %s\n", SDL_GetError());
        return 2;
    }

    RUN_SUITE(suite_events);
    RUN_SUITE(suite_input);
    RUN_SUITE(suite_direction);
    RUN_SUITE(suite_timer);
    RUN_SUITE(suite_player);
    RUN_SUITE(suite_bomb_node);
    RUN_SUITE(suite_monster_node);
    RUN_SUITE(suite_serialization);
    RUN_SUITE(suite_map);
    RUN_SUITE(suite_monster_ai);
    RUN_SUITE(suite_game); /* last: changes cwd and opens a (dummy) window */

    SDL_Quit();

    printf("\n%d verifications, %d echec(s)\n", tests_run, tests_failed);
    return tests_failed == 0 ? 0 : 1;
}
