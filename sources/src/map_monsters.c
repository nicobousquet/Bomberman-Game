// Monsters on a map: where they may step, what happens when they reach the
// player, and the dispatch to their strategy (random.c, bfs.c).
#include "../include/map.h"
#include "../include/constant.h"
#include "../include/bfs.h"
#include "../include/random.h"
#include <assert.h>

int map_will_monster_meet_other_monsters(struct monster_node *current_monster, struct monster_node *monster_head, enum direction current_monster_direction) {
    assert(current_monster);
    assert(monster_head);

    for (struct monster_node *current = monster_head; current != NULL; current = monster_node_get_next(current)) {
        if (monster_node_get_x(current) == direction_get_x(current_monster_direction, monster_node_get_x(current_monster), 1) && monster_node_get_y(current) == direction_get_y(current_monster_direction, monster_node_get_y(current_monster), 1)) {
            return 1;
        }
    }

    return 0;
}

int map_can_monster_move(struct map *map, struct player *player, struct monster_node *monster, enum direction monster_direction) {
    assert(map);
    assert(player);
    assert(monster);

    int x = direction_get_x(monster_direction, monster_node_get_x(monster), 1);
    int y = direction_get_y(monster_direction, monster_node_get_y(monster), 1);

    if (!map_is_inside(map, x, y)) {
        return 0;
    }

    if (map_will_monster_meet_other_monsters(monster, map_get_monster_head(map), monster_direction)) {
        return 0;
    }

    switch (cell_get_type(map_get_cell_value(map, x, y))) {

        case CELL_SCENERY:
        case CELL_BOMB:
        case CELL_DOOR:
        case CELL_BOX:
            return 0;

        default:
            return 1;
    }
}

int map_will_monster_meet_player(struct monster_node *monster, struct player *player, enum direction monster_direction) {
    assert(player);
    assert(monster);

    if (direction_get_x(monster_direction, monster_node_get_x(monster), 1) == player_get_x(player) && direction_get_y(monster_direction, monster_node_get_y(monster), 1) == player_get_y(player)) {
        return 1;
    }

    return 0;
}

void map_monster_meeting_player(struct monster_node *monster, struct player *player, enum direction monster_direction) {
    assert(monster);
    assert(player);

    monster_node_set_direction(monster, monster_direction);

    player_dec_num_lives(player);

    timer_start(monster_node_get_timer(monster), DURATION_MONSTER_MOVE);
}

void map_update_monsters(struct map *map, struct player *player) {
    assert(map);
    assert(player);

    for (struct monster_node *current = map_get_monster_head(map); current != NULL; current = monster_node_get_next(current)) {
        switch (monster_node_get_strategy(current)) {
            case RANDOM_STRATEGY:
                random_move_monster(map, current, player);
                break;

            case GUARD_STRATEGY:
                guard_move_monster(map, current, player);
                break;

            default:
                bfs_move_monster(map, current, player);
                break;
        }

    }
}
