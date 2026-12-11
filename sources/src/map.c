#include "../include/map.h"
#include "../include/constant.h"
#include "../include/sound.h"
#include "../include/misc.h"
#include <unistd.h>
#include <assert.h>
#include <bfs.h>
#include <random.h>
#include <stdlib.h>

/**
 * @brief Macro to calculate the index of a cell in the map given its row and column.
 */
#define CELL(i, j) ((i) + (j) * map->width)

/**
 * @brief Structure representing a map.
 */
struct map {
    int width; /**< Width of the map */
    int height; /**< Height of the map */
    unsigned char *grid; /**< Grid of the map */
    struct bomb_node *bomb_head; /**< Head of the bombs' linked list */
    struct monster_node *monster_head; /**< Head of the monsters' linked list */
};

struct map *map_new(char *filename) {
    assert(filename);

    struct map *map = malloc(sizeof(struct map));

    if (!map) {
        fprintf(stderr, "Malloc failed line %d, file %s", __LINE__, __FILE__);
        exit(EXIT_FAILURE);
    }

    memset(map, 0, sizeof(struct map));

    FILE *fp = fopen(filename, "rb");
    if (!fp) {
        perror("fopen map file");
        exit(EXIT_FAILURE);
    }

    if (fscanf(fp, "%i:%i\n", &(map->width), &(map->height)) != 2) {
        fprintf(stderr, "Error reading map dimensions in %s\n", filename);
        exit(EXIT_FAILURE);
    }

    if (map->width <= 0 || map->height <= 0 || map->width > MAP_MAX_SIZE || map->height > MAP_MAX_SIZE) {
        fprintf(stderr, "Invalid map dimensions in %s: %d:%d\n", filename, map->width, map->height);
        exit(EXIT_FAILURE);
    }

    map->grid = malloc(sizeof(unsigned char) * (map->width * map->height));

    if (!map->grid) {
        fprintf(stderr, "Malloc failed line %d, file %s", __LINE__, __FILE__);
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < map->width * map->height; i++) {
        if (fscanf(fp, "%hhu", &(map->grid[i])) != 1) {
            fprintf(stderr, "Error reading map grid in %s (cell %d)\n", filename, i);
            exit(EXIT_FAILURE);
        }

        if (!map_is_cell_value_valid(map->grid[i])) {
            fprintf(stderr, "Invalid cell value %d (0x%02x) in %s at (%d,%d)\n",
                    map->grid[i], map->grid[i], filename, i % map->width, i / map->width);
            exit(EXIT_FAILURE);
        }
    }

    fclose(fp);

    map->bomb_head = NULL;
    map->monster_head = NULL;

    for (int i = 0; i < map_get_width(map); i++) {
        for (int j = 0; j < map_get_height(map); j++) {

            if ((map_get_cell_value(map, i, j) & 0xf0) == CELL_BOMB) {
                map_add_bomb_node(map, bomb_node_new(i, j, 1));
                map_set_cell_value(map, i, j, CELL_EMPTY);
            }

            if ((map_get_cell_value(map, i, j) & 0xf0) == CELL_MONSTER) {
                map_add_monster_node(map, monster_node_new(i, j, map_get_cell_value(map, i, j) & 0x03));
                map_set_cell_value(map, i, j, CELL_EMPTY);
            }
        }
    }

    return map;
}

void map_free(struct map *map) {
    assert(map);

    struct monster_node *current_monster = map->monster_head;

    while (current_monster != NULL) {
        struct monster_node *next = monster_node_get_next(current_monster);
        map_remove_monster_node(map, current_monster);
        current_monster = next;
    }

    struct bomb_node *current_bomb = map->bomb_head;

    while (current_bomb != NULL) {
        struct bomb_node *next = bomb_node_get_next(current_bomb);
        map_remove_bomb_node(map, current_bomb);
        current_bomb = next;
    }

    free(map->grid);
    free(map);
}

void map_write(struct map *map, FILE *file) {
    assert(map);
    assert(file);

    fwrite(&map->width, sizeof(map->width), 1, file);
    fwrite(&map->height, sizeof(map->height), 1, file);
    fwrite(map->grid, map->width * map->height, 1, file);

    int num_bombs = 0;
    for (struct bomb_node *current = map->bomb_head; current != NULL; current = bomb_node_get_next(current)) {
        num_bombs++;
    }

    fwrite(&num_bombs, sizeof(num_bombs), 1, file);

    for (struct bomb_node *current = map->bomb_head; current != NULL; current = bomb_node_get_next(current)) {
        bomb_node_write(current, file);
    }

    int num_monsters = 0;
    for (struct monster_node *current = map->monster_head; current != NULL; current = monster_node_get_next(current)) {
        num_monsters++;
    }

    fwrite(&num_monsters, sizeof(num_monsters), 1, file);

    for (struct monster_node *current = map->monster_head; current != NULL; current = monster_node_get_next(current)) {
        monster_node_write(current, file);
    }
}

static int is_map_size_valid(int width, int height) {
    return width >= 1 && width <= MAP_MAX_SIZE && height >= 1 && height <= MAP_MAX_SIZE;
}

// Reads the dimensions and the cells. Returns 0 if they are missing or invalid.
static int read_grid(struct map *map, FILE *file) {
    if (!read_value(file, &map->width, sizeof(map->width))
        || !read_value(file, &map->height, sizeof(map->height))
        || !is_map_size_valid(map->width, map->height)) {
        return 0;
    }

    map->grid = malloc(sizeof(unsigned char) * map->width * map->height);

    if (!map->grid) {
        fprintf(stderr, "Malloc failed line %d, file %s\n", __LINE__, __FILE__);
        exit(EXIT_FAILURE);
    }

    if (!read_value(file, map->grid, map->width * map->height)) {
        return 0;
    }

    for (int i = 0; i < map->width * map->height; i++) {
        if (!map_is_cell_value_valid(map->grid[i])) {
            return 0;
        }
    }

    return 1;
}

// Reads a count of items (bombs or monsters): at most one per cell.
static int read_count(struct map *map, FILE *file, int *count) {
    return read_value(file, count, sizeof(*count)) && *count >= 0 && *count <= map->width * map->height;
}

static int read_bombs(struct map *map, FILE *file) {
    int num_bombs = 0;

    if (!read_count(map, file, &num_bombs)) {
        return 0;
    }

    for (int i = 0; i < num_bombs; i++) {
        struct bomb_node *bomb = bomb_node_read(file);

        if (!bomb) {
            return 0;
        }

        // Linked first so that map_free releases it on failure.
        map_add_bomb_node(map, bomb);

        if (!map_is_inside(map, bomb_node_get_x(bomb), bomb_node_get_y(bomb))) {
            return 0;
        }
    }

    return 1;
}

static int read_monsters(struct map *map, FILE *file) {
    int num_monsters = 0;

    if (!read_count(map, file, &num_monsters)) {
        return 0;
    }

    for (int i = 0; i < num_monsters; i++) {
        struct monster_node *monster = monster_node_read(file);

        if (!monster) {
            return 0;
        }

        map_add_monster_node(map, monster);

        if (!map_is_inside(map, monster_node_get_x(monster), monster_node_get_y(monster))
            || !map_is_inside(map, monster_node_get_home_x(monster), monster_node_get_home_y(monster))) {
            return 0;
        }
    }

    return 1;
}

struct map *map_read(FILE *file) {
    assert(file);

    struct map *map = malloc(sizeof(struct map));

    if (!map) {
        fprintf(stderr, "Malloc failed line %d, file %s", __LINE__, __FILE__);
        exit(EXIT_FAILURE);
    }

    memset(map, 0, sizeof(struct map));

    if (!read_grid(map, file) || !read_bombs(map, file) || !read_monsters(map, file)) {
        map_free(map); // frees whatever was read so far
        return NULL;
    }

    return map;
}

int map_get_width(struct map *map) {
    assert(map);
    return map->width;
}

int map_get_height(struct map *map) {
    assert(map);
    return map->height;
}

unsigned char *map_get_grid(struct map *map) {
    assert(map);
    return map->grid;
}

void map_set_grid(struct map *map, unsigned char *grid) {
    assert(map);
    assert(grid);

    map->grid = grid;
}

void map_add_bomb_node(struct map *map, struct bomb_node *to_add) {
    assert(map);
    assert(to_add);

    bomb_node_set_next(to_add, map->bomb_head);
    map->bomb_head = to_add;
}

void map_remove_bomb_node(struct map *map, struct bomb_node *to_remove) {
    assert(map);
    assert(to_remove);

    if (map->bomb_head == to_remove) {
        map->bomb_head = bomb_node_get_next(to_remove);
        bomb_node_free(to_remove);

        return;
    }

    for (struct bomb_node *current = map->bomb_head; current != NULL; current = bomb_node_get_next(current)) {

        if (bomb_node_get_next(current) == to_remove) {
            bomb_node_set_next(current, bomb_node_get_next(to_remove));
            bomb_node_free(to_remove);

            return;
        }
    }
}

void map_add_monster_node(struct map *map, struct monster_node *to_add) {
    assert(map);
    assert(to_add);

    monster_node_set_next(to_add, map->monster_head);
    map->monster_head = to_add;
}

void map_remove_monster_node(struct map *map, struct monster_node *to_remove) {
    assert(map);
    assert(to_remove);

    if (map->monster_head == to_remove) {
        map->monster_head = monster_node_get_next(to_remove);
        monster_node_free(to_remove);
        return;
    }

    for (struct monster_node *current = map->monster_head; current != NULL; current = monster_node_get_next(current)) {

        if (monster_node_get_next(current) == to_remove) {
            monster_node_set_next(current, monster_node_get_next(to_remove));
            monster_node_free(to_remove);

            return;
        }
    }
}

struct bomb_node *map_get_bomb_head(struct map *map) {
    assert(map);
    return map->bomb_head;
}

struct monster_node *map_get_monster_head(struct map *map) {
    assert(map);
    return map->monster_head;
}

int map_is_inside(struct map *map, int x, int y) {
    assert(map);

    if (x >= 0 && x < map->width && y >= 0 && y < map->height) {
        return 1;
    }

    return 0;
}

unsigned char map_get_cell_value(struct map *map, int x, int y) {
    assert(map);
    assert(map->grid);
    assert(map_is_inside(map, x, y));

    return map->grid[CELL(x, y)];
}

void map_set_cell_value(struct map *map, int x, int y, unsigned char value) {
    assert(map);
    assert(map->grid);
    assert(map_is_inside(map, x, y));

    map->grid[CELL(x, y)] = value;
}

void map_display(struct map *map, SDL_Surface *window, struct sprites *sprites) {
    assert(map);
    assert(window);
    assert(sprites);

    for (int i = 0; i < map_get_width(map); i++) {
        for (int j = 0; j < map_get_height(map); j++) {
            int x = i * SIZE_BLOC;
            int y = j * SIZE_BLOC;

            unsigned char type = map_get_cell_value(map, i, j);

            switch ((enum cell_type) (type & 0xf0)) {
                case CELL_SCENERY:
                    window_display_image(window, sprites_get_scenery(sprites, (enum scenery_type) (type & 0x0f)), x, y);
                    break;

                case CELL_BOX:
                    window_display_image(window, sprites_get_box(sprites), x, y);
                    break;

                case CELL_BONUS:
                    window_display_image(window, sprites_get_bonus(sprites, (enum bonus_type) (type & 0x0f)), x, y);
                    break;

                case CELL_KEY:
                    window_display_image(window, sprites_get_key(sprites), x, y);
                    break;

                case CELL_DOOR:
                    window_display_image(window, sprites_get_door(sprites, (enum door_status) (type & 0x01)), x, y);
                    break;

                case CELL_BOMB:
                    window_display_image(window, sprites_get_bomb(sprites, (type & 0x0f)), x, y);
                    break;

                default:
                    break;
            }
        }
    }

    for (struct monster_node *current = map->monster_head; current != NULL; current = monster_node_get_next(current)) {
        monster_node_display(current, window, sprites);
    }
}

void map_set_bomb(struct map *map, struct player *player) {
    assert(map);
    assert(player);

    if ((map_get_cell_value(map, player_get_x(player), player_get_y(player)) & 0xf0) == CELL_DOOR) {
        return;
    }

    if (player_get_num_bomb(player) > 0) {
        // The range is captured now: later range bonuses must not affect this bomb.
        struct bomb_node *bomb = bomb_node_new(player_get_x(player), player_get_y(player), player_get_range_bombs(player));
        bomb_node_set_player_owned(bomb, 1);
        map_add_bomb_node(map, bomb);
        player_dec_num_bomb(player);
        sound_play(SOUND_BOMB);
    }
}

static void set_bonus(struct map *map, int x, int y) {
    assert(map);
    assert(map_is_inside(map, x, y));

    enum bonus_type bonus_type = map_get_cell_value(map, x, y) & 0x0f;

    if ((bonus_type & 0x0e) == RANDOM) {
        enum bonus_type random_bonuses[NUM_BONUS_TYPES] = {
                BONUS_BOMB_RANGE_DEC, BONUS_BOMB_RANGE_INC,
                BONUS_BOMB_NB_DEC, BONUS_BOMB_NB_INC,
                BONUS_LIFE, BONUS_MONSTER
        };

        bonus_type = random_bonuses[rand() % NUM_BONUS_TYPES];

        if ((bonus_type & 0x0e) == BONUS_MONSTER) {
            bonus_type = bonus_type | rand() % 2;
        }
    }

    if ((bonus_type & 0x0e) == BONUS_MONSTER) {
        map_add_monster_node(map, monster_node_new(x, y, bonus_type & 0x01));
        map_set_cell_value(map, x, y, CELL_EMPTY);

    } else if (bonus_type == 0) {
        // Box carrying no bonus: just clear the cell.
        map_set_cell_value(map, x, y, CELL_EMPTY);

    } else {
        map_set_cell_value(map, x, y, CELL_BONUS | bonus_type);
    }
}

static struct monster_node *is_explosion_reaching_monster(int x_explosion, int y_explosion, struct monster_node *monster_head) {

    for (struct monster_node *current = monster_head; current != NULL; current = monster_node_get_next(current)) {
        if (monster_node_get_x(current) == x_explosion && monster_node_get_y(current) == y_explosion) {
            return current;
        }
    }

    return NULL;
}

// Removes every monster standing on the cell hit by an explosion.
static void kill_monsters_at(struct map *map, int x, int y) {
    struct monster_node *dead_monster;

    while ((dead_monster = is_explosion_reaching_monster(x, y, map->monster_head)) != NULL) {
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

        if (!can_bomb_propagate(cell_value & 0xf0)) {
            bomb_node_set_direction_range(current_bomb, dir, range - 1);
            return;
        }

        if ((cell_value & 0xf0) == CELL_BOX) {
            set_bonus(map, x, y);
            bomb_node_set_direction_range(current_bomb, dir, range - 1);

            return;

        }

        if ((cell_value & 0xf0) == CELL_BOMB && cell_value != (CELL_BOMB | EXPLODING)) {

            for (struct bomb_node *current = map->bomb_head; current != NULL; current = bomb_node_get_next(current)) {
                if (current != current_bomb && bomb_node_get_x(current) == x && bomb_node_get_y(current) == y) {
                    bomb_node_set_state(current, TTL1);
                    timer_start(bomb_node_get_timer(current), 60);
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
    for (struct bomb_node *current = map->bomb_head; current != NULL; current = bomb_node_get_next(current)) {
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
    struct bomb_node *current = map->bomb_head;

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
                    sound_play(SOUND_EXPLOSION);
                }

                if (is_explosion_reaching_player(bomb_node_get_x(current), bomb_node_get_y(current), target)) {
                    player_dec_num_lives(target);
                }

                kill_monsters_at(map, bomb_node_get_x(current), bomb_node_get_y(current));

                for (struct bomb_node *current_bomb = map->bomb_head; current_bomb != NULL; current_bomb = bomb_node_get_next(current_bomb)) {
                    if (current_bomb != current && bomb_node_get_x(current_bomb) == bomb_node_get_x(current) && bomb_node_get_y(current_bomb) == bomb_node_get_y(current) && bomb_node_get_state(current_bomb) != EXPLODING) {
                        bomb_node_set_state(current_bomb, TTL1);
                        timer_start(bomb_node_get_timer(current_bomb), 60);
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

static int will_box_be_blocked_by_monsters(struct monster_node *monster_head, int x_dest, int y_dest) {

    for (struct monster_node *current = monster_head; current != NULL; current = monster_node_get_next(current)) {
        if (monster_node_get_x(current) == x_dest && monster_node_get_y(current) == y_dest) {
            return 1;
        }
    }

    return 0;
}

static int is_box_pushable(struct map *map, int x_dest, int y_dest) {
    assert(map);

    if (!map_is_inside(map, x_dest, y_dest)) {
        return 0;
    }

    if ((map_get_cell_value(map, x_dest, y_dest) & 0xf0) == CELL_EMPTY && !will_box_be_blocked_by_monsters(map->monster_head, x_dest, y_dest)) {
        return 1;
    }

    return 0;
}

static int will_player_meet_a_monster(int player_next_x, int player_next_y, struct monster_node *monster_head) {

    for (struct monster_node *current = monster_head; current != NULL; current = monster_node_get_next(current)) {
        if (monster_node_get_x(current) == player_next_x && monster_node_get_y(current) == player_next_y) {
            return 1;
        }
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

    if (will_player_meet_a_monster(next_x, next_y, map->monster_head)) {
        player_dec_num_lives(player);
        return 0;
    }

    unsigned char cell = map_get_cell_value(map, next_x, next_y);

    switch (cell & 0xf0) {
        case CELL_SCENERY:

            if ((cell & 0x0f) == SCENERY_PRINCESS) {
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
            player_get_bonus(player, cell & 0x0f);
            map_set_cell_value(map, next_x, next_y, CELL_EMPTY);
            sound_play(SOUND_BONUS);

            break;

        case CELL_BOMB:
            if ((cell & 0x0f) == EXPLODING) {
                player_dec_num_lives(player);
            }

            break;

        case CELL_KEY:
            player_inc_num_keys(player);
            map_set_cell_value(map, next_x, next_y, CELL_EMPTY);
            sound_play(SOUND_KEY);

            break;

        case CELL_DOOR:
            if ((cell & 0x01) == OPENED) {
                break;
            }

            return 0;

        default:
            break;
    }

    player_move(player, direction);

    return 1;
}

// A box holds nothing, a bonus, a random bonus or a monster. Bit 0 only means
// something for the last two (random pick, or the monster's strategy).
static int is_box_content_valid(unsigned char subtype) {
    if ((subtype & 0x0e) == RANDOM || (subtype & 0x0e) == BONUS_MONSTER) {
        return 1;
    }

    return subtype == 0 || (subtype % 2 == 0 && subtype >= BONUS_BOMB_RANGE_DEC && subtype <= BONUS_LIFE);
}

int map_is_cell_value_valid(unsigned char value) {
    unsigned char subtype = value & 0x0f;

    switch (value & 0xf0) {
        case CELL_EMPTY:
        case CELL_KEY:
            return subtype == 0;

        case CELL_SCENERY:
            return subtype == SCENERY_STONE || subtype == SCENERY_TREE || subtype == SCENERY_PRINCESS;

        case CELL_BOX:
            return is_box_content_valid(subtype);

        case CELL_DOOR:
            return 1; // every level number and state can be encoded

        case CELL_BONUS:
            // Only bonuses that can be picked up (random and monster are box contents).
            return subtype % 2 == 0 && subtype >= BONUS_BOMB_RANGE_DEC && subtype <= BONUS_LIFE;

        case CELL_MONSTER:
            return subtype <= GUARD_STRATEGY;

        case CELL_BOMB:
            return subtype <= TTL4;

        default:
            return 0;
    }
}

void map_delay_timers(struct map *map, int delay) {
    assert(map);

    for (struct bomb_node *bomb = map->bomb_head; bomb != NULL; bomb = bomb_node_get_next(bomb)) {
        timer_delay(bomb_node_get_timer(bomb), delay);
    }

    for (struct monster_node *monster = map->monster_head; monster != NULL; monster = monster_node_get_next(monster)) {
        timer_delay(monster_node_get_timer(monster), delay);
    }
}

int map_find_door_to_level(struct map *map, int level, int *x, int *y) {
    assert(map);
    assert(x);
    assert(y);

    for (int j = 0; j < map->height; j++) {
        for (int i = 0; i < map->width; i++) {
            unsigned char cell = map_get_cell_value(map, i, j);

            if ((cell & 0xf0) == CELL_DOOR && (cell & 0x0e) / 2 == level) {
                *x = i;
                *y = j;
                return 1;
            }
        }
    }

    return 0;
}

int map_is_free_cell(struct map *map, int x, int y) {
    assert(map);

    if (!map_is_inside(map, x, y)) {
        return 0;
    }

    if ((map_get_cell_value(map, x, y) & 0xf0) != CELL_EMPTY) {
        return 0;
    }

    return !will_player_meet_a_monster(x, y, map->monster_head);
}

int map_find_free_cell(struct map *map, int *x, int *y) {
    assert(map);
    assert(x);
    assert(y);

    for (int j = 0; j < map->height; j++) {
        for (int i = 0; i < map->width; i++) {
            if (map_is_free_cell(map, i, j)) {
                *x = i;
                *y = j;
                return 1;
            }
        }
    }

    return 0;
}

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

    if (map_will_monster_meet_other_monsters(monster, map->monster_head, monster_direction)) {
        return 0;
    }

    switch (map_get_cell_value(map, x, y) & 0xf0) {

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
