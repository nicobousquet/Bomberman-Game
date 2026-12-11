#include "../sources/include/game.h"
#include "../sources/include/map.h"
#include "../sources/include/player.h"
#include "../sources/include/cell_types.h"
#include "../sources/include/timer.h"
#include "../sources/include/events.h"
#include "../sources/include/view.h"
#include "../sources/include/constant.h"
#include "../sources/include/misc.h"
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

/* One game tick with the given commands, in this order. */
#define PLAY(game, ...) \
    game_update((game), (const enum game_command[]) {__VA_ARGS__}, \
                (int) (sizeof((enum game_command[]) {__VA_ARGS__}) / sizeof(enum game_command)))

/* One game tick without any command. */
#define TICK(game) game_update((game), NULL, 0)

/* Keys queued in the same frame as a level change must act on the new level,
 * never on the level the player just left. */
static void test_keys_after_door_apply_to_new_level(void) {
    struct game *game = game_new();
    struct player *player = game_get_player(game);
    struct map *old_level = game_get_current_map(game);

    map_set_cell_value(old_level, DOOR_X, DOOR_Y, CELL_DOOR | LEVEL2 | OPENED);
    player_set_x(player, DOOR_X - 1);
    player_set_y(player, DOOR_Y);

    PLAY(game, COMMAND_MOVE_EAST,   /* step onto the door -> level 1 */
               COMMAND_DROP_BOMB); /* same tick: drop a bomb */
    TICK(game);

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

    events_clear();
    PLAY(game, COMMAND_MOVE_EAST);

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

    PLAY(game, COMMAND_MOVE_EAST);

    CHECK_INT_EQ(game_get_current_level(game), 1, "door leads to level 1");
    CHECK_INT_EQ(map_is_free_cell(game_get_current_map(game), player_get_x(player), player_get_y(player)), 1,
                 "player lands on a free cell of the new level");

    game_free(game);
}

/* A door to a level where the player cannot be placed is not taken: the game
 * goes on, on the same level. */
static void test_door_to_a_full_level_is_not_taken(void) {
    struct game *game = game_new();
    struct map *full_level = get_level(game, 1);

    for (int x = 0; x < map_get_width(full_level); x++) {
        for (int y = 0; y < map_get_height(full_level); y++) {
            map_set_cell_value(full_level, x, y, CELL_SCENERY | SCENERY_STONE);
        }
    }
    stand_before_door(game);

    events_clear();
    CHECK_INT_EQ(PLAY(game, COMMAND_MOVE_EAST), GAME_RUNNING, "a door to a full level does not stop the game");
    CHECK_INT_EQ(game_get_current_level(game), 0, "the player stays on their level");
    CHECK_INT_EQ(events_take(EVENT_LEVEL_CHANGED), 0, "no level change is reported");

    game_free(game);
}

static void test_bomb_on_left_level_still_explodes(void) {
    struct game *game = game_new();
    struct map *old_level = game_get_current_map(game);

    stand_before_door(game);
    map_set_cell_value(old_level, DOOR_X - 1, DOOR_Y - 1, CELL_BOX); /* north of the bomb */

    PLAY(game, COMMAND_DROP_BOMB,  /* bomb on level 0 */
               COMMAND_MOVE_EAST); /* then leave for level 1 */

    CHECK_INT_EQ(game_get_current_level(game), 1, "player left level 0");
    CHECK(map_get_bomb_head(old_level) != NULL, "the bomb stayed on level 0");

    for (int i = 0; i < 12 && map_get_bomb_head(old_level) != NULL; i++) {
        timer_set_start_time(bomb_node_get_timer(map_get_bomb_head(old_level)), -100000);
        TICK(game);
    }

    CHECK(map_get_bomb_head(old_level) == NULL, "the bomb on level 0 exploded anyway");
    CHECK_INT_EQ(map_get_cell_value(old_level, DOOR_X - 1, DOOR_Y - 1), CELL_EMPTY,
                 "its explosion destroyed the box on level 0");

    game_free(game);
}

/* ---- commands ---- */

static void test_reaching_the_princess_wins(void) {
    struct game *game = game_new();
    struct player *player = game_get_player(game);

    map_set_cell_value(game_get_current_map(game), DOOR_X, DOOR_Y, CELL_SCENERY | SCENERY_PRINCESS);
    player_set_x(player, DOOR_X - 1);
    player_set_y(player, DOOR_Y);

    CHECK_INT_EQ(PLAY(game, COMMAND_MOVE_EAST), GAME_WON, "stepping on the princess wins the game");

    game_free(game);
}

static void test_quit_stops_at_once(void) {
    struct game *game = game_new();

    CHECK_INT_EQ(PLAY(game, COMMAND_QUIT, COMMAND_DROP_BOMB), GAME_QUIT, "quit ends the game");
    CHECK(map_get_bomb_head(game_get_current_map(game)) == NULL, "commands after quit are ignored");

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

    events_clear();
    PLAY(game, COMMAND_OPEN_DOOR);

    CHECK_INT_EQ(map_get_cell_value(map, DOOR_X, DOOR_Y), CELL_DOOR | LEVEL2 | CLOSED,
                 "without a key the door stays closed");
    CHECK_INT_EQ(events_take(EVENT_DOOR_OPENED), 0, "a door that stays closed is not reported");

    player_inc_num_keys(player);
    PLAY(game, COMMAND_OPEN_DOOR);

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

    PLAY(game, COMMAND_PAUSE, COMMAND_MOVE_EAST, COMMAND_MOVE_SOUTH, COMMAND_DROP_BOMB);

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

    PLAY(game, COMMAND_DROP_BOMB); /* bomb dropped and lit: first fuse step */
    CHECK_INT_EQ(map_get_cell_value(map, x, y), CELL_BOMB | TTL4, "the bomb is lit");

    PLAY(game, COMMAND_PAUSE); /* pause */
    SDL_Delay(PAUSE_TEST_DELAY_MS);
    PLAY(game, COMMAND_PAUSE); /* resume, then bombs are updated */

    CHECK_INT_EQ(map_get_cell_value(map, x, y), CELL_BOMB | TTL4,
                 "the time spent in pause does not burn the fuse");

    game_free(game);
}

/* ---- saving and loading ---- */

/* Offsets in a save file: "BMBR", version, then the game fields (4-byte ints). */
#define SAVE_MAGIC_OFFSET 0
#define SAVE_VERSION_OFFSET 4
#define SAVE_NUM_LEVELS_OFFSET 8
#define SAVE_CURRENT_LEVEL_OFFSET 12
#define SAVE_PLAYER_X_OFFSET 20

static void patch_save_int(FILE *f, long offset, int value) {
    fseek(f, offset, SEEK_SET);
    write_int(f, value);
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
    CHECK_INT_EQ(PLAY(game, COMMAND_SAVE), GAME_RUNNING, "no backup folder: the game goes on");

    /* backup/data.bin exists, but the temporary file cannot be created. */
    mkdir("backup", 0700);
    FILE *old = fopen("backup/data.bin", "wb");
    fputs("OLD", old);
    fclose(old);
    mkdir("backup/data.bin.tmp", 0700);

    CHECK_INT_EQ(PLAY(game, COMMAND_SAVE), GAME_RUNNING, "unwritable save: the game goes on");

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

    CHECK_INT_EQ(PLAY(game, COMMAND_SAVE), GAME_QUIT, "Ctrl+S saves then quits");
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

/* ---- loading a new game ---- */

static void write_file(const char *path, const char *content) {
    FILE *file = fopen(path, "w");

    if (file) {
        fputs(content, file);
        fclose(file);
    }
}

/* Runs game_new in a temporary game folder holding this data file (none if
 * NULL) and this level 0 (none if NULL), then removes the folder. */
static struct game *new_game_from(const char *game_dir, const char *data, const char *map_0) {
    char dir[] = "/tmp/bombeirb_test_XXXXXX";

    if (!mkdtemp(dir) || chdir(dir) != 0 || mkdir("data", 0700) != 0 || mkdir("maps", 0700) != 0) {
        CHECK(0, "cannot create a temporary game folder");
        return NULL;
    }

    if (data) {
        write_file("data/game_data.txt", data);
    }

    if (map_0) {
        write_file("maps/map_0", map_0);
    }

    struct game *game = game_new();

    remove("data/game_data.txt");
    remove("maps/map_0");
    rmdir("data");
    rmdir("maps");

    if (chdir(game_dir) != 0) {
        CHECK(0, "cannot go back to the game folder");
    }
    rmdir(dir);

    return game;
}

#define SMALL_MAP "2:2\n0 0 0 0\n"

static void test_invalid_game_data_is_refused(const char *game_dir) {
    CHECK(new_game_from(game_dir, NULL, SMALL_MAP) == NULL, "no data file: no game");
    CHECK(new_game_from(game_dir, "nonsense\n", SMALL_MAP) == NULL, "unreadable data file: no game");
    CHECK(new_game_from(game_dir, "0\n0:1,0\nmap\n", SMALL_MAP) == NULL, "no level at all: no game");
    CHECK(new_game_from(game_dir, "2\n0:1,0\nmap\n", SMALL_MAP) == NULL, "a missing level file: no game");
    CHECK(new_game_from(game_dir, "1\n0:1,0\nmap\n", "2:2\n0 0 0\n") == NULL, "an invalid level: no game");
    CHECK(new_game_from(game_dir, "1\n0:5,5\nmap\n", SMALL_MAP) == NULL, "a player outside the level: no game");

    struct game *game = new_game_from(game_dir, "1\n0:1,0\nmap\n", SMALL_MAP);
    CHECK(game != NULL, "valid data and level: the game loads");
    if (game) {
        game_free(game);
    }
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

    /* Headless video, for the view test. */
    setenv("SDL_VIDEODRIVER", "dummy", 1);

    if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) {
        CHECK(0, "SDL video (dummy driver) init failed");
    } else {
        test_keys_after_door_apply_to_new_level();
        test_arrival_on_the_door_back();
        test_arrival_never_inside_an_obstacle();
        test_door_to_a_full_level_is_not_taken();
        test_bomb_on_left_level_still_explodes();
        test_reaching_the_princess_wins();
        test_quit_stops_at_once();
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
            test_invalid_game_data_is_refused(game_dir);
        }
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
    }

    if (chdir(previous_dir) != 0) {
        CHECK(0, "cannot restore the working directory");
    }
}
