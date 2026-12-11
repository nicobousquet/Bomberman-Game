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

/*
 * A cell value is one byte: the cell type on bits b7-b4, its subtype on b3-b0.
 * The helpers below decode it, so the bit layout lives in one place.
 */

/** @brief Type of a cell (bits b7-b4). */
static inline enum cell_type cell_get_type(unsigned char cell) {
    return (enum cell_type) (cell & 0xf0);
}

/** @brief Subtype of a cell (bits b3-b0): scenery, box content, bonus, bomb state... */
static inline unsigned char cell_get_subtype(unsigned char cell) {
    return cell & 0x0f;
}

/** @brief Level a door leads to (bits b3-b1). */
static inline int door_get_level(unsigned char cell) {
    return (cell & 0x0e) >> 1;
}

/** @brief Whether a door is opened or closed (bit b0). */
static inline enum door_status door_get_status(unsigned char cell) {
    return (enum door_status) (cell & 0x01);
}

/** @brief The same door, opened. */
static inline unsigned char door_open(unsigned char cell) {
    return (unsigned char) ((cell & ~0x01) | OPENED);
}

/** @brief Kind of a box content or bonus subtype (bits b3-b1), see enum bonus_type. */
static inline enum bonus_type bonus_get_kind(unsigned char subtype) {
    return (enum bonus_type) (subtype & 0x0e);
}

/** @brief Variant bit of a box content (b0): the strategy of a hidden monster. */
static inline int bonus_get_variant(unsigned char subtype) {
    return subtype & 0x01;
}

/** @brief Strategy of a monster placed in a map file (bits b1-b0). */
static inline enum monster_strategy cell_get_monster_strategy(unsigned char cell) {
    return (enum monster_strategy) (cell & 0x03);
}

#endif //CELL_TYPES_H
