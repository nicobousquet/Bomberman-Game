#include "../sources/include/bomb_node.h"
#include "../sources/include/cell_types.h"
#include "../sources/include/direction.h"
#include "test_framework.h"

void suite_bomb_node(void) {
    struct bomb_node *b = bomb_node_new(4, 6, 3);

    CHECK_INT_EQ(bomb_node_get_x(b), 4, "initial x");
    CHECK_INT_EQ(bomb_node_get_y(b), 6, "initial y");
    CHECK_INT_EQ(bomb_node_get_state(b), INIT, "initial state is INIT");
    CHECK(bomb_node_get_next(b) == NULL, "no next node initially");
    CHECK_INT_EQ(bomb_node_get_range(b), 3, "range given at creation is kept");
    CHECK_INT_EQ(bomb_node_is_player_owned(b), 0, "not a player bomb by default");

    bomb_node_set_player_owned(b, 1);
    CHECK_INT_EQ(bomb_node_is_player_owned(b), 1, "player ownership setter");

    /* Per-direction explosion ranges are independent. */
    bomb_node_set_direction_range(b, NORTH, 2);
    bomb_node_set_direction_range(b, EAST, 5);
    CHECK_INT_EQ(bomb_node_get_direction_range(b, NORTH), 2, "north range");
    CHECK_INT_EQ(bomb_node_get_direction_range(b, EAST), 5, "east range");
    CHECK_INT_EQ(bomb_node_get_direction_range(b, SOUTH), 0, "south range untouched");

    /* State machine steps down toward EXPLODING. */
    bomb_node_dec_state(b);
    CHECK_INT_EQ(bomb_node_get_state(b), TTL4, "INIT decrements to TTL4");
    bomb_node_set_state(b, EXPLODING);
    CHECK_INT_EQ(bomb_node_get_state(b), EXPLODING, "state can be set to EXPLODING");

    bomb_node_set_x(b, 1);
    bomb_node_set_y(b, 2);
    CHECK_INT_EQ(bomb_node_get_x(b), 1, "x setter");
    CHECK_INT_EQ(bomb_node_get_y(b), 2, "y setter");

    bomb_node_free(b);
}
