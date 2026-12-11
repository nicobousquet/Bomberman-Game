// Drawing a game: the cells of the current level, its monsters, the player
// and the status banner below. Only reads the game state.
#include "../include/view.h"
#include "../include/map.h"
#include "../include/sprites.h"
#include "../include/window.h"
#include "../include/constant.h"
#include "../include/misc.h"
#include <assert.h>
#include <stdlib.h>

/**
 * @brief Structure representing a view.
 */
struct view {
    struct sprites *sprites; /**< The game's images */
    SDL_Surface *window;     /**< The window, NULL until the first display */
    int width;               /**< Width (in cells) of the level the window fits */
    int height;              /**< Height (in cells) of the level the window fits */
};

struct view *view_new(void) {
    struct view *view = xmalloc(sizeof(struct view));

    view->sprites = sprites_new();
    view->window = NULL;
    view->width = 0;
    view->height = 0;

    return view;
}

void view_free(struct view *view) {
    assert(view);

    sprites_free(view->sprites);
    // view->window is the SDL video surface returned by SDL_SetVideoMode:
    // it is owned by SDL and released by SDL_Quit(), so it must not be freed
    // with SDL_FreeSurface here.
    free(view);
}

// Opens the window, or resizes it when the player reached a level of another size.
static void fit_window(struct view *view, struct map *map) {
    int width = map_get_width(map);
    int height = map_get_height(map);

    if (view->window != NULL && width == view->width && height == view->height) {
        return;
    }

    view->window = window_create(SIZE_BLOC * width, SIZE_BLOC * height + BANNER_HEIGHT + LINE_HEIGHT);
    view->width = width;
    view->height = height;
}

static void display_cell(struct view *view, unsigned char cell, int x, int y) {
    switch (cell_get_type(cell)) {
        case CELL_SCENERY:
            window_display_image(view->window, sprites_get_scenery(view->sprites, (enum scenery_type) cell_get_subtype(cell)), x, y);
            break;

        case CELL_BOX:
            window_display_image(view->window, sprites_get_box(view->sprites), x, y);
            break;

        case CELL_BONUS:
            window_display_image(view->window, sprites_get_bonus(view->sprites, (enum bonus_type) cell_get_subtype(cell)), x, y);
            break;

        case CELL_KEY:
            window_display_image(view->window, sprites_get_key(view->sprites), x, y);
            break;

        case CELL_DOOR:
            window_display_image(view->window, sprites_get_door(view->sprites, door_get_status(cell)), x, y);
            break;

        case CELL_BOMB:
            window_display_image(view->window, sprites_get_bomb(view->sprites, cell_get_subtype(cell)), x, y);
            break;

        default:
            break;
    }
}

static void display_map(struct view *view, struct map *map) {
    for (int i = 0; i < map_get_width(map); i++) {
        for (int j = 0; j < map_get_height(map); j++) {
            display_cell(view, map_get_cell_value(map, i, j), i * SIZE_BLOC, j * SIZE_BLOC);
        }
    }

    for (struct monster_node *monster = map_get_monster_head(map); monster != NULL; monster = monster_node_get_next(monster)) {
        window_display_image(view->window, sprites_get_monster(view->sprites, monster_node_get_direction(monster)),
                             monster_node_get_x(monster) * SIZE_BLOC, monster_node_get_y(monster) * SIZE_BLOC);
    }
}

static void display_player(struct view *view, struct player *player) {
    window_display_image(view->window, sprites_get_player(view->sprites, player_get_direction(player)),
                         player_get_x(player) * SIZE_BLOC, player_get_y(player) * SIZE_BLOC);
}

// The banner under the level: level number | lives, bombs, range and keys.
static void display_banner(struct view *view, struct game *game) {
    struct map *map = game_get_current_map(game);
    struct player *player = game_get_player(game);
    struct sprites *sprites = view->sprites;
    SDL_Surface *window = view->window;

    int y = map_get_height(map) * SIZE_BLOC;

    for (int i = 0; i < map_get_width(map); i++) {
        window_display_image(window, sprites_get_banner_line(sprites), i * SIZE_BLOC, y);
    }

    int white_bloc = 0.5 * SIZE_BLOC;

    y = map_get_height(map) * SIZE_BLOC + LINE_HEIGHT;

    window_display_image(window, sprites_get_number(sprites, game_get_current_level(game) + 1), 0, y);
    window_display_image(window, sprites_get_banner_vertical_line(sprites), SIZE_BLOC, y);

    window_display_image(window, sprites_get_banner_life(sprites), white_bloc + SIZE_BLOC + LINE_HEIGHT, y);
    window_display_image(window, sprites_get_number(sprites, player_get_num_lives(player)), white_bloc + 2 * SIZE_BLOC + LINE_HEIGHT, y);

    window_display_image(window, sprites_get_banner_bomb(sprites), 2 * white_bloc + 3 * SIZE_BLOC + LINE_HEIGHT, y);
    window_display_image(window, sprites_get_number(sprites, player_get_num_bomb(player)), 2 * white_bloc + 4 * SIZE_BLOC + LINE_HEIGHT, y);

    window_display_image(window, sprites_get_banner_range(sprites), 3 * white_bloc + 5 * SIZE_BLOC + LINE_HEIGHT, y);
    window_display_image(window, sprites_get_number(sprites, player_get_range_bombs(player)), 3 * white_bloc + 6 * SIZE_BLOC + LINE_HEIGHT, y);

    window_display_image(window, sprites_get_key(sprites), 4 * white_bloc + 7 * SIZE_BLOC + LINE_HEIGHT, y);
    window_display_image(window, sprites_get_number(sprites, player_get_num_keys(player)), 4 * white_bloc + 8 * SIZE_BLOC + LINE_HEIGHT, y);
}

void view_display(struct view *view, struct game *game) {
    assert(view);
    assert(game);

    struct map *map = game_get_current_map(game);

    fit_window(view, map);
    window_clear(view->window);

    display_map(view, map);
    display_banner(view, game);
    display_player(view, game_get_player(game));

    window_refresh(view->window);
}
