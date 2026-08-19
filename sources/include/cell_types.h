#ifndef CELL_TYPES_H
#define CELL_TYPES_H

/**
 * @enum monster_strategy
 * @brief Represents the moving strategy of the monster.
 */
enum monster_strategy {
    RANDOM_STRATEGY,
    BFS_STRATEGY,
    GUARD_STRATEGY
};

/**
 * @brief Enumeration of bomb types.
 */
enum bomb_state {
    DONE = -1,
    EXPLODING = 0x00, /**< Explosion state. */
    TTL1 = 0x01, /**< Time-to-live state 1. */
    TTL2 = 0x02, /**< Time-to-live state 2. */
    TTL3 = 0x03, /**< Time-to-live state 3. */
    TTL4 = 0x04, /**< Time-to-live state 4. */
    INIT = 0x05  /**< Initial state. */
};

/**
 * @brief Enumeration of bonus types.
 */
enum bonus_type {
    BONUS_BOMB_RANGE_DEC = 0x02, /**< Bonus type for decreasing bomb range. */
    BONUS_BOMB_RANGE_INC = 0x04, /**< Bonus type for increasing bomb range. */
    BONUS_BOMB_NB_DEC = 0x06, /**< Bonus type for decreasing bomb count. */
    BONUS_BOMB_NB_INC = 0x08, /**< Bonus type for increasing bomb count. */
    BONUS_LIFE = 0x0a, /**< Bonus type for extra life. */
    RANDOM = 0x0c, /**< Random bonus type. */
    BONUS_MONSTER = 0x0e /**< Bonus type for summoning a monster. */
};

/**
 * @brief Enumeration of scenery types.
 */
enum scenery_type {
    SCENERY_STONE = 0x01, /**< Stone scenery type. */
    SCENERY_TREE = 0x02, /**< Tree scenery type. */
    SCENERY_PRINCESS = 0x04 /**< Princess scenery type. */
};

/**
 * @brief Enumeration of door statuses.
 */
enum door_status {
    OPENED = 0x00, /**< Opened door status. */
    CLOSED = 0x01  /**< Closed door status. */
};

/**
 * @brief Enumeration of levels.
 */
enum levels {
    LEVEL1 = 0x00, /**< Level 1. */
    LEVEL2 = 0x02, /**< Level 2. */
    LEVEL3 = 0x04, /**< Level 3. */
    LEVEL4 = 0x06, /**< Level 4. */
    LEVEL5 = 0x08, /**< Level 5. */
    LEVEL6 = 0x0a, /**< Level 6. */
    LEVEL7 = 0x0c, /**< Level 7. */
    LEVEL8 = 0x0e  /**< Level 8. */
};

/**
 * @brief Enumeration of cell types.
 */
enum cell_type {
    CELL_EMPTY = 0x00, /**< Empty cell type. */
    CELL_SCENERY = 0x10, /**< Scenery cell type. */
    CELL_BOX = 0x20, /**< Box cell type. */
    CELL_DOOR = 0x30, /**< Door cell type. */
    CELL_KEY = 0x40, /**< Key cell type. */
    CELL_BONUS = 0x50, /**< Bonus cell type. */
    CELL_MONSTER = 0x60, /**< Monster cell type. */
    CELL_BOMB = 0x70 /**< Bomb cell type. */
};

#endif //CELL_TYPES_H
