#include "../sources/include/game.h"
#include "../sources/include/map.h"
#include "../sources/include/player.h"
#include "../sources/include/cell_types.h"
#include "test_framework.h"
#include <SDL/SDL.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* game_new() loads data/, maps/ and sprite/ relative to the game folder. */
#define GAME_DIR "../sources"

/* Door of level 0 in maps/map_0 and the cell just west of it. */
#define DOOR_X 17
#define DOOR_Y 13

static void drain_events(void) {
    SDL_Event event;

    while (SDL_PollEvent(&event)) {
    }
}

static void push_key(SDLKey key) {
    SDL_Event event;

    memset(&event, 0, sizeof(event));
    event.type = SDL_KEYDOWN;
    event.key.type = SDL_KEYDOWN;
    event.key.state = SDL_PRESSED;
    event.key.keysym.sym = key;

    SDL_PushEvent(&event);
}

/* Keys queued in the same frame as a level change must act on the new level,
 * never on the level the player just left. */
static void test_keys_after_door_apply_to_new_level(void) {
    struct game *game = game_new();
    struct player *player = game_get_player(game);
    struct map *old_level = game_get_current_map(game);

    map_set_cell_value(old_level, DOOR_X, DOOR_Y, CELL_DOOR | LEVEL2 | OPENED);
    player_set_x(player, DOOR_X - 1);
    player_set_y(player, DOOR_Y);

    drain_events();
    push_key(SDLK_RIGHT); /* step onto the door -> level 1 */
    push_key(SDLK_SPACE); /* same frame: drop a bomb */

    game_update(game);
    game_update(game);

    CHECK_INT_EQ(game_get_current_level(game), 1, "door leads to level 1");
    CHECK(map_get_bomb_head(game_get_current_map(game)) != NULL,
          "bomb is dropped on the new level");
    CHECK(map_get_bomb_head(old_level) == NULL,
          "no bomb is dropped on the level that was left");

    game_free(game);
}

void suite_game(void) {
    char previous_dir[4096];

    if (!getcwd(previous_dir, sizeof(previous_dir)) || chdir(GAME_DIR) != 0) {
        CHECK(0, "cannot enter the game folder " GAME_DIR);
        return;
    }

    /* Headless video so game_new() can open its window. */
    setenv("SDL_VIDEODRIVER", "dummy", 1);

    if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) {
        CHECK(0, "SDL video (dummy driver) init failed");
    } else {
        test_keys_after_door_apply_to_new_level();
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
    }

    if (chdir(previous_dir) != 0) {
        CHECK(0, "cannot restore the working directory");
    }
}
