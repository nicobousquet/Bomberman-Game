// The map itself: its grid, its bombs and monsters lists, reading and writing,
// and the queries on its cells. The rules that change it live next door:
// map_bombs.c (bombs and explosions) and map_player.c (player moves); the
// monsters move in monster_ai.c and the map is drawn by view.c.
#include "../include/map.h"
#include "../include/constant.h"
#include "../include/misc.h"
#include <assert.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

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

static int is_map_size_valid(int width, int height) {
    return width >= 1 && width <= MAP_MAX_SIZE && height >= 1 && height <= MAP_MAX_SIZE;
}

// Reads the dimensions and the cells of a map file. Returns 0, after telling
// what is wrong, if they are missing or invalid.
static int read_map_file(struct map *map, FILE *fp, const char *filename) {
    if (fscanf(fp, "%i:%i\n", &(map->width), &(map->height)) != 2) {
        fprintf(stderr, "Error reading map dimensions in %s\n", filename);
        return 0;
    }

    if (!is_map_size_valid(map->width, map->height)) {
        fprintf(stderr, "Invalid map dimensions in %s: %d:%d\n", filename, map->width, map->height);
        return 0;
    }

    map->grid = xmalloc(sizeof(unsigned char) * (map->width * map->height));

    for (int i = 0; i < map->width * map->height; i++) {
        if (fscanf(fp, "%hhu", &(map->grid[i])) != 1) {
            fprintf(stderr, "Error reading map grid in %s (cell %d)\n", filename, i);
            return 0;
        }

        if (!map_is_cell_value_valid(map->grid[i])) {
            fprintf(stderr, "Invalid cell value %d (0x%02x) in %s at (%d,%d)\n",
                    map->grid[i], map->grid[i], filename, i % map->width, i / map->width);
            return 0;
        }
    }

    return 1;
}

// Turns the bombs and monsters drawn in the grid into the map's lists.
static void extract_bombs_and_monsters(struct map *map) {
    for (int i = 0; i < map_get_width(map); i++) {
        for (int j = 0; j < map_get_height(map); j++) {

            if (cell_get_type(map_get_cell_value(map, i, j)) == CELL_BOMB) {
                map_add_bomb_node(map, bomb_node_new(i, j, 1));
                map_set_cell_value(map, i, j, CELL_EMPTY);
            }

            if (cell_get_type(map_get_cell_value(map, i, j)) == CELL_MONSTER) {
                map_add_monster_node(map, monster_node_new(i, j, cell_get_monster_strategy(map_get_cell_value(map, i, j))));
                map_set_cell_value(map, i, j, CELL_EMPTY);
            }
        }
    }
}

struct map *map_new(char *filename) {
    assert(filename);

    FILE *fp = fopen(filename, "rb");

    if (!fp) {
        fprintf(stderr, "Cannot open the map file %s: %s\n", filename, strerror(errno));
        return NULL;
    }

    struct map *map = xmalloc(sizeof(struct map));

    memset(map, 0, sizeof(struct map));

    int is_read = read_map_file(map, fp, filename);

    fclose(fp);

    if (!is_read) {
        map_free(map); // frees whatever was read so far
        return NULL;
    }

    extract_bombs_and_monsters(map);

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

// Reads the dimensions and the cells. Returns 0 if they are missing or invalid.
static int read_grid(struct map *map, FILE *file) {
    if (!read_value(file, &map->width, sizeof(map->width))
        || !read_value(file, &map->height, sizeof(map->height))
        || !is_map_size_valid(map->width, map->height)) {
        return 0;
    }

    map->grid = xmalloc(sizeof(unsigned char) * map->width * map->height);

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

    struct map *map = xmalloc(sizeof(struct map));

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

struct monster_node *map_get_monster_at(struct map *map, int x, int y) {
    assert(map);

    for (struct monster_node *current = map->monster_head; current != NULL; current = monster_node_get_next(current)) {
        if (monster_node_get_x(current) == x && monster_node_get_y(current) == y) {
            return current;
        }
    }

    return NULL;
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

// A box holds nothing, a bonus, a random bonus or a monster. Bit 0 only means
// something for the last two (random pick, or the monster's strategy).
static int is_box_content_valid(unsigned char subtype) {
    if (bonus_get_kind(subtype) == RANDOM || bonus_get_kind(subtype) == BONUS_MONSTER) {
        return 1;
    }

    return subtype == 0 || (subtype % 2 == 0 && subtype >= BONUS_BOMB_RANGE_DEC && subtype <= BONUS_LIFE);
}

int map_is_cell_value_valid(unsigned char value) {
    unsigned char subtype = cell_get_subtype(value);

    switch (cell_get_type(value)) {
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

            if (cell_get_type(cell) == CELL_DOOR && door_get_level(cell) == level) {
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

    if (cell_get_type(map_get_cell_value(map, x, y)) != CELL_EMPTY) {
        return 0;
    }

    return map_get_monster_at(map, x, y) == NULL;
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
