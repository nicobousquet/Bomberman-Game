#include "../sources/include/direction.h"
#include "test_framework.h"

void suite_direction(void) {
    /* EAST/WEST move x, NORTH/SOUTH move y; the other axis is unchanged. */
    CHECK_INT_EQ(direction_get_x(EAST, 5, 1), 6, "east increments x");
    CHECK_INT_EQ(direction_get_x(WEST, 5, 1), 4, "west decrements x");
    CHECK_INT_EQ(direction_get_x(NORTH, 5, 1), 5, "north keeps x");
    CHECK_INT_EQ(direction_get_x(SOUTH, 5, 3), 5, "south keeps x");

    CHECK_INT_EQ(direction_get_y(NORTH, 5, 1), 4, "north decrements y");
    CHECK_INT_EQ(direction_get_y(SOUTH, 5, 2), 7, "south increments y");
    CHECK_INT_EQ(direction_get_y(EAST, 5, 1), 5, "east keeps y");
    CHECK_INT_EQ(direction_get_y(WEST, 5, 1), 5, "west keeps y");

    /* Deltas larger than one step. */
    CHECK_INT_EQ(direction_get_x(EAST, 0, 4), 4, "east with delta 4");
    CHECK_INT_EQ(direction_get_y(NORTH, 10, 3), 7, "north with delta 3");

    /* Recover the direction between two cells (valid cardinal cases only). */
    CHECK_INT_EQ(direction_get_from_coordinates(2, 2, 3, 2), EAST, "to the east");
    CHECK_INT_EQ(direction_get_from_coordinates(2, 2, 1, 2), WEST, "to the west");
    CHECK_INT_EQ(direction_get_from_coordinates(2, 2, 2, 1), NORTH, "to the north");
    CHECK_INT_EQ(direction_get_from_coordinates(2, 2, 2, 3), SOUTH, "to the south");
}
