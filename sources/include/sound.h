#ifndef SOUND_H
#define SOUND_H

/**
 * @brief The sound effects available in the game.
 */
enum sound_effect {
    SOUND_BOMB,        /**< A bomb is dropped. */
    SOUND_EXPLOSION,   /**< A bomb explodes. */
    SOUND_BONUS,       /**< A bonus is picked up. */
    SOUND_KEY,         /**< A key is picked up. */
    SOUND_DOOR,        /**< A door is opened. */
    SOUND_HIT,         /**< The player loses a life. */
    SOUND_LEVEL,       /**< The player enters the next level. */
    SOUND_WIN,         /**< The player wins. */
    SOUND_LOSE,        /**< The player loses. */
    SOUND_MENU_MOVE,   /**< The menu selection moves. */
    SOUND_MENU_SELECT, /**< A menu entry is validated. */
    NUM_SOUND_EFFECTS
};

/**
 * @brief Open the audio device and synthesize the sound effects and music.
 * If no audio device is available, sound is silently disabled and every
 * other sound function becomes a no-op (the game keeps running).
 */
void sound_init(void);

/**
 * @brief Play a sound effect (does nothing if audio is disabled).
 * @param effect The sound effect to play.
 */
void sound_play(enum sound_effect effect);

/**
 * @brief Play the sound effect of every game event reported since the last
 * call (see events.h), and forget those events.
 */
void sound_play_events(void);

/**
 * @brief Start the looping background music (does nothing if audio is disabled).
 */
void sound_play_music(void);

/**
 * @brief Close the audio device and free the synthesized sounds.
 */
void sound_free(void);

#endif /* SOUND_H */
