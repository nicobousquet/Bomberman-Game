#include "../sources/include/map.h"
#include "../sources/include/player.h"
#include "../sources/include/cell_types.h"
#include "../sources/include/direction.h"
#include "../sources/include/timer.h"
#include "../sources/include/events.h"
#include "test_framework.h"
#include <stdlib.h>
#include <unistd.h>

#define FIX "fixtures/empty7.map"

static struct map *load(void) {
    return map_new(FIX);
}

static void test_dimensions_and_bounds(void) {
    struct map *m = load();

    CHECK_INT_EQ(map_get_width(m), 7, "width from fixture");
    CHECK_INT_EQ(map_get_height(m), 7, "height from fixture");

    CHECK_INT_EQ(map_is_inside(m, 0, 0), 1, "origin is inside");
    CHECK_INT_EQ(map_is_inside(m, 6, 6), 1, "far corner is inside");
    CHECK_INT_EQ(map_is_inside(m, -1, 0), 0, "negative x is outside");
    CHECK_INT_EQ(map_is_inside(m, 7, 0), 0, "x == width is outside");
    CHECK_INT_EQ(map_is_inside(m, 0, 7), 0, "y == height is outside");

    map_free(m);
}

static void test_cell_get_set(void) {
    struct map *m = load();

    CHECK_INT_EQ(map_get_cell_value(m, 3, 3), CELL_EMPTY, "fixture cell is empty");
    map_set_cell_value(m, 3, 3, CELL_BOX);
    CHECK_INT_EQ(map_get_cell_value(m, 3, 3), CELL_BOX, "cell setter/getter round-trip");

    map_free(m);
}

static void test_move_empty_and_wall(void) {
    struct map *m = load();
    struct player *p = player_new(1, 1, 5);

    CHECK_INT_EQ(map_move_player(m, p, EAST), 1, "move into empty cell succeeds");
    CHECK_INT_EQ(player_get_x(p), 2, "player advanced east");

    map_set_cell_value(m, 3, 1, CELL_SCENERY | SCENERY_STONE);
    CHECK_INT_EQ(map_move_player(m, p, EAST), 0, "stone blocks the move");
    CHECK_INT_EQ(player_get_x(p), 2, "player did not enter the stone");

    player_free(p);
    map_free(m);
}

static void test_box_push(void) {
    struct map *m = load();
    struct player *p = player_new(1, 3, 5);

    map_set_cell_value(m, 2, 3, CELL_BOX); /* box ahead, empty behind -> pushable */
    CHECK_INT_EQ(map_move_player(m, p, EAST), 1, "pushable box is pushed");
    CHECK_INT_EQ(map_get_cell_value(m, 3, 3), CELL_BOX, "box moved one cell east");
    CHECK_INT_EQ(map_get_cell_value(m, 2, 3), CELL_EMPTY, "old box cell cleared");
    CHECK_INT_EQ(player_get_x(p), 2, "player took the box's former cell");

    player_free(p);
    map_free(m);
}

static void test_box_not_pushable(void) {
    /* Box backed by another box. */
    struct map *m = load();
    struct player *p = player_new(1, 3, 5);
    map_set_cell_value(m, 2, 3, CELL_BOX);
    map_set_cell_value(m, 3, 3, CELL_BOX);
    CHECK_INT_EQ(map_move_player(m, p, EAST), 0, "box backed by a box is not pushable");
    CHECK_INT_EQ(player_get_x(p), 1, "player stayed put");
    CHECK_INT_EQ(map_get_cell_value(m, 2, 3), CELL_BOX, "front box unchanged");
    player_free(p);
    map_free(m);

    /* Box backed by an indestructible wall. */
    m = load();
    p = player_new(1, 3, 5);
    map_set_cell_value(m, 2, 3, CELL_BOX);
    map_set_cell_value(m, 3, 3, CELL_SCENERY | SCENERY_STONE);
    CHECK_INT_EQ(map_move_player(m, p, EAST), 0, "box backed by stone is not pushable");
    player_free(p);
    map_free(m);

    /* Box against the border (destination out of bounds). */
    m = load();
    p = player_new(5, 3, 5);
    map_set_cell_value(m, 6, 3, CELL_BOX);
    CHECK_INT_EQ(map_move_player(m, p, EAST), 0, "box against the edge is not pushable");
    player_free(p);
    map_free(m);
}

static void test_items(void) {
    struct map *m = load();
    struct player *p = player_new(1, 1, 5);

    events_clear();
    map_set_cell_value(m, 2, 1, CELL_KEY);
    CHECK_INT_EQ(map_move_player(m, p, EAST), 1, "walk onto a key");
    CHECK_INT_EQ(player_get_num_keys(p), 1, "key is collected");
    CHECK_INT_EQ(map_get_cell_value(m, 2, 1), CELL_EMPTY, "key cell cleared");
    CHECK_INT_EQ(events_take(EVENT_KEY_TAKEN), 1, "picking the key is reported");

    map_set_cell_value(m, 3, 1, CELL_BONUS | BONUS_LIFE);
    int lives = player_get_num_lives(p);
    CHECK_INT_EQ(map_move_player(m, p, EAST), 1, "walk onto a bonus");
    CHECK_INT_EQ(player_get_num_lives(p), lives + 1, "life bonus applied");
    CHECK_INT_EQ(map_get_cell_value(m, 3, 1), CELL_EMPTY, "bonus cell cleared");
    CHECK_INT_EQ(events_take(EVENT_BONUS_TAKEN), 1, "picking the bonus is reported");

    player_free(p);
    map_free(m);
}

static void test_doors(void) {
    struct map *m = load();
    struct player *p = player_new(1, 1, 5);

    map_set_cell_value(m, 2, 1, CELL_DOOR | CLOSED);
    CHECK_INT_EQ(map_move_player(m, p, EAST), 0, "closed door blocks the player");
    CHECK_INT_EQ(player_get_x(p), 1, "player stayed before the closed door");

    map_set_cell_value(m, 2, 1, CELL_DOOR | OPENED);
    CHECK_INT_EQ(map_move_player(m, p, EAST), 1, "open door lets the player through");
    CHECK_INT_EQ(player_get_x(p), 2, "player stepped onto the open door");

    player_free(p);
    map_free(m);
}

static void test_set_bomb(void) {
    struct map *m = load();
    struct player *p = player_new(2, 2, 3);

    int before = player_get_num_bomb(p);
    events_clear();
    map_set_bomb(m, p);
    CHECK(map_get_bomb_head(m) != NULL, "a bomb node was added");
    CHECK_INT_EQ(player_get_num_bomb(p), before - 1, "bomb count decremented");
    CHECK_INT_EQ(events_take(EVENT_BOMB_DROPPED), 1, "dropping the bomb is reported");

    player_free(p);
    map_free(m);
}

/* Drive the single bomb on the map through its full lifecycle to explosion. */
static void drive_explosion_on(struct map *m, struct player *p, int is_player_on_map) {
    for (int i = 0; i < 12 && map_get_bomb_head(m) != NULL; i++) {
        struct bomb_node *b = map_get_bomb_head(m);
        timer_set_start_time(bomb_node_get_timer(b), -100000);
        map_update_bombs(m, p, is_player_on_map);
    }
}

static void drive_explosion(struct map *m, struct player *p) {
    drive_explosion_on(m, p, 1);
}

static void test_destroyed_box_without_bonus_becomes_empty(void) {
    struct map *m = load();
    struct player *p = player_new(2, 2, 3); /* range 1 reaches the adjacent box */

    map_set_cell_value(m, 3, 2, CELL_BOX); /* plain box: no bonus */
    map_set_bomb(m, p);
    drive_explosion(m, p);

    CHECK_INT_EQ(map_get_cell_value(m, 3, 2), CELL_EMPTY,
                 "a destroyed plain box leaves an empty cell");

    player_free(p);
    map_free(m);
}

static void test_destroyed_box_with_bonus_drops_it(void) {
    struct map *m = load();
    struct player *p = player_new(2, 2, 3);

    map_set_cell_value(m, 3, 2, CELL_BOX | BONUS_LIFE);
    map_set_bomb(m, p);
    drive_explosion(m, p);

    CHECK_INT_EQ(map_get_cell_value(m, 3, 2), CELL_BONUS | BONUS_LIFE,
                 "a destroyed box drops its encoded bonus");

    player_free(p);
    map_free(m);
}

static void test_bomb_keeps_range_from_placement(void) {
    /* Range bonus picked up after placement must not grow the lit bomb. */
    struct map *m = load();
    struct player *p = player_new(1, 3, 3); /* range 1 */

    map_set_cell_value(m, 4, 3, CELL_BOX); /* 3 cells east: out of range 1 */
    map_set_bomb(m, p);
    player_inc_range_bombs(p);
    player_inc_range_bombs(p); /* range 3 now, after the bomb was lit */
    drive_explosion(m, p);

    CHECK_INT_EQ(map_get_cell_value(m, 4, 3), CELL_BOX,
                 "a range-1 bomb does not reach a box 3 cells away");

    player_free(p);
    map_free(m);

    /* Conversely, a range malus after placement must not shrink it. */
    m = load();
    p = player_new(1, 3, 3);
    player_inc_range_bombs(p);
    player_inc_range_bombs(p); /* range 3 at placement */

    map_set_cell_value(m, 4, 3, CELL_BOX);
    map_set_bomb(m, p);
    player_dec_range_bombs(p);
    player_dec_range_bombs(p); /* back to 1 */
    drive_explosion(m, p);

    CHECK_INT_EQ(map_get_cell_value(m, 4, 3), CELL_EMPTY,
                 "a range-3 bomb still destroys a box 3 cells away");

    player_free(p);
    map_free(m);
}

static void test_exploded_bomb_returns_to_inventory(void) {
    struct map *m = load();
    struct player *p = player_new(2, 2, 3);

    map_set_bomb(m, p);
    CHECK_INT_EQ(player_get_num_bomb(p), 2, "placing a bomb uses one");

    drive_explosion(m, p);
    CHECK(map_get_bomb_head(m) == NULL, "bomb is gone after its explosion");
    CHECK_INT_EQ(player_get_num_bomb(p), 3, "exploded bomb is given back");

    player_free(p);
    map_free(m);
}

static void test_map_bomb_is_not_refunded(void) {
    /* A bomb that came with the map (not placed by the player) gives nothing. */
    struct map *m = load();
    struct player *p = player_new(5, 5, 3);

    map_add_bomb_node(m, bomb_node_new(1, 1, 1));
    drive_explosion(m, p);

    CHECK_INT_EQ(player_get_num_bomb(p), 3, "map bomb does not refill inventory");

    player_free(p);
    map_free(m);
}

static void test_bomb_hurts_player_standing_on_it(void) {
    struct map *m = load();
    struct player *p = player_new(2, 2, 3);
    int lives = player_get_num_lives(p);

    map_set_bomb(m, p);
    events_clear();
    drive_explosion(m, p);

    CHECK_INT_EQ(player_get_num_lives(p), lives - 1, "player on the bomb loses a life");
    CHECK_INT_EQ(events_take(EVENT_EXPLOSION), 1, "the explosion is reported");
    CHECK_INT_EQ(events_take(EVENT_PLAYER_HIT), 1, "the hit is reported");

    player_free(p);
    map_free(m);
}

static void test_bomb_on_other_level_spares_player_but_still_works(void) {
    /* The player dropped a bomb then left the level: its coordinates now
     * refer to another map, so the explosion must not hurt them. */
    struct map *m = load();
    struct player *p = player_new(2, 2, 3);
    int lives = player_get_num_lives(p);

    map_set_cell_value(m, 3, 2, CELL_BOX);
    map_set_bomb(m, p);
    events_clear();
    drive_explosion_on(m, p, 0);
    CHECK_INT_EQ(events_take(EVENT_EXPLOSION), 0, "an explosion on another level is not reported");

    CHECK(map_get_bomb_head(m) == NULL, "bomb on the other level still explodes");
    CHECK_INT_EQ(map_get_cell_value(m, 3, 2), CELL_EMPTY, "it still destroys boxes");
    CHECK_INT_EQ(player_get_num_lives(p), lives, "it does not hurt the absent player");
    CHECK_INT_EQ(player_get_num_bomb(p), 3, "it is still given back");

    player_free(p);
    map_free(m);
}

/* Ticks one given bomb (only its timer is forced) until it reaches `state`. */
static void advance_bomb_to(struct map *m, struct player *p, struct bomb_node *b, enum bomb_state state) {
    for (int i = 0; i < 8 && bomb_node_get_state(b) != state; i++) {
        timer_set_start_time(bomb_node_get_timer(b), -100000);
        map_update_bombs(m, p, 1);
    }
}

/* Ticks one given bomb until it has gone (explosion finished, node freed). */
static void finish_bomb(struct map *m, struct player *p, struct bomb_node *b) {
    timer_set_start_time(bomb_node_get_timer(b), -100000);
    map_update_bombs(m, p, 1);
}

static void test_ending_explosion_keeps_overlapping_one(void) {
    /* A at (1,3) and B at (5,3), range 2: both rays cover (3,3). */
    struct map *m = load();
    struct player *p = player_new(6, 6, 3);
    struct bomb_node *a = bomb_node_new(1, 3, 2);
    struct bomb_node *b = bomb_node_new(5, 3, 2);

    map_add_bomb_node(m, a);
    advance_bomb_to(m, p, a, EXPLODING);
    map_add_bomb_node(m, b);
    advance_bomb_to(m, p, b, EXPLODING);

    finish_bomb(m, p, a);

    CHECK_INT_EQ(map_get_cell_value(m, 2, 3), CELL_EMPTY, "A's own ray is cleared");
    CHECK_INT_EQ(map_get_cell_value(m, 3, 3), CELL_BOMB | EXPLODING,
                 "cell still covered by B keeps exploding");
    CHECK_INT_EQ(map_get_cell_value(m, 4, 3), CELL_BOMB | EXPLODING, "B's ray is untouched");

    finish_bomb(m, p, b);

    CHECK_INT_EQ(map_get_cell_value(m, 3, 3), CELL_EMPTY, "overlap cleared once B ends");
    CHECK_INT_EQ(map_get_cell_value(m, 5, 3), CELL_EMPTY, "B's center cleared");

    player_free(p);
    map_free(m);
}

static void test_ending_explosion_keeps_bomb_dropped_in_it(void) {
    /* A bomb lit on a cell of a running explosion must survive its cleanup. */
    struct map *m = load();
    struct player *p = player_new(6, 6, 3);
    struct bomb_node *a = bomb_node_new(1, 3, 2);
    struct bomb_node *b = bomb_node_new(2, 3, 1);

    map_add_bomb_node(m, a);
    advance_bomb_to(m, p, a, EXPLODING);
    map_add_bomb_node(m, b);
    advance_bomb_to(m, p, b, TTL4);

    finish_bomb(m, p, a);

    CHECK_INT_EQ(map_get_cell_value(m, 2, 3), CELL_BOMB | TTL4,
                 "the newly lit bomb is still on the map");

    player_free(p);
    map_free(m);
}

static void test_monster_on_the_bomb_dies(void) {
    struct map *m = load();
    struct player *p = player_new(6, 6, 3);

    map_add_monster_node(m, monster_node_new(2, 2, RANDOM_STRATEGY));
    map_add_bomb_node(m, bomb_node_new(2, 2, 1));
    drive_explosion(m, p);

    CHECK(map_get_monster_head(m) == NULL, "a monster standing on the bomb is killed");

    player_free(p);
    map_free(m);
}

static void test_blast_goes_through_monsters(void) {
    /* Bomb at (1,3), range 3: two monsters then a box on its east ray. */
    struct map *m = load();
    struct player *p = player_new(6, 6, 3);

    map_add_monster_node(m, monster_node_new(2, 3, RANDOM_STRATEGY));
    map_add_monster_node(m, monster_node_new(3, 3, RANDOM_STRATEGY));
    map_set_cell_value(m, 4, 3, CELL_BOX);
    map_add_bomb_node(m, bomb_node_new(1, 3, 3));
    drive_explosion(m, p);

    CHECK(map_get_monster_head(m) == NULL, "both aligned monsters are killed");
    CHECK_INT_EQ(map_get_cell_value(m, 4, 3), CELL_EMPTY, "the box behind them is destroyed");

    player_free(p);
    map_free(m);
}

static void test_blast_goes_through_the_player(void) {
    struct map *m = load();
    struct player *p = player_new(2, 3, 3);
    int lives = player_get_num_lives(p);

    map_set_cell_value(m, 3, 3, CELL_BOX);
    map_add_bomb_node(m, bomb_node_new(1, 3, 2));
    drive_explosion(m, p);

    CHECK_INT_EQ(player_get_num_lives(p), lives - 1, "the player in the blast loses a life");
    CHECK_INT_EQ(map_get_cell_value(m, 3, 3), CELL_EMPTY, "the box behind the player is destroyed");

    player_free(p);
    map_free(m);
}

static void test_cell_value_validation(void) {
    const unsigned char valid[] = {
        CELL_EMPTY,
        CELL_SCENERY | SCENERY_STONE, CELL_SCENERY | SCENERY_TREE, CELL_SCENERY | SCENERY_PRINCESS,
        CELL_BOX, CELL_BOX | BONUS_LIFE, CELL_BOX | RANDOM, CELL_BOX | RANDOM | 1,
        CELL_BOX | BONUS_MONSTER, CELL_BOX | BONUS_MONSTER | 1,
        CELL_DOOR | LEVEL3 | CLOSED, CELL_DOOR | LEVEL8 | OPENED,
        CELL_KEY,
        CELL_BONUS | BONUS_BOMB_RANGE_DEC, CELL_BONUS | BONUS_LIFE,
        CELL_MONSTER | RANDOM_STRATEGY, CELL_MONSTER | GUARD_STRATEGY,
        CELL_BOMB | EXPLODING, CELL_BOMB | TTL4,
    };
    const unsigned char invalid[] = {
        CELL_EMPTY | 1,                         /* empty cell with a subtype */
        CELL_SCENERY, CELL_SCENERY | 3,         /* unknown scenery */
        CELL_BOX | BONUS_BOMB_RANGE_INC | 1,    /* 0x25: odd non-monster bonus */
        CELL_KEY | 1,
        CELL_BONUS, CELL_BONUS | RANDOM, CELL_BONUS | BONUS_MONSTER, CELL_BONUS | 3,
        CELL_MONSTER | 3,                       /* unknown strategy */
        CELL_BOMB | 5,                          /* beyond TTL4 */
        0x80, 0xff,                             /* unknown cell type */
    };

    int accepted = 0;
    for (size_t i = 0; i < sizeof(valid); i++) {
        accepted += map_is_cell_value_valid(valid[i]);
    }
    CHECK_INT_EQ(accepted, (int) sizeof(valid), "every documented cell value is accepted");

    int rejected = 0;
    for (size_t i = 0; i < sizeof(invalid); i++) {
        rejected += !map_is_cell_value_valid(invalid[i]);
    }
    CHECK_INT_EQ(rejected, (int) sizeof(invalid), "every meaningless cell value is rejected");
}

static void test_game_maps_are_valid(void) {
    /* The levels listed in data/game_data.txt (3 levels) must keep loading. */
    char path[64];

    for (int level = 0; level < 3; level++) {
        snprintf(path, sizeof(path), "../sources/maps/map_%d", level);
        struct map *m = map_new(path);
        CHECK(m != NULL, "a map of the game loads");
        map_free(m);
    }
}

/* Loads a map file holding `content`, written in a temporary file. */
static struct map *load_text(const char *content) {
    char path[] = "/tmp/bombeirb_map_XXXXXX";
    int fd = mkstemp(path);
    FILE *file = fd >= 0 ? fdopen(fd, "w") : NULL;

    if (!file) {
        CHECK(0, "cannot create a temporary map file");
        return NULL;
    }

    fputs(content, file);
    fclose(file);

    struct map *map = map_new(path);

    remove(path);

    return map;
}

static void test_invalid_map_files_are_refused(void) {
    CHECK(map_new("fixtures/no_such.map") == NULL, "a missing map file is refused");
    CHECK(map_new("fixtures/invalid_cell.map") == NULL, "a map file with an invalid cell value is refused");
    CHECK(load_text("seven by seven\n") == NULL, "a map file without dimensions is refused");
    CHECK(load_text("0:3\n") == NULL, "a map file with an empty size is refused");
    CHECK(load_text("2:2\n0 0 0\n") == NULL, "a truncated map file is refused");

    struct map *tiny = load_text("2:1\n0 0\n");
    CHECK(tiny != NULL, "a small valid map file loads");
    if (tiny) {
        map_free(tiny);
    }
}

static void test_find_door_to_level(void) {
    struct map *m = load();
    int x = -1;
    int y = -1;

    CHECK_INT_EQ(map_find_door_to_level(m, 2, &x, &y), 0, "no door on an empty map");

    map_set_cell_value(m, 4, 5, CELL_DOOR | LEVEL3 | CLOSED); /* leads to level 2 */
    CHECK_INT_EQ(map_find_door_to_level(m, 2, &x, &y), 1, "door to level 2 is found");
    CHECK_INT_EQ(x, 4, "door x");
    CHECK_INT_EQ(y, 5, "door y");
    CHECK_INT_EQ(map_find_door_to_level(m, 0, &x, &y), 0, "no door to level 0");

    map_free(m);
}

static void test_free_cells(void) {
    struct map *m = load();
    int x = -1;
    int y = -1;

    CHECK_INT_EQ(map_is_free_cell(m, 3, 3), 1, "empty cell is free");
    CHECK_INT_EQ(map_is_free_cell(m, 7, 3), 0, "cell outside the map is not free");

    map_set_cell_value(m, 3, 3, CELL_SCENERY | SCENERY_STONE);
    CHECK_INT_EQ(map_is_free_cell(m, 3, 3), 0, "stone is not free");

    map_add_monster_node(m, monster_node_new(1, 1, RANDOM_STRATEGY));
    CHECK_INT_EQ(map_is_free_cell(m, 1, 1), 0, "cell with a monster is not free");

    for (int i = 0; i < map_get_width(m); i++) {
        for (int j = 0; j < map_get_height(m); j++) {
            map_set_cell_value(m, i, j, CELL_SCENERY | SCENERY_STONE);
        }
    }
    CHECK_INT_EQ(map_find_free_cell(m, &x, &y), 0, "a full map has no free cell");

    map_set_cell_value(m, 6, 5, CELL_EMPTY);
    CHECK_INT_EQ(map_find_free_cell(m, &x, &y), 1, "the only free cell is found");
    CHECK_INT_EQ(x, 6, "free cell x");
    CHECK_INT_EQ(y, 5, "free cell y");

    map_free(m);
}

static void test_get_monster_at(void) {
    struct map *m = load();

    CHECK(map_get_monster_at(m, 2, 2) == NULL, "no monster on an empty map");

    struct monster_node *first = monster_node_new(2, 2, RANDOM_STRATEGY);
    struct monster_node *second = monster_node_new(4, 1, BFS_STRATEGY);

    map_add_monster_node(m, first);
    map_add_monster_node(m, second);

    CHECK(map_get_monster_at(m, 2, 2) == first, "finds the monster on its cell");
    CHECK(map_get_monster_at(m, 4, 1) == second, "finds a monster deeper in the list");
    CHECK(map_get_monster_at(m, 1, 4) == NULL, "x and y are not swapped");

    map_free(m);
}

void suite_map(void) {
    test_dimensions_and_bounds();
    test_cell_get_set();
    test_move_empty_and_wall();
    test_box_push();
    test_box_not_pushable();
    test_items();
    test_doors();
    test_set_bomb();
    test_destroyed_box_without_bonus_becomes_empty();
    test_destroyed_box_with_bonus_drops_it();
    test_bomb_keeps_range_from_placement();
    test_exploded_bomb_returns_to_inventory();
    test_map_bomb_is_not_refunded();
    test_bomb_hurts_player_standing_on_it();
    test_bomb_on_other_level_spares_player_but_still_works();
    test_ending_explosion_keeps_overlapping_one();
    test_ending_explosion_keeps_bomb_dropped_in_it();
    test_monster_on_the_bomb_dies();
    test_blast_goes_through_monsters();
    test_blast_goes_through_the_player();
    test_cell_value_validation();
    test_game_maps_are_valid();
    test_invalid_map_files_are_refused();
    test_find_door_to_level();
    test_free_cells();
    test_get_monster_at();
}
