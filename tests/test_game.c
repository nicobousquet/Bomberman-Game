#include "../sources/include/game.h"
#include "../sources/include/map.h"
#include "../sources/include/player.h"
#include "../sources/include/cell_types.h"
#include "../sources/include/timer.h"
#include "../sources/include/events.h"
#include "../sources/include/view.h"
#include "../sources/include/constant.h"
#include "test_framework.h"
#include <SDL/SDL.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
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
    events_clear();
    push_key(SDLK_RIGHT);
    game_update(game);

    CHECK_INT_EQ(game_get_current_level(game), 1, "door leads to level 1");
    CHECK_INT_EQ(events_take(EVENT_LEVEL_CHANGED), 1, "the level change is reported");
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

/* ---- keyboard ---- */

static void test_reaching_the_princess_wins(void) {
    struct game *game = game_new();
    struct player *player = game_get_player(game);

    map_set_cell_value(game_get_current_map(game), DOOR_X, DOOR_Y, CELL_SCENERY | SCENERY_PRINCESS);
    player_set_x(player, DOOR_X - 1);
    player_set_y(player, DOOR_Y);

    drain_events();
    push_key(SDLK_RIGHT);

    CHECK_INT_EQ(game_update(game), GAME_WON, "stepping on the princess wins the game");

    game_free(game);
}

/* Puts the player, facing east, just before a closed door to level 1. */
static void face_closed_door(struct game *game) {
    struct player *player = game_get_player(game);

    map_set_cell_value(game_get_current_map(game), DOOR_X, DOOR_Y, CELL_DOOR | LEVEL2 | CLOSED);
    player_set_x(player, DOOR_X - 1);
    player_set_y(player, DOOR_Y);
    player_set_direction(player, EAST);
}

static void test_enter_opens_the_facing_door_with_a_key(void) {
    struct game *game = game_new();
    struct player *player = game_get_player(game);
    struct map *map = game_get_current_map(game);

    face_closed_door(game);
    int keys_before = player_get_num_keys(player);

    drain_events();
    events_clear();
    push_key(SDLK_RETURN);
    game_update(game);

    CHECK_INT_EQ(map_get_cell_value(map, DOOR_X, DOOR_Y), CELL_DOOR | LEVEL2 | CLOSED,
                 "without a key the door stays closed");
    CHECK_INT_EQ(events_take(EVENT_DOOR_OPENED), 0, "a door that stays closed is not reported");

    player_inc_num_keys(player);
    push_key(SDLK_RETURN);
    game_update(game);

    CHECK_INT_EQ(map_get_cell_value(map, DOOR_X, DOOR_Y), CELL_DOOR | LEVEL2 | OPENED,
                 "with a key, Enter opens the facing door");
    CHECK_INT_EQ(events_take(EVENT_DOOR_OPENED), 1, "opening the door is reported");
    CHECK_INT_EQ(player_get_num_keys(player), keys_before, "opening the door uses the key");

    game_free(game);
}

static void test_moves_are_ignored_while_paused(void) {
    struct game *game = game_new();
    struct player *player = game_get_player(game);
    int x = player_get_x(player);
    int y = player_get_y(player);

    drain_events();
    push_key(SDLK_p);
    push_key(SDLK_RIGHT);
    push_key(SDLK_DOWN);
    push_key(SDLK_SPACE);
    game_update(game);

    CHECK(player_get_x(player) == x && player_get_y(player) == y, "the player does not move while paused");
    CHECK(map_get_bomb_head(game_get_current_map(game)) == NULL, "no bomb is dropped while paused");

    game_free(game);
}

/* ---- pause ---- */

#define PAUSE_TEST_DELAY_MS 500 /* longer than a fuse step (400 ms) */

static void test_pause_freezes_bombs(void) {
    struct game *game = game_new();
    struct player *player = game_get_player(game);
    struct map *map = game_get_current_map(game);
    int x = player_get_x(player);
    int y = player_get_y(player);

    drain_events();
    push_key(SDLK_SPACE);
    game_update(game); /* bomb dropped and lit: first fuse step */
    CHECK_INT_EQ(map_get_cell_value(map, x, y), CELL_BOMB | TTL4, "the bomb is lit");

    push_key(SDLK_p);
    game_update(game); /* pause */
    SDL_Delay(PAUSE_TEST_DELAY_MS);
    push_key(SDLK_p);
    game_update(game); /* resume, then bombs are updated */

    CHECK_INT_EQ(map_get_cell_value(map, x, y), CELL_BOMB | TTL4,
                 "the time spent in pause does not burn the fuse");

    game_free(game);
}

/* ---- saving and loading ---- */

/* Offsets in a save file: "BMBR", version, then the game fields (ints). */
#define SAVE_MAGIC_OFFSET 0
#define SAVE_VERSION_OFFSET 4
#define SAVE_NUM_LEVELS_OFFSET 8
#define SAVE_CURRENT_LEVEL_OFFSET 12
#define SAVE_PLAYER_X_OFFSET 20

static void push_ctrl_s(void) {
    SDL_Event event;

    memset(&event, 0, sizeof(event));
    event.type = SDL_KEYDOWN;
    event.key.type = SDL_KEYDOWN;
    event.key.state = SDL_PRESSED;
    event.key.keysym.sym = SDLK_s;
    event.key.keysym.mod = KMOD_LCTRL;

    SDL_PushEvent(&event);
}

static void patch_save_int(FILE *f, long offset, int value) {
    fseek(f, offset, SEEK_SET);
    fwrite(&value, sizeof(value), 1, f);
    rewind(f);
}

static FILE *saved_copy(struct game *game) {
    FILE *f = tmpfile();
    game_write(game, f);
    rewind(f);
    return f;
}

/* 1 if game_read accepted the file (the loaded game is freed). */
static int save_is_accepted(FILE *f) {
    rewind(f);
    struct game *loaded = game_read(f);

    if (loaded) {
        game_free(loaded);
    }

    rewind(f);
    return loaded != NULL;
}

static void test_save_roundtrip(void) {
    struct game *game = game_new();
    struct player *player = game_get_player(game);

    game_set_current_level(game, 1);
    player_set_x(player, 3);
    player_set_y(player, 4);

    FILE *f = saved_copy(game);
    struct game *loaded = game_read(f);
    fclose(f);

    CHECK(loaded != NULL, "a valid save is loaded");
    if (loaded) {
        CHECK_INT_EQ(game_get_current_level(loaded), 1, "level survives the save");
        CHECK_INT_EQ(player_get_x(game_get_player(loaded)), 3, "player x survives the save");
        CHECK_INT_EQ(player_get_y(game_get_player(loaded)), 4, "player y survives the save");
        game_free(loaded);
    }

    game_free(game);
}

static void test_damaged_saves_are_rejected(void) {
    struct game *game = game_new();
    FILE *full = saved_copy(game);

    fseek(full, 0, SEEK_END);
    long length = ftell(full);
    rewind(full);

    int rejected = 0;
    for (long cut = 0; cut < length; cut++) {
        FILE *f = tmpfile();
        for (long i = 0; i < cut; i++) {
            fputc(fgetc(full), f);
        }
        rewind(full);
        rejected += !save_is_accepted(f);
        fclose(f);
    }
    CHECK_INT_EQ(rejected, length, "every truncated save is rejected");

    patch_save_int(full, SAVE_MAGIC_OFFSET, 0x12345678);
    CHECK_INT_EQ(save_is_accepted(full), 0, "a file without the save signature is rejected");
    fclose(full);

    full = saved_copy(game);
    patch_save_int(full, SAVE_VERSION_OFFSET, 999);
    CHECK_INT_EQ(save_is_accepted(full), 0, "an unknown save version is rejected");
    fclose(full);

    full = saved_copy(game);
    patch_save_int(full, SAVE_NUM_LEVELS_OFFSET, 1000);
    CHECK_INT_EQ(save_is_accepted(full), 0, "an absurd number of levels is rejected");
    fclose(full);

    full = saved_copy(game);
    patch_save_int(full, SAVE_CURRENT_LEVEL_OFFSET, 5);
    CHECK_INT_EQ(save_is_accepted(full), 0, "a current level that does not exist is rejected");
    fclose(full);

    full = saved_copy(game);
    patch_save_int(full, SAVE_PLAYER_X_OFFSET, 50);
    CHECK_INT_EQ(save_is_accepted(full), 0, "a player outside the current map is rejected");
    fclose(full);

    game_free(game);
}

static int file_exists(const char *path) {
    struct stat st;
    return stat(path, &st) == 0;
}

/* Ctrl+S while the save cannot be written: report it and keep playing,
 * and never damage the save already on disk. */
static void test_failed_save_keeps_playing(const char *game_dir) {
    struct game *game = game_new();
    char dir[] = "/tmp/bombeirb_test_XXXXXX";

    if (!mkdtemp(dir) || chdir(dir) != 0) {
        CHECK(0, "cannot create a temporary folder");
        game_free(game);
        return;
    }

    /* No backup/ folder at all. */
    drain_events();
    push_ctrl_s();
    CHECK_INT_EQ(game_update(game), GAME_RUNNING, "no backup folder: the game goes on");

    /* backup/data.bin exists, but the temporary file cannot be created. */
    mkdir("backup", 0700);
    FILE *old = fopen("backup/data.bin", "wb");
    fputs("OLD", old);
    fclose(old);
    mkdir("backup/data.bin.tmp", 0700);

    push_ctrl_s();
    CHECK_INT_EQ(game_update(game), GAME_RUNNING, "unwritable save: the game goes on");

    old = fopen("backup/data.bin", "rb");
    char content[8] = {0};
    CHECK(old && fread(content, 1, sizeof(content) - 1, old) == 3 && strcmp(content, "OLD") == 0,
          "the previous save is left intact");
    if (old) {
        fclose(old);
    }

    rmdir("backup/data.bin.tmp");
    remove("backup/data.bin");
    rmdir("backup");

    if (chdir(game_dir) != 0) {
        CHECK(0, "cannot go back to the game folder");
    }
    rmdir(dir);

    game_free(game);
}

static void test_successful_save_quits_and_reloads(const char *game_dir) {
    struct game *game = game_new();
    char dir[] = "/tmp/bombeirb_test_XXXXXX";

    if (!mkdtemp(dir) || chdir(dir) != 0 || mkdir("backup", 0700) != 0) {
        CHECK(0, "cannot create a temporary save folder");
        game_free(game);
        return;
    }

    drain_events();
    push_ctrl_s();
    CHECK_INT_EQ(game_update(game), GAME_QUIT, "Ctrl+S saves then quits");
    CHECK(!file_exists("backup/data.bin.tmp"), "no temporary file is left behind");

    char save_path[4096];
    char backup_dir[4096];
    snprintf(save_path, sizeof(save_path), "%s/backup/data.bin", dir);
    snprintf(backup_dir, sizeof(backup_dir), "%s/backup", dir);

    /* Leave the temporary folder before removing it; the save is read
     * through its absolute path. */
    if (chdir(game_dir) != 0) {
        CHECK(0, "cannot go back to the game folder");
    }

    FILE *f = fopen(save_path, "rb");
    CHECK(f != NULL, "the save file is written");
    if (f) {
        CHECK_INT_EQ(save_is_accepted(f), 1, "the written save can be loaded back");
        fclose(f);
    }

    remove(save_path);
    rmdir(backup_dir);
    rmdir(dir);

    game_free(game);
}

/* The view opens the window at the size of the current level on its first
 * display (the logic itself never touches the video). */
static void test_view_fits_the_window_to_the_level(void) {
    struct game *game = game_new();
    struct map *map = game_get_current_map(game);
    struct view *view = view_new();

    view_display(view, game);

    SDL_Surface *screen = SDL_GetVideoSurface();
    CHECK(screen != NULL, "the first display opens the window");

    if (screen != NULL) {
        CHECK_INT_EQ(screen->w, SIZE_BLOC * map_get_width(map), "window as wide as the level");
        CHECK_INT_EQ(screen->h, SIZE_BLOC * map_get_height(map) + BANNER_HEIGHT + LINE_HEIGHT,
                     "window as high as the level plus the banner");
    }

    view_display(view, game);
    CHECK(SDL_GetVideoSurface() == screen, "a level of the same size keeps the window");

    view_free(view);
    game_free(game);
}

void suite_game(void) {
    char previous_dir[4096];

    if (!getcwd(previous_dir, sizeof(previous_dir)) || chdir(GAME_DIR) != 0) {
        CHECK(0, "cannot enter the game folder " GAME_DIR);
        return;
    }

    /* Headless video: SDL 1.2 delivers keyboard events only with video. */
    setenv("SDL_VIDEODRIVER", "dummy", 1);

    if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) {
        CHECK(0, "SDL video (dummy driver) init failed");
    } else {
        test_keys_after_door_apply_to_new_level();
        test_arrival_on_the_door_back();
        test_arrival_never_inside_an_obstacle();
        test_bomb_on_left_level_still_explodes();
        test_reaching_the_princess_wins();
        test_enter_opens_the_facing_door_with_a_key();
        test_moves_are_ignored_while_paused();
        test_pause_freezes_bombs();
        test_save_roundtrip();
        test_damaged_saves_are_rejected();
        test_view_fits_the_window_to_the_level();

        char game_dir[4096];
        if (getcwd(game_dir, sizeof(game_dir))) {
            test_successful_save_quits_and_reloads(game_dir);
            test_failed_save_keeps_playing(game_dir);
        }
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
    }

    if (chdir(previous_dir) != 0) {
        CHECK(0, "cannot restore the working directory");
    }
}
