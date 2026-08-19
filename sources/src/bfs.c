#include "../include/bfs.h"
#include "../include/random.h"
#include "../include/constant.h"
#include <limits.h>
#include <assert.h>
#include <stdlib.h>

#define VERTEX(i, j) ((i) + (j) * graph->width)

struct adj_vertex_node {
    int x;
    int y;
    struct adj_vertex_node *next;
};

struct vertex {
    int x;
    int y;
    int distance;
    int is_visited;
    struct adj_vertex_node *adj_vertex_head;
    struct vertex *prev_vertex;
};

struct graph {
    int width;
    int height;
    struct vertex **list_vertices;
};

static int is_obstacle(struct map *map, int x, int y) {
    assert(map);

    if (!map_is_inside(map, x, y)) {
        return 1;
    }

    switch (map_get_cell_value(map, x, y) & 0xf0) {
        case CELL_SCENERY:
        case CELL_DOOR:
        case CELL_BOX:
        case CELL_BOMB:
            return 1;

        default:
            return 0;
    }
}

static struct adj_vertex_node *adj_vertex_node_new(int x, int y) {
    struct adj_vertex_node *new_adj_vertex = malloc(sizeof(struct adj_vertex_node));

    assert(new_adj_vertex);

    new_adj_vertex->x = x;
    new_adj_vertex->y = y;
    new_adj_vertex->next = NULL;

    return new_adj_vertex;
}

static void adj_vertex_node_free(struct adj_vertex_node *to_free) {
    assert(to_free);
    free(to_free);
}

static void vertex_add_adj_vertex_node(struct vertex *vertex, struct adj_vertex_node *to_add) {
    assert(vertex);
    assert(to_add);

    to_add->next = vertex->adj_vertex_head;
    vertex->adj_vertex_head = to_add;
}

static void vertex_remove_adj_vertex_node(struct vertex *vertex, struct adj_vertex_node *to_remove) {
    assert(vertex);
    assert(to_remove);

    if (vertex->adj_vertex_head == to_remove) {
        vertex->adj_vertex_head = to_remove->next;
        adj_vertex_node_free(to_remove);

        return;
    }

    for (struct adj_vertex_node *current = vertex->adj_vertex_head; current != NULL; current = current->next) {
        if (current->next == to_remove) {
            current->next = to_remove->next;
            adj_vertex_node_free(to_remove);

            return;
        }
    }
}

static struct vertex *vertex_new(struct map *map, int x, int y) {
    assert(map);

    struct vertex *vertex = malloc(sizeof(struct vertex));

    assert(vertex);

    vertex->x = x;
    vertex->y = y;
    vertex->distance = INT_MAX;
    vertex->is_visited = 0;
    vertex->prev_vertex = NULL;
    vertex->adj_vertex_head = NULL;

    if (is_obstacle(map, x, y)) {
        return vertex;
    }

    enum direction directions[NUM_DIRECTIONS] = {NORTH, SOUTH, EAST, WEST};

    for (int i = 0; i < NUM_DIRECTIONS; i++) {
        if (!is_obstacle(map, direction_get_x(directions[i], x, 1), direction_get_y(directions[i], y, 1))) {
            struct adj_vertex_node *adj_vertex = adj_vertex_node_new(direction_get_x(directions[i], x, 1), direction_get_y(directions[i], y, 1));
            vertex_add_adj_vertex_node(vertex, adj_vertex);
        }
    }

    return vertex;
}

static void vertex_free(struct vertex *to_free) {
    assert(to_free);

    struct adj_vertex_node *current = to_free->adj_vertex_head;

    while (current != NULL) {
        struct adj_vertex_node *next = current->next;
        vertex_remove_adj_vertex_node(to_free, current);
        current = next;
    }

    free(to_free);
}

static struct vertex *graph_get_vertex(struct graph *graph, int x, int y) {
    assert(graph);

    return graph->list_vertices[VERTEX(x, y)];
}

static void graph_set_vertex(struct graph *graph, int x, int y, struct vertex *to_set) {
    assert(graph);
    assert(to_set);

    graph->list_vertices[VERTEX(x, y)] = to_set;
}

static struct graph *graph_new(struct map *map, struct monster_node *monster, struct player *player) {
    assert(map);
    assert(monster);
    assert(player);

    struct graph *graph = malloc(sizeof(struct graph));

    assert(graph);

    graph->width = map_get_width(map);
    graph->height = map_get_height(map);

    graph->list_vertices = malloc(graph->width * graph->height * sizeof(struct vertex *));

    assert(graph->list_vertices);

    for (int i = 0; i < graph->width; i++) {
        for (int j = 0; j < graph->height; j++) {
            graph_set_vertex(graph, i, j, vertex_new(map, i, j));
        }
    }

    return graph;
}

static void graph_free(struct graph *graph) {
    assert(graph);
    assert(graph->list_vertices);

    for (int i = 0; i < graph->width * graph->height; i++) {
        vertex_free(graph->list_vertices[i]);
    }

    free(graph->list_vertices);

    free(graph);
}

// Runs a BFS from the monster to the target cell (tx, ty) and moves the monster
// one step along the shortest path. Returns 1 if the target is reachable (the
// monster moved, attacked, or was already on it), 0 if it is unreachable.
static int bfs_step_toward(struct map *map, struct monster_node *monster_node, struct player *player, int tx, int ty) {
    struct graph *graph = graph_new(map, monster_node, player);

    struct vertex *start_vertex = graph_get_vertex(graph, monster_node_get_x(monster_node), monster_node_get_y(monster_node));
    struct vertex *dest_vertex = graph_get_vertex(graph, tx, ty);

    start_vertex->distance = 0;

    // Breadth-first search: since every step has a cost of 1, a simple FIFO
    // queue visits vertices in increasing distance order, so the first time a
    // vertex is reached it is via a shortest path (same result as Dijkstra).
    struct vertex **queue = malloc(graph->width * graph->height * sizeof(struct vertex *));

    assert(queue);

    int head = 0;
    int tail = 0;

    start_vertex->is_visited = 1;
    queue[tail++] = start_vertex;

    while (head < tail) {
        struct vertex *current = queue[head++];

        if (current == dest_vertex) {
            break;
        }

        for (struct adj_vertex_node *current_adj = current->adj_vertex_head; current_adj != NULL; current_adj = current_adj->next) {
            struct vertex *neighbor = graph_get_vertex(graph, current_adj->x, current_adj->y);

            if (!neighbor->is_visited) {
                neighbor->is_visited = 1;
                neighbor->distance = current->distance + 1;
                neighbor->prev_vertex = current;
                queue[tail++] = neighbor;
            }
        }
    }

    free(queue);

    // Already on the target cell: nothing to do, but the target is reached.
    if (dest_vertex == start_vertex) {
        graph_free(graph);
        return 1;
    }

    // Target unreachable (no path to it).
    if (dest_vertex->prev_vertex == NULL) {
        graph_free(graph);
        return 0;
    }

    struct vertex *v = dest_vertex;

    while (v->prev_vertex != start_vertex) {
        v = v->prev_vertex;
    }

    enum direction next_dir = direction_get_from_coordinates(start_vertex->x, start_vertex->y, v->x, v->y);

    if (map_can_monster_move(map, player, monster_node, next_dir)) {
        if (map_will_monster_meet_player(monster_node, player, next_dir)) {
            map_monster_meeting_player(monster_node, player, next_dir);
        } else {
            monster_node_move(monster_node, next_dir);
        }
    }

    graph_free(graph);

    return 1;
}

void bfs_move_monster(struct map *map, struct monster_node *monster_node, struct player *player) {
    assert(map);
    assert(player);

    timer_update(monster_node_get_timer(monster_node));

    if (timer_is_over(monster_node_get_timer(monster_node)) == 0) {
        return;
    }

    // Chase the player; if unreachable, fall back to random wandering.
    if (!bfs_step_toward(map, monster_node, player, player_get_x(player), player_get_y(player))) {
        random_move_monster(map, monster_node, player);
    }
}

void guard_move_monster(struct map *map, struct monster_node *monster_node, struct player *player) {
    assert(map);
    assert(player);

    timer_update(monster_node_get_timer(monster_node));

    if (timer_is_over(monster_node_get_timer(monster_node)) == 0) {
        return;
    }

    int monster_x = monster_node_get_x(monster_node);
    int monster_y = monster_node_get_y(monster_node);
    int home_x = monster_node_get_home_x(monster_node);
    int home_y = monster_node_get_home_y(monster_node);
    int px = player_get_x(player);
    int py = player_get_y(player);

    int dist_to_guard = abs(px - monster_x) + abs(py - monster_y);
    int dist_to_home = abs(px - home_x) + abs(py - home_y);

    // Aggro: chase if the player is close to the guard, or is threatening the
    // guarded spot (close to the home anchor). Otherwise, leash back home.
    int target_x = home_x;
    int target_y = home_y;

    if (dist_to_guard <= GUARD_AGGRO_RADIUS || dist_to_home <= GUARD_PROTECT_RADIUS) {
        target_x = px;
        target_y = py;
    }

    bfs_step_toward(map, monster_node, player, target_x, target_y);

    // Throttle to one decision per movement period, even when holding position
    // (already home or target unreachable), to avoid recomputing every frame.
    timer_start(monster_node_get_timer(monster_node), DURATION_MONSTER_MOVE);
}
