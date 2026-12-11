// Drawing a map: its cells, then the monsters standing on it.
#include "../include/map.h"
#include "../include/constant.h"
#include <assert.h>

void map_display(struct map *map, SDL_Surface *window, struct sprites *sprites) {
    assert(map);
    assert(window);
    assert(sprites);

    for (int i = 0; i < map_get_width(map); i++) {
        for (int j = 0; j < map_get_height(map); j++) {
            int x = i * SIZE_BLOC;
            int y = j * SIZE_BLOC;

            unsigned char type = map_get_cell_value(map, i, j);

            switch (cell_get_type(type)) {
                case CELL_SCENERY:
                    window_display_image(window, sprites_get_scenery(sprites, (enum scenery_type) cell_get_subtype(type)), x, y);
                    break;

                case CELL_BOX:
                    window_display_image(window, sprites_get_box(sprites), x, y);
                    break;

                case CELL_BONUS:
                    window_display_image(window, sprites_get_bonus(sprites, (enum bonus_type) cell_get_subtype(type)), x, y);
                    break;

                case CELL_KEY:
                    window_display_image(window, sprites_get_key(sprites), x, y);
                    break;

                case CELL_DOOR:
                    window_display_image(window, sprites_get_door(sprites, door_get_status(type)), x, y);
                    break;

                case CELL_BOMB:
                    window_display_image(window, sprites_get_bomb(sprites, cell_get_subtype(type)), x, y);
                    break;

                default:
                    break;
            }
        }
    }

    for (struct monster_node *current = map_get_monster_head(map); current != NULL; current = monster_node_get_next(current)) {
        monster_node_display(current, window, sprites);
    }
}
