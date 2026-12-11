#include "../sources/include/game.h"
#include "../sources/include/map.h"
#include "../sources/include/player.h"
#include "../sources/include/cell_types.h"
#include "../sources/include/timer.h"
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

/* Opens the level-0 door towards level 1 and puts the player just before it. */
static void stand_before_door(struct game *game) {
    struct player *player = game_get_player(game);

    map_set_cell_value(game_get_current_map(game), DOOR_X, DOOR_Y, CELL_DOOR | LEVEL2 | OPENED);
    player_set_x(player, DOOR_X - 1);
    player_set_y(player, DOOR_Y);
}

static struct map *get_level(struct game *game, int level) {
    int current = game_get_current_level(game);

    game_set_current_level(game, level);
    struct map *map = game_get_current_map(game);
    game_set_current_level(game, current);

    return map;
}

static void test_arrival_on_the_door_back(void) {
    struct game *game = game_new();
    struct player *player = game_get_player(game);

    /* Level 1 gets a door leading back to level 0, away from (17,13). */
    map_set_cell_value(get_level(game, 1), 5, 5, CELL_DOOR | LEVEL1 | OPENED);
    stand_before_door(game);

    drain_events();
    push_key(SDLK_RIGHT);
    game_update(game);

    CHECK_INT_EQ(game_get_current_level(game), 1, "door leads to level 1");
    CHECK_INT_EQ(player_get_x(player), 5, "player arrives on the door back (x)");
    CHECK_INT_EQ(player_get_y(player), 5, "player arrives on the door back (y)");

    game_free(game);
}

static void test_arrival_never_inside_an_obstacle(void) {
    struct game *game = game_new();
    struct player *player = game_get_player(game);

    /* No door back, and the cell matching the door's position is a stone. */
    map_set_cell_value(get_level(game, 1), DOOR_X, DOOR_Y, CELL_SCENERY | SCENERY_STONE);
    stand_before_door(game);

    drain_events();
    push_key(SDLK_RIGHT);
    game_update(game);

    CHECK_INT_EQ(game_get_current_level(game), 1, "door leads to level 1");
    CHECK_INT_EQ(map_is_free_cell(game_get_current_map(game), player_get_x(player), player_get_y(player)), 1,
                 "player lands on a free cell of the new level");

    game_free(game);
}

static void test_bomb_on_left_level_still_explodes(void) {
    struct game *game = game_new();
    struct map *old_level = game_get_current_map(game);

    stand_before_door(game);
    map_set_cell_value(old_level, DOOR_X - 1, DOOR_Y - 1, CELL_BOX); /* north of the bomb */

    drain_events();
    push_key(SDLK_SPACE); /* bomb on level 0 */
    push_key(SDLK_RIGHT); /* then leave for level 1 */
    game_update(game);

    CHECK_INT_EQ(game_get_current_level(game), 1, "player left level 0");
    CHECK(map_get_bomb_head(old_level) != NULL, "the bomb stayed on level 0");

    for (int i = 0; i < 12 && map_get_bomb_head(old_level) != NULL; i++) {
        timer_set_start_time(bomb_node_get_timer(map_get_bomb_head(old_level)), -100000);
        game_update(game);
    }

    CHECK(map_get_bomb_head(old_level) == NULL, "the bomb on level 0 exploded anyway");
    CHECK_INT_EQ(map_get_cell_value(old_level, DOOR_X - 1, DOOR_Y - 1), CELL_EMPTY,
                 "its explosion destroyed the box on level 0");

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
        test_arrival_on_the_door_back();
        test_arrival_never_inside_an_obstacle();
        test_bomb_on_left_level_still_explodes();
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
    }

    if (chdir(previous_dir) != 0) {
        CHECK(0, "cannot restore the working directory");
    }
}
