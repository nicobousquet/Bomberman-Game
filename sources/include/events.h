#ifndef EVENTS_H
#define EVENTS_H

/**
 * @brief What happened in the game that the player should notice.
 *
 * The game logic only reports these events; the presentation layer decides
 * how to render them (today: a sound effect each, see sound_play_events).
 * This keeps the logic free of any audio code.
 */
enum game_event {
    EVENT_BOMB_DROPPED,  /**< The player dropped a bomb. */
    EVENT_EXPLOSION,     /**< A bomb exploded on the player's level. */
    EVENT_BONUS_TAKEN,   /**< The player picked up a bonus. */
    EVENT_KEY_TAKEN,     /**< The player picked up a key. */
    EVENT_DOOR_OPENED,   /**< The player opened a door with a key. */
    EVENT_PLAYER_HIT,    /**< The player lost a life. */
    EVENT_LEVEL_CHANGED, /**< The player went through a door to another level. */
    NUM_GAME_EVENTS
};

/**
 * @brief Report that an event happened.
 * @param event The event.
 */
void events_emit(enum game_event event);

/**
 * @brief Tell how many times an event happened since it was last taken, and
 * forget them.
 * @param event The event.
 * @return The number of times it was emitted.
 */
int events_take(enum game_event event);

/**
 * @brief Forget every pending event.
 */
void events_clear(void);

#endif /* EVENTS_H */
