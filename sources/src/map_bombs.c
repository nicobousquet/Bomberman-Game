// Bombs on a map: dropping them, their countdown, the explosions (blast
// propagation, chain reactions, destroyed boxes) and the cleaning afterwards.
#include "../include/map.h"
#include "../include/constant.h"
#include "../include/events.h"
#include <assert.h>
#include <stdlib.h>

void map_set_bomb(struct map *map, struct player *player) {
    assert(map);
    assert(player);

    if (cell_get_type(map_get_cell_value(map, player_get_x(player), player_get_y(player))) == CELL_DOOR) {
        return;
    }

    if (player_get_num_bomb(player) > 0) {
        // The range is captured now: later range bonuses must not affect this bomb.
        struct bomb_node *bomb = bomb_node_new(player_get_x(player), player_get_y(player), player_get_range_bombs(player));
        bomb_node_set_player_owned(bomb, 1);
        map_add_bomb_node(map, bomb);
        player_dec_num_bomb(player);
        events_emit(EVENT_BOMB_DROPPED);
    }
}

// Replaces a box destroyed by a blast with what it held.
static void set_bonus(struct map *map, int x, int y) {
    assert(map);
    assert(map_is_inside(map, x, y));

    enum bonus_type bonus_type = cell_get_subtype(map_get_cell_value(map, x, y));

    if (bonus_get_kind(bonus_type) == RANDOM) {
        enum bonus_type random_bonuses[NUM_BONUS_TYPES] = {
                BONUS_BOMB_RANGE_DEC, BONUS_BOMB_RANGE_INC,
                BONUS_BOMB_NB_DEC, BONUS_BOMB_NB_INC,
                BONUS_LIFE, BONUS_MONSTER
        };

        bonus_type = random_bonuses[rand() % NUM_BONUS_TYPES];

        if (bonus_get_kind(bonus_type) == BONUS_MONSTER) {
            bonus_type = bonus_type | rand() % 2;
        }
    }

    if (bonus_get_kind(bonus_type) == BONUS_MONSTER) {
        map_add_monster_node(map, monster_node_new(x, y, bonus_get_variant(bonus_type)));
        map_set_cell_value(map, x, y, CELL_EMPTY);

    } else if (bonus_type == 0) {
        // Box carrying no bonus: just clear the cell.
        map_set_cell_value(map, x, y, CELL_EMPTY);

    } else {
        map_set_cell_value(map, x, y, CELL_BONUS | bonus_type);
    }
}

// Removes every monster standing on the cell hit by an explosion.
static void kill_monsters_at(struct map *map, int x, int y) {
    struct monster_node *dead_monster;

    while ((dead_monster = map_get_monster_at(map, x, y)) != NULL) {
        map_remove_monster_node(map, dead_monster);
    }
}

// player is NULL when the player is on another level: nothing can reach them.
static int is_explosion_reaching_player(int explosion_x, int explosion_y, struct player *player) {
    if (player == NULL) {
        return 0;
    }

    if (explosion_x == player_get_x(player) && explosion_y == player_get_y(player)) {
        return 1;
    }

    return 0;
}

static int can_bomb_propagate(enum cell_type cell_type) {
    if (cell_type != CELL_SCENERY && cell_type != CELL_DOOR && cell_type != CELL_KEY) {
        return 1;
    }

    return 0;
}

// target is the player when they are on this map, NULL otherwise.
static void propagate_bomb_explosion(struct map *map, struct player *target, struct bomb_node *current_bomb, enum direction dir) {
    assert(map);
    assert(current_bomb);

    int bomb_range = bomb_node_get_range(current_bomb);

    for (int range = 1; range <= bomb_range; range++) {

        int x = direction_get_x(dir, bomb_node_get_x(current_bomb), range);
        int y = direction_get_y(dir, bomb_node_get_y(current_bomb), range);

        if (!map_is_inside(map, x, y)) {
            bomb_node_set_direction_range(current_bomb, dir, range - 1);
            return;
        }

        unsigned char cell_value = map_get_cell_value(map, x, y);

        if (!can_bomb_propagate(cell_get_type(cell_value))) {
            bomb_node_set_direction_range(current_bomb, dir, range - 1);
            return;
        }

        if (cell_get_type(cell_value) == CELL_BOX) {
            set_bonus(map, x, y);
            bomb_node_set_direction_range(current_bomb, dir, range - 1);

            return;

        }

        if (cell_get_type(cell_value) == CELL_BOMB && cell_value != (CELL_BOMB | EXPLODING)) {

            for (struct bomb_node *current = map_get_bomb_head(map); current != NULL; current = bomb_node_get_next(current)) {
                if (current != current_bomb && bomb_node_get_x(current) == x && bomb_node_get_y(current) == y) {
                    bomb_node_set_state(current, TTL1);
                    timer_start(bomb_node_get_timer(current), DURATION_CHAIN_REACTION);
                }
            }

            bomb_node_set_direction_range(current_bomb, dir, range - 1);

            return;

        }

        // The player and the monsters do not stop the blast.
        if (is_explosion_reaching_player(x, y, target)) {
            player_dec_num_lives(target);
        }

        kill_monsters_at(map, x, y);

        map_set_cell_value(map, x, y, CELL_BOMB | EXPLODING);
    }

    bomb_node_set_direction_range(current_bomb, dir, bomb_range);
}

// Does the (exploding) bomb's blast cover the cell: its center or one of its rays?
static int is_cell_in_blast(struct bomb_node *bomb, int x, int y) {
    int bomb_x = bomb_node_get_x(bomb);
    int bomb_y = bomb_node_get_y(bomb);

    if (x == bomb_x && y == bomb_y) {
        return 1;
    }

    enum direction directions[NUM_DIRECTIONS] = {NORTH, SOUTH, EAST, WEST};

    for (int d = 0; d < NUM_DIRECTIONS; d++) {
        for (int i = 1; i <= bomb_node_get_direction_range(bomb, directions[d]); i++) {
            if (direction_get_x(directions[d], bomb_x, i) == x && direction_get_y(directions[d], bomb_y, i) == y) {
                return 1;
            }
        }
    }

    return 0;
}

static int is_cell_in_other_blast(struct map *map, struct bomb_node *ending_bomb, int x, int y) {
    for (struct bomb_node *current = map_get_bomb_head(map); current != NULL; current = bomb_node_get_next(current)) {
        if (current != ending_bomb && bomb_node_get_state(current) == EXPLODING && is_cell_in_blast(current, x, y)) {
            return 1;
        }
    }

    return 0;
}

// Clears a cell of the ending bomb's blast, unless it no longer shows that
// explosion (e.g. a bomb was lit there since) or another explosion still
// covers it.
static void clear_explosion_cell(struct map *map, struct bomb_node *ending_bomb, int x, int y) {
    if (map_get_cell_value(map, x, y) != (CELL_BOMB | EXPLODING)) {
        return;
    }

    if (is_cell_in_other_blast(map, ending_bomb, x, y)) {
        return;
    }

    map_set_cell_value(map, x, y, CELL_EMPTY);
}

static void clean_explosion_cells(struct map *map, struct bomb_node *bomb, enum direction direction) {
    assert(map);
    assert(bomb);

    for (int i = 1; i <= bomb_node_get_direction_range(bomb, direction); i++) {
        clear_explosion_cell(map, bomb, direction_get_x(direction, bomb_node_get_x(bomb), i), direction_get_y(direction, bomb_node_get_y(bomb), i));
    }
}

void map_update_bombs(struct map *map, struct player *player, int is_player_on_map) {
    assert(map);
    assert(player);

    // Explosions only reach (and are only heard by) a player standing on this map.
    struct player *target = is_player_on_map ? player : NULL;
    struct bomb_node *current = map_get_bomb_head(map);

    while (current != NULL) {

        timer_update(bomb_node_get_timer(current));

        if (timer_is_over(bomb_node_get_timer(current)) == 0) {
            current = bomb_node_get_next(current);
            continue;
        }

        bomb_node_dec_state(current);

        switch (bomb_node_get_state(current)) {

            case TTL4:
            case TTL3:
            case TTL2:
            case TTL1:
                map_set_cell_value(map, bomb_node_get_x(current), bomb_node_get_y(current), CELL_BOMB | bomb_node_get_state(current));
                break;

            case EXPLODING:
                if (target != NULL) {
                    events_emit(EVENT_EXPLOSION);
                }

                if (is_explosion_reaching_player(bomb_node_get_x(current), bomb_node_get_y(current), target)) {
                    player_dec_num_lives(target);
                }

                kill_monsters_at(map, bomb_node_get_x(current), bomb_node_get_y(current));

                for (struct bomb_node *current_bomb = map_get_bomb_head(map); current_bomb != NULL; current_bomb = bomb_node_get_next(current_bomb)) {
                    if (current_bomb != current && bomb_node_get_x(current_bomb) == bomb_node_get_x(current) && bomb_node_get_y(current_bomb) == bomb_node_get_y(current) && bomb_node_get_state(current_bomb) != EXPLODING) {
                        bomb_node_set_state(current_bomb, TTL1);
                        timer_start(bomb_node_get_timer(current_bomb), DURATION_CHAIN_REACTION);
                    }
                }

                map_set_cell_value(map, bomb_node_get_x(current), bomb_node_get_y(current), CELL_BOMB | bomb_node_get_state(current));

                propagate_bomb_explosion(map, target, current, NORTH);
                propagate_bomb_explosion(map, target, current, SOUTH);
                propagate_bomb_explosion(map, target, current, EAST);
                propagate_bomb_explosion(map, target, current, WEST);

                break;

            default:
                clear_explosion_cell(map, current, bomb_node_get_x(current), bomb_node_get_y(current));

                clean_explosion_cells(map, current, NORTH);
                clean_explosion_cells(map, current, SOUTH);
                clean_explosion_cells(map, current, EAST);
                clean_explosion_cells(map, current, WEST);

                // Once exploded, a bomb dropped by the player goes back to the inventory.
                if (bomb_node_is_player_owned(current)) {
                    player_inc_num_bomb(player);
                }

                struct bomb_node *next = bomb_node_get_next(current);
                map_remove_bomb_node(map, current);
                current = next;

                continue;
        }

        timer_start(bomb_node_get_timer(current), DURATION_BOMB_PERIOD);
        current = bomb_node_get_next(current);
    }
}
