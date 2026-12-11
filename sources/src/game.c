#include "../include/game.h"
#include "../include/random.h"
#include "../include/bfs.h"
#include "../include/constant.h"
#include "../include/sound.h"
#include "../include/misc.h"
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
    struct sprites *sprites; /**< Sprites of the game */
    SDL_Surface *window; /**< The window containing the game */
    struct map **list_maps; /**< List of game maps */
    int num_levels; /**< Number of game maps */
    int current_level; /**< Current level */
    struct player *player; /**< Player of the game */
    int is_paused; /**< Is the game paused ? */
    Uint32 pause_start; /**< When the current pause began (SDL ticks); not saved */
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
    game->sprites = sprites_new();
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

    game->window = window_create(SIZE_BLOC * map_get_width(game_get_current_map(game)), SIZE_BLOC * map_get_height(game_get_current_map(game)) + BANNER_HEIGHT + LINE_HEIGHT);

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
    sprites_free(game->sprites);
    // game->window is the SDL video surface returned by SDL_SetVideoMode:
    // it is owned by SDL and released by SDL_Quit(), so it must not be freed
    // with SDL_FreeSurface here.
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

// Frees a game whose loading failed: no sprites nor window yet, maybe no maps.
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
    game->pause_start = SDL_GetTicks();
    game->sprites = sprites_new();
    game->window = window_create(SIZE_BLOC * map_get_width(game_get_current_map(game)), SIZE_BLOC * map_get_height(game_get_current_map(game)) + BANNER_HEIGHT + LINE_HEIGHT);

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

static void display_banner(struct game *game) {
    assert(game);

    struct map *map = game_get_current_map(game);
    struct player *player = game_get_player(game);

    int y = (map_get_height(map)) * SIZE_BLOC;

    for (int i = 0; i < map_get_width(map); i++) {
        window_display_image(game->window, sprites_get_banner_line(game->sprites), i * SIZE_BLOC, y);
    }

    int white_bloc = 0.5 * SIZE_BLOC;
    int x = 0;

    y = (map_get_height(map) * SIZE_BLOC) + LINE_HEIGHT;
    window_display_image(game->window, sprites_get_number(game->sprites, game_get_current_level(game) + 1), x, y);

    x = SIZE_BLOC;
    y = (map_get_height(map)) * SIZE_BLOC + LINE_HEIGHT;
    window_display_image(game->window, sprites_get_banner_vertical_line(game->sprites), x, y);

    x = white_bloc + SIZE_BLOC + LINE_HEIGHT;
    window_display_image(game->window, sprites_get_banner_life(game->sprites), x, y);

    x = white_bloc + 2 * SIZE_BLOC + LINE_HEIGHT;
    window_display_image(game->window, sprites_get_number(game->sprites, player_get_num_lives(player)), x, y);

    x = 2 * white_bloc + 3 * SIZE_BLOC + LINE_HEIGHT;
    window_display_image(game->window, sprites_get_banner_bomb(game->sprites), x, y);

    x = 2 * white_bloc + 4 * SIZE_BLOC + LINE_HEIGHT;
    window_display_image(game->window, sprites_get_number(game->sprites, player_get_num_bomb(game_get_player(game))), x, y);

    x = 3 * white_bloc + 5 * SIZE_BLOC + LINE_HEIGHT;
    window_display_image(game->window, sprites_get_banner_range(game->sprites), x, y);

    x = 3 * white_bloc + 6 * SIZE_BLOC + LINE_HEIGHT;
    window_display_image(game->window, sprites_get_number(game->sprites, player_get_range_bombs(player)), x, y);

    x = 4 * white_bloc + 7 * SIZE_BLOC + LINE_HEIGHT;
    window_display_image(game->window, sprites_get_key(game->sprites), x, y);

    x = 4 * white_bloc + 8 * SIZE_BLOC + LINE_HEIGHT;
    window_display_image(game->window, sprites_get_number(game->sprites, player_get_num_keys(player)), x, y);
}

void game_display(struct game *game) {
    assert(game);

    window_clear(game->window);

    map_display(game_get_current_map(game), game->window, game->sprites);
    display_banner(game);
    player_display(game_get_player(game), game->window, game->sprites);

    window_refresh(game->window);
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

    sound_play(SOUND_LEVEL);

    player_set_num_bombs(game_get_player(game), NUM_BOMBS_MAX);

    game->window = window_create(SIZE_BLOC * map_get_width(game_get_current_map(game)), SIZE_BLOC * map_get_height(game_get_current_map(game)) + BANNER_HEIGHT + LINE_HEIGHT);
}

// Writes the save to a temporary file then renames it over BACKUP_FILE, so a
// failure never damages an existing save. Returns 1 on success; on failure the
// error is reported and the game can go on.
// Pauses or resumes the game. Timers run on the wall clock, so on resume
// they are all delayed by the time spent in pause: bombs (on every level),
// monsters and the player's invincibility pick up where they stopped.
static void toggle_pause(struct game *game) {
    if (!game->is_paused) {
        game->is_paused = 1;
        game->pause_start = SDL_GetTicks();
        return;
    }

    int pause_duration = (int) (SDL_GetTicks() - game->pause_start);

    for (int i = 0; i < game->num_levels; i++) {
        map_delay_timers(game->list_maps[i], pause_duration);
    }

    timer_delay(player_get_timer_invincibility(game->player), pause_duration);

    game->is_paused = 0;
}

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
        sound_play(SOUND_DOOR);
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

// Keys that work during the game. The current map is read again for every key:
// a door taken by a previous key of the same frame changes the level.
static enum game_status handle_game_key(struct game *game, SDLKey key) {
    switch (key) {
        case SDLK_UP:
            return move_player(game, NORTH);

        case SDLK_DOWN:
            return move_player(game, SOUTH);

        case SDLK_RIGHT:
            return move_player(game, EAST);

        case SDLK_LEFT:
            return move_player(game, WEST);

        case SDLK_SPACE:
            map_set_bomb(game_get_current_map(game), game_get_player(game));
            return GAME_RUNNING;

        case SDLK_RETURN:
            open_facing_door(game_get_current_map(game), game_get_player(game));
            return GAME_RUNNING;

        default:
            return GAME_RUNNING;
    }
}

static enum game_status handle_key(struct game *game, SDL_keysym keysym) {
    // Ctrl+S, even in pause: quit only once the game is safely saved.
    if (keysym.sym == SDLK_s && (keysym.mod & KMOD_CTRL)) {
        return save_game(game) ? GAME_QUIT : GAME_RUNNING;
    }

    if (keysym.sym == SDLK_p) {
        toggle_pause(game);
        return GAME_RUNNING;
    }

    return game->is_paused ? GAME_RUNNING : handle_game_key(game, keysym.sym);
}

static enum game_status input_keyboard(struct game *game) {
    assert(game);

    SDL_Event event = {0};

    while (SDL_PollEvent(&event)) {
        enum game_status status = GAME_RUNNING;

        if (event.type == SDL_QUIT) {
            status = GAME_QUIT;
        } else if (event.type == SDL_KEYDOWN) {
            status = handle_key(game, event.key.keysym);
        }

        if (status != GAME_RUNNING) {
            return status;
        }
    }

    return GAME_RUNNING;
}

enum game_status game_update(struct game *game) {
    assert(game);

    struct player *player = game_get_player(game);

    assert(player);

    enum game_status status = input_keyboard(game);

    if (status != GAME_RUNNING) {
        return status;
    }

    // Fetched after the input: the player may just have gone through a door.
    struct map *map = game_get_current_map(game);

    assert(map);

    if (!game->is_paused) {
        // Bombs left on other levels keep ticking and still explode on time.
        for (int i = 0; i < game->num_levels; i++) {
            map_update_bombs(game->list_maps[i], player, game->list_maps[i] == map);
        }

        map_update_monsters(map, player);
    }

    if (player_get_num_lives(player) == 0) {
        return GAME_LOST;
    }

    return GAME_RUNNING;
}
