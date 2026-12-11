// The player's moves on a map: walls, pushed boxes, picked items, doors,
// monsters and explosions met on the way.
#include "../include/map.h"
#include "../include/events.h"
#include <assert.h>

static int is_box_pushable(struct map *map, int x_dest, int y_dest) {
    assert(map);

    if (!map_is_inside(map, x_dest, y_dest)) {
        return 0;
    }

    if (cell_get_type(map_get_cell_value(map, x_dest, y_dest)) == CELL_EMPTY && map_get_monster_at(map, x_dest, y_dest) == NULL) {
        return 1;
    }

    return 0;
}

int map_move_player(struct map *map, struct player *player, enum direction direction) {
    assert(player);
    assert(map);

    int next_x = direction_get_x(direction, player_get_x(player), 1);
    int next_y = direction_get_y(direction, player_get_y(player), 1);

    if (!map_is_inside(map, next_x, next_y)) {
        return 0;
    }

    if (map_get_monster_at(map, next_x, next_y) != NULL) {
        player_dec_num_lives(player);
        return 0;
    }

    unsigned char cell = map_get_cell_value(map, next_x, next_y);

    switch (cell_get_type(cell)) {
        case CELL_SCENERY:

            if (cell_get_subtype(cell) == SCENERY_PRINCESS) {
                break;
            }

            return 0;

        case CELL_BOX: {

            int x_box_dest = direction_get_x(direction, player_get_x(player), 2);
            int y_box_dest = direction_get_y(direction, player_get_y(player), 2);

            if (is_box_pushable(map, x_box_dest, y_box_dest)) {
                map_set_cell_value(map, x_box_dest, y_box_dest, cell);
                map_set_cell_value(map, next_x, next_y, CELL_EMPTY);

                break;
            }

            return 0;
        }

        case CELL_BONUS:
            player_get_bonus(player, cell_get_subtype(cell));
            map_set_cell_value(map, next_x, next_y, CELL_EMPTY);
            events_emit(EVENT_BONUS_TAKEN);

            break;

        case CELL_BOMB:
            if (cell_get_subtype(cell) == EXPLODING) {
                player_dec_num_lives(player);
            }

            break;

        case CELL_KEY:
            player_inc_num_keys(player);
            map_set_cell_value(map, next_x, next_y, CELL_EMPTY);
            events_emit(EVENT_KEY_TAKEN);

            break;

        case CELL_DOOR:
            if (door_get_status(cell) == OPENED) {
                break;
            }

            return 0;

        default:
            break;
    }

    player_move(player, direction);

    return 1;
}
