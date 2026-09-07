#include "../sources/include/monster_node.h"
#include "../sources/include/cell_types.h"
#include "../sources/include/direction.h"
#include "test_framework.h"

void suite_monster_node(void) {
    struct monster_node *m = monster_node_new(2, 8, GUARD_STRATEGY);

    CHECK_INT_EQ(monster_node_get_x(m), 2, "initial x");
    CHECK_INT_EQ(monster_node_get_y(m), 8, "initial y");
    CHECK_INT_EQ(monster_node_get_strategy(m), GUARD_STRATEGY, "strategy stored");
    CHECK(monster_node_get_next(m) == NULL, "no next node initially");

    /* The guard anchor defaults to the spawn position. */
    CHECK_INT_EQ(monster_node_get_home_x(m), 2, "home x defaults to spawn x");
    CHECK_INT_EQ(monster_node_get_home_y(m), 8, "home y defaults to spawn y");

    monster_node_set_x(m, 5);
    monster_node_set_y(m, 6);
    CHECK_INT_EQ(monster_node_get_x(m), 5, "x setter");
    CHECK_INT_EQ(monster_node_get_y(m), 6, "y setter");
    /* Moving the monster must not move its home anchor. */
    CHECK_INT_EQ(monster_node_get_home_x(m), 2, "home x unchanged after move");
    CHECK_INT_EQ(monster_node_get_home_y(m), 8, "home y unchanged after move");

    monster_node_set_direction(m, EAST);
    CHECK_INT_EQ(monster_node_get_direction(m), EAST, "direction setter");

    monster_node_free(m);
}
