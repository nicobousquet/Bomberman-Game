#include "../include/game.h"
#include "../include/map.h"
#include "../include/monster_ai.h"
#include "../include/events.h"
#include "../include/constant.h"
#include "../include/misc.h"
#include "../include/timer.h"
#include <assert.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

/** Save files start with this signature, then the format version. */
#define SAVE_MAGIC "BMBR"
#define SAVE_MAGIC_LENGTH 4
#define SAVE_FORMAT_VERSION 1

/** The save is written here first, then renamed over BACKUP_FILE. */
#define BACKUP_TMP_FILE BACKUP_FILE ".tmp"

/**
 * @struct game
 * @brief Structure representing the game.
 */
struct game {
    struct map **list_maps; /**< List of game maps */
    int num_levels; /**< Number of game maps */
    int current_level; /**< Current level */
    struct player *player; /**< Player of the game */
    int is_paused; /**< Is the game paused ? */
    struct timer *pause_timer; /**< Started when the current pause began; not saved */
};

struct game *game_new(void) {

    struct game *game = xmalloc(sizeof(struct game));

    memset(game, 0, sizeof(struct game));

    FILE *data_file = fopen(GAME_DATA_FILE, "r");

    if (!data_file) {
        perror("fopen data file");
        exit(EXIT_FAILURE);
    }

    int x_player, y_player;
    char name_pattern[50];

    if (fscanf(data_file, "%i\n%i:%i,%i\n%49s", &game->num_levels, &game->current_level, &x_player, &y_player, name_pattern) != 5) {
        fprintf(stderr, "Error reading data from %s\n", GAME_DATA_FILE);
        exit(EXIT_FAILURE);
    }

    fclose(data_file);

    if (game->num_levels < 1 || game->num_levels > MAX_LEVELS
        || game->current_level < 0 || game->current_level >= game->num_levels) {
        fprintf(stderr, "Invalid levels in %s: %d level(s), starting at level %d\n",
                GAME_DATA_FILE, game->num_levels, game->current_level);
        exit(EXIT_FAILURE);
    }

    game->player = player_new(x_player, y_player, NUM_BOMBS_MAX);
    game->is_paused = 0;
    game->pause_timer = timer_new();
    game->list_maps = xmalloc(game->num_levels * sizeof(struct map *));

    char map_filename[100];

    for (int i = 0; i < game->num_levels; i++) {
        snprintf(map_filename, sizeof(map_filename), "%s/%s_%i", MAPS_FOLDER, name_pattern, i);
        game->list_maps[i] = map_new(map_filename);
    }

    if (!map_is_inside(game_get_current_map(game), x_player, y_player)) {
        fprintf(stderr, "Invalid player position in %s: (%d,%d) is outside level %d\n",
                GAME_DATA_FILE, x_player, y_player, game->current_level);
        exit(EXIT_FAILURE);
    }

    return game;
}

void game_free(struct game *game) {
    assert(game);
    assert(game->list_maps);
    assert(game->player);

    player_free(game->player);

    for (int i = 0; i < game->num_levels; i++) {
        map_free(game->list_maps[i]);
    }

    free(game->list_maps);
    timer_free(game->pause_timer);
    free(game);
}

void game_write(struct game *game, FILE *file) {
    assert(game);
    assert(file);

    int version = SAVE_FORMAT_VERSION;

    fwrite(SAVE_MAGIC, SAVE_MAGIC_LENGTH, 1, file);
    fwrite(&version, sizeof(version), 1, file);
    fwrite(&game->num_levels, sizeof(game->num_levels), 1, file);
    fwrite(&game->current_level, sizeof(game->current_level), 1, file);
    fwrite(&game->is_paused, sizeof(game->is_paused), 1, file);

    player_write(game->player, file);

    for (int i = 0; i < game->num_levels; i++) {
        map_write(game->list_maps[i], file);
    }
}

static int read_save_header(FILE *file) {
    char magic[SAVE_MAGIC_LENGTH];
    int version = 0;

    return read_value(file, magic, SAVE_MAGIC_LENGTH)
           && memcmp(magic, SAVE_MAGIC, SAVE_MAGIC_LENGTH) == 0
           && read_value(file, &version, sizeof(version))
           && version == SAVE_FORMAT_VERSION;
}

// Reads levels, player and maps. Returns 0 if anything is missing or invalid;
// what was read so far stays in `game`, for free_partial_game.
static int read_game_state(struct game *game, FILE *file) {
    if (!read_value(file, &game->num_levels, sizeof(game->num_levels))
        || !read_value(file, &game->current_level, sizeof(game->current_level))
        || !read_value(file, &game->is_paused, sizeof(game->is_paused))
        || game->num_levels < 1 || game->num_levels > MAX_LEVELS
        || game->current_level < 0 || game->current_level >= game->num_levels
        || (game->is_paused != 0 && game->is_paused != 1)) {
        return 0;
    }

    if ((game->player = player_read(file)) == NULL) {
        return 0;
    }

    game->list_maps = xcalloc(game->num_levels, sizeof(struct map *));

    for (int i = 0; i < game->num_levels; i++) {
        if ((game->list_maps[i] = map_read(file)) == NULL) {
            return 0;
        }
    }

    return map_is_inside(game->list_maps[game->current_level], player_get_x(game->player), player_get_y(game->player));
}

// Frees a game whose loading failed: maybe no player nor maps yet.
static void free_partial_game(struct game *game) {
    if (game->player) {
        player_free(game->player);
    }

    if (game->list_maps) {
        for (int i = 0; i < game->num_levels; i++) {
            if (game->list_maps[i]) {
                map_free(game->list_maps[i]);
            }
        }

        free(game->list_maps);
    }

    free(game);
}

struct game *game_read(FILE *file) {
    assert(file);

    struct game *game = xmalloc(sizeof(struct game));

    memset(game, 0, sizeof(struct game));

    if (!read_save_header(file) || !read_game_state(game, file)) {
        free_partial_game(game);
        return NULL;
    }

    // timer_read rebased every timer on the current time: a game saved in
    // pause is resumed as if its pause had just begun.
    game->pause_timer = timer_new();
    timer_start(game->pause_timer, 0);

    return game;
}

struct map *game_get_current_map(struct game *game) {
    assert(game);
    assert(game->list_maps);
    assert(game->list_maps[game->current_level]);

    return game->list_maps[game->current_level];
}

struct player *game_get_player(struct game *game) {
    assert(game);
    assert(game->player);

    return game->player;
}

void game_set_current_level(struct game *game, int level) {
    assert(game);
    assert(level >= 0 && level < game->num_levels);

    game->current_level = level;
}

int game_get_current_level(struct game *game) {
    assert(game);
    assert(game->current_level >= 0 && game->current_level <= game->num_levels - 1);

    return game->current_level;
}

// Puts the player where they arrive on the current level, coming from
// previous_level: on the door leading back (as the rules require), otherwise
// where they stand if that cell is free on this map, otherwise on the first
// free cell (so they never end up outside the map or inside an obstacle).
static void place_player_on_arrival(struct game *game, int previous_level) {
    struct map *map = game_get_current_map(game);
    struct player *player = game_get_player(game);

    int x = player_get_x(player);
    int y = player_get_y(player);

    if (!map_find_door_to_level(map, previous_level, &x, &y)
        && !map_is_free_cell(map, x, y)
        && !map_find_free_cell(map, &x, &y)) {
        fprintf(stderr, "Level %d has no free cell for the player\n", game->current_level);
        exit(EXIT_FAILURE);
    }

    player_set_x(player, x);
    player_set_y(player, y);
}

static void change_current_level(struct game *game, int level) {
    assert(game);

    int previous_level = game->current_level;

    game_set_current_level(game, level);
    place_player_on_arrival(game, previous_level);

    events_emit(EVENT_LEVEL_CHANGED);

    player_set_num_bombs(game_get_player(game), NUM_BOMBS_MAX);
}

// Pauses or resumes the game. Timers run on the wall clock, so on resume
// they are all delayed by the time spent in pause: bombs (on every level),
// monsters and the player's invincibility pick up where they stopped.
static void toggle_pause(struct game *game) {
    if (!game->is_paused) {
        game->is_paused = 1;
        timer_start(game->pause_timer, 0);
        return;
    }

    int pause_duration = timer_get_elapsed(game->pause_timer);

    for (int i = 0; i < game->num_levels; i++) {
        map_delay_timers(game->list_maps[i], pause_duration);
    }

    timer_delay(player_get_timer_invincibility(game->player), pause_duration);

    game->is_paused = 0;
}

// Writes the save to a temporary file then renames it over BACKUP_FILE, so a
// failure never damages an existing save. Returns 1 on success; on failure the
// error is reported and the game can go on.
static int save_game(struct game *game) {
    assert(game);

    FILE *file = fopen(BACKUP_TMP_FILE, "wb");

    if (!file) {
        fprintf(stderr, "Cannot save the game in %s: %s\n", BACKUP_TMP_FILE, strerror(errno));
        return 0;
    }

    game_write(game, file);

    int is_written = !ferror(file);

    if (fclose(file) != 0) {
        is_written = 0;
    }

    if (!is_written || rename(BACKUP_TMP_FILE, BACKUP_FILE) != 0) {
        fprintf(stderr, "Cannot save the game in %s: %s\n", BACKUP_FILE, strerror(errno));
        remove(BACKUP_TMP_FILE);
        return 0;
    }

    printf("#########################################\n");
    printf("  Current game saved in %s\n", BACKUP_FILE);
    printf("#########################################\n");

    return 1;
}

// Enter: open the door the player faces, if it is closed and a key is left.
static void open_facing_door(struct map *map, struct player *player) {
    int x = direction_get_x(player_get_direction(player), player_get_x(player), 1);
    int y = direction_get_y(player_get_direction(player), player_get_y(player), 1);

    if (!map_is_inside(map, x, y)) {
        return;
    }

    unsigned char cell = map_get_cell_value(map, x, y);

    if (cell_get_type(cell) == CELL_DOOR && door_get_status(cell) == CLOSED && player_get_num_keys(player)) {
        map_set_cell_value(map, x, y, door_open(cell));
        player_dec_num_keys(player);
        events_emit(EVENT_DOOR_OPENED);
    }
}

// Move the player, then go through the door or reach the princess it lands on.
static enum game_status move_player(struct game *game, enum direction direction) {
    struct map *map = game_get_current_map(game);
    struct player *player = game_get_player(game);

    if (!map_move_player(map, player, direction)) {
        return GAME_RUNNING;
    }

    unsigned char cell = map_get_cell_value(map, player_get_x(player), player_get_y(player));

    if (cell == (CELL_SCENERY | SCENERY_PRINCESS)) {
        return GAME_WON;
    }

    if (cell_get_type(cell) == CELL_DOOR) {
        int level = door_get_level(cell);

        if (level < game->num_levels) {
            change_current_level(game, level);
        } else {
            fprintf(stderr, "Warning: door points to invalid level %d (ignored)\n", level);
        }
    }

    return GAME_RUNNING;
}

// Commands that work only while playing. The current map is read again for
// every command: a door taken by a previous command of the same tick changes
// the level.
static enum game_status play_command(struct game *game, enum game_command command) {
    switch (command) {
        case COMMAND_MOVE_NORTH:
            return move_player(game, NORTH);

        case COMMAND_MOVE_SOUTH:
            return move_player(game, SOUTH);

        case COMMAND_MOVE_EAST:
            return move_player(game, EAST);

        case COMMAND_MOVE_WEST:
            return move_player(game, WEST);

        case COMMAND_DROP_BOMB:
            map_set_bomb(game_get_current_map(game), game_get_player(game));
            return GAME_RUNNING;

        case COMMAND_OPEN_DOOR:
            open_facing_door(game_get_current_map(game), game_get_player(game));
            return GAME_RUNNING;

        default:
            return GAME_RUNNING;
    }
}

static enum game_status handle_command(struct game *game, enum game_command command) {
    switch (command) {
        case COMMAND_QUIT:
            return GAME_QUIT;

        case COMMAND_SAVE:
            // Even in pause: quit only once the game is safely saved.
            return save_game(game) ? GAME_QUIT : GAME_RUNNING;

        case COMMAND_PAUSE:
            toggle_pause(game);
            return GAME_RUNNING;

        default:
            return game->is_paused ? GAME_RUNNING : play_command(game, command);
    }
}

// Applies the commands in order, stopping at the first one that ends the game.
static enum game_status handle_commands(struct game *game, const enum game_command *commands, int num_commands) {
    for (int i = 0; i < num_commands; i++) {
        enum game_status status = handle_command(game, commands[i]);

        if (status != GAME_RUNNING) {
            return status;
        }
    }

    return GAME_RUNNING;
}

enum game_status game_update(struct game *game, const enum game_command *commands, int num_commands) {
    assert(game);
    assert(num_commands >= 0);
    assert(commands != NULL || num_commands == 0);

    struct player *player = game_get_player(game);

    assert(player);

    enum game_status status = handle_commands(game, commands, num_commands);

    if (status != GAME_RUNNING) {
        return status;
    }

    // Fetched after the commands: the player may just have gone through a door.
    struct map *map = game_get_current_map(game);

    assert(map);

    if (!game->is_paused) {
        // Bombs left on other levels keep ticking and still explode on time.
        for (int i = 0; i < game->num_levels; i++) {
            map_update_bombs(game->list_maps[i], player, game->list_maps[i] == map);
        }

        monster_ai_update(map, player);
    }

    if (player_get_num_lives(player) == 0) {
        return GAME_LOST;
    }

    return GAME_RUNNING;
}
