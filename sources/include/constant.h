#ifndef CONSTANT_H
#define CONSTANT_H

/**
 * @brief Name of the game window.
 */
#define WINDOW_NAME "Bombeirb"

/**
 * @brief Size (number of pixels) of a cell on the map.
 */
#define SIZE_BLOC 40

/**
 * @brief Size (number of pixels) of the banner line.
 */
#define LINE_HEIGHT 4

/**
 * @brief Size (number of pixels) of the banner height.
 */
#define BANNER_HEIGHT 40

/**
 * @brief Width (in pixels) of the welcome menu window.
 */
#define MENU_WIDTH 640

/**
 * @brief Height (in pixels) of the welcome menu window.
 */
#define MENU_HEIGHT 480

/**
 * @brief Default frames per second for the game.
 */
#define DEFAULT_GAME_FPS 30

/**
 * @brief Maximum number of bombs per map allowed.
 */
#define NUM_BOMBS_MAX 9

/**
 * @brief Maximum range of bombs Sallowed.
 */
#define RANGE_BOMBS_MAX 9

/**
 * @brief Maximum number of keys allowed.
 */
#define NUM_KEYS_MAX 9

/**
 * @brief Maximum number of lives allowed.
 */
#define NUM_LIVES_MAX 9

/**
 * @brief Duration (in milliseconds) of a bomb state.
 */
#define DURATION_BOMB_PERIOD 400

/**
 * @brief Delay (in milliseconds) before a bomb hit by an explosion goes off:
 * short, so chain reactions look like a quick cascade.
 */
#define DURATION_CHAIN_REACTION 60

/**
 * @brief Duration (in milliseconds) of a monster's movement.
 */
#define DURATION_MONSTER_MOVE 700

/**
 * @brief Duration (in milliseconds) of player's invincibility.
 */
#define DURATION_PLAYER_INVINCIBILITY 1000

/**
 * @brief Number of different bonus types.
 */
#define NUM_BONUS_TYPES 6

/**
 * @brief File where game is saved.
 */
#define BACKUP_FILE "backup/data.bin"

/**
 * @brief File where game data are stored for the initialization of the game.
 */
#define GAME_DATA_FILE "data/game_data.txt"

/**
 * @brief File where maps' data are stored for the initialization of the game.
 */
#define MAPS_FOLDER "maps"

/**
 * @brief Number of directions (NORTH, SOUTH, EAST, WEST)
 */
#define NUM_DIRECTIONS 4

/**
 * @brief Maximum number of levels (a door encodes its level on 3 bits).
 */
#define MAX_LEVELS 8

/**
 * @brief Maximum width and height of a map, in cells.
 */
#define MAP_MAX_SIZE 100

/**
 * @brief Manhattan distance (in cells) within which a GUARD monster starts
 * chasing the player because the player is close to the guard itself.
 */
#define GUARD_AGGRO_RADIUS 4

/**
 * @brief Manhattan distance (in cells) within which a GUARD monster starts
 * chasing the player because the player is threatening the guarded spot
 * (the guard's home anchor). Beyond both radii, the guard leashes back home.
 */
#define GUARD_PROTECT_RADIUS 6

#endif /* CONSTANT_H */
