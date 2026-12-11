#include "../include/game.h"
#include "../include/random.h"
#include "../include/bfs.h"
#include "../include/constant.h"
#include "../include/sound.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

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
};

struct game *game_new(void) {

    struct game *game = malloc(sizeof(struct game));

    if (!game) {
        fprintf(stderr, "Malloc failed line %d, file %s", __LINE__, __FILE__);
        exit(EXIT_FAILURE);
    }

    memset(game, 0, sizeof(struct game));

    FILE *data_file = fopen(GAME_DATA_FILE, "r");

    if (!data_file) {
        perror("fopen data file");
        exit(EXIT_FAILURE);
    }

    int x_player, y_player;
    char name_pattern[50];

    if (fscanf(data_file, "%i\n%i:%i,%i\n%49s", &game->num_levels, &game->current_level, &x_player, &y_player, name_pattern) != 5) {
        perror("Error reading data from game_data.txt");
        exit(EXIT_FAILURE);
    }

    fclose(data_file);

    game->player = player_new(x_player, y_player, NUM_BOMBS_MAX);
    game->is_paused = 0;
    game->sprites = sprites_new();
    game->list_maps = malloc(game->num_levels * sizeof(struct map *));

    if (!game->list_maps) {
        fprintf(stderr, "Malloc failed line %d, file %s", __LINE__, __FILE__);
        exit(EXIT_FAILURE);
    }

    char map_filename[100];

    for (int i = 0; i < game->num_levels; i++) {
        snprintf(map_filename, sizeof(map_filename), "%s/%s_%i", MAPS_FOLDER, name_pattern, i);
        game->list_maps[i] = map_new(map_filename);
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

    fwrite(&game->num_levels, sizeof(game->num_levels), 1, file);
    fwrite(&game->current_level, sizeof(game->current_level), 1, file);
    fwrite(&game->is_paused, sizeof(game->is_paused), 1, file);

    player_write(game->player, file);

    for (int i = 0; i < game->num_levels; i++) {
        map_write(game->list_maps[i], file);
    }
}

struct game *game_read(FILE *file) {
    assert(file);

    struct game *game = malloc(sizeof(struct game));

    if (!game) {
        fprintf(stderr, "Malloc failed line %d, file %s", __LINE__, __FILE__);
        exit(EXIT_FAILURE);
    }

    memset(game, 0, sizeof(struct game));

    fread(&game->num_levels, sizeof(game->num_levels), 1, file);
    fread(&game->current_level, sizeof(game->current_level), 1, file);
    fread(&game->is_paused, sizeof(game->is_paused), 1, file);

    game->player = player_read(file);

    game->list_maps = malloc(game->num_levels * sizeof(struct map *));

    if (!game->list_maps) {
        fprintf(stderr, "Malloc failed line %d, file %s", __LINE__, __FILE__);
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < game->num_levels; i++) {
        game->list_maps[i] = map_read(file);
    }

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

static void save_game(struct game *game) {
    assert(game);

    FILE *file = fopen(BACKUP_FILE, "wb");

    if (file) {
        game_write(game, file);

        fclose(file);

        printf("#########################################\n");
        printf("  Current game saved in %s\n", BACKUP_FILE);
        printf("#########################################\n");
    } else {
        perror("fopen save_game");
        exit(EXIT_FAILURE);
    }
}

static enum game_status input_keyboard(struct game *game) {
    assert(game);

    SDL_Event event = {0};
    struct player *player = game_get_player(game);

    while (SDL_PollEvent(&event)) {

        // Re-read for every event: a door may have changed the level.
        struct map *map = game_get_current_map(game);
        int has_moved = 0;

        if (game->is_paused) {

            switch (event.type) {

                case SDL_QUIT:
                    return GAME_QUIT;

                case SDL_KEYDOWN: {
                    switch (event.key.keysym.sym) {

                        // case ctrl + s
                        case SDLK_s:
                            if (event.key.keysym.mod & KMOD_CTRL) {
                                save_game(game);
                                return GAME_QUIT;
                            }

                            break;

                        case SDLK_p:
                            game->is_paused = !game->is_paused;
                            break;

                        default:
                            break;
                    }
                }

                default:
                    break;
            }
        } else {

            switch (event.type) {

                case SDL_QUIT:
                    return GAME_QUIT;

                case SDL_KEYDOWN: {
                    switch (event.key.keysym.sym) {

                        // case ctrl + s
                        case SDLK_s:
                            if (event.key.keysym.mod & KMOD_CTRL) {
                                save_game(game);
                                return GAME_QUIT;
                            }

                            break;

                        case SDLK_UP:

                            if (map_move_player(map, player, NORTH)) {
                                has_moved = 1;
                            }

                            break;

                        case SDLK_DOWN:

                            if (map_move_player(map, player, SOUTH)) {
                                has_moved = 1;
                            }

                            break;

                        case SDLK_RIGHT:

                            if (map_move_player(map, player, EAST)) {
                                has_moved = 1;
                            }

                            break;

                        case SDLK_LEFT:

                            if (map_move_player(map, player, WEST)) {
                                has_moved = 1;
                            }

                            break;

                        case SDLK_SPACE:
                            map_set_bomb(map, player);
                            break;

                        case SDLK_p:
                            game->is_paused = !game->is_paused;
                            break;

                            // if pressing enter while looking toward the door
                        case SDLK_RETURN: {

                            int x_next_player = direction_get_x(player_get_direction(player), player_get_x(player), 1);
                            int y_next_player = direction_get_y(player_get_direction(player), player_get_y(player), 1);

                            if (map_is_inside(map, x_next_player, y_next_player)) {
                                unsigned char type = map_get_cell_value(map, x_next_player, y_next_player);

                                if (((type & 0xf1) == (CELL_DOOR | CLOSED)) && player_get_num_keys(player)) {
                                    // opening the door
                                    map_set_cell_value(map, x_next_player, y_next_player, type & 0xfe);
                                    player_dec_num_keys(player);
                                    sound_play(SOUND_DOOR);
                                }
                            }

                            break;
                        }

                        default:
                            break;
                    }

                    if (has_moved) {

                        unsigned char cell = map_get_cell_value(map, player_get_x(player), player_get_y(player));

                        if ((cell & 0xf0) == CELL_DOOR) {
                            int level = (cell & 0x0e) / 2;

                            if (level >= 0 && level < game->num_levels) {
                                change_current_level(game, level);
                            } else {
                                fprintf(stderr, "Warning: door points to invalid level %d (ignored)\n", level);
                            }

                        } else if (cell == (CELL_SCENERY | SCENERY_PRINCESS)) {
                            return GAME_WON;
                        }
                    }

                    break;
                }

                default:
                    break;
            }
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
