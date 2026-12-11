#include "../include/sound.h"
#include "../include/misc.h"
#include "../include/events.h"
#include <SDL/SDL.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define SND_FREQ     22050
#define MAX_CHANNELS 8      /* channel 0 is reserved for the looping music */

/**
 * @brief A synthesized sound: signed 16-bit mono samples and their count.
 */
struct clip {
    Sint16 *data;
    int length;
};

/**
 * @brief A currently playing sound on one mixing channel.
 */
struct channel {
    const Sint16 *data;
    int length;
    int pos;
    int loop;
    int active;
};

static struct clip effects[NUM_SOUND_EFFECTS];
static struct clip music;
static struct channel channels[MAX_CHANNELS];
static int audio_ready = 0;

/* --- Audio thread: additively mixes every active channel into the stream. --- */
static void mix_audio(void *udata, Uint8 *stream, int len) {
    (void) udata;

    int num_samples = len / (int) sizeof(Sint16);
    Sint16 *out = (Sint16 *) stream;

    memset(stream, 0, len);

    for (int c = 0; c < MAX_CHANNELS; c++) {
        struct channel *ch = &channels[c];

        if (!ch->active) {
            continue;
        }

        for (int i = 0; i < num_samples; i++) {
            if (ch->pos >= ch->length) {
                if (ch->loop) {
                    ch->pos = 0;
                } else {
                    ch->active = 0;
                    break;
                }
            }

            int mixed = out[i] + ch->data[ch->pos];

            if (mixed > 32767) {
                mixed = 32767;
            } else if (mixed < -32768) {
                mixed = -32768;
            }

            out[i] = (Sint16) mixed;
            ch->pos++;
        }
    }
}

/* --- Synthesis helpers (run once at init, on the main thread). --- */
static int ms_to_samples(int ms) {
    return SND_FREQ * ms / 1000;
}

static struct clip make_clip(int ms) {
    struct clip c;
    c.length = ms_to_samples(ms);
    c.data = xcalloc(c.length, sizeof(Sint16));
    return c;
}

/* Adds a square-wave note (with a linear fade-out) into buf[start .. start+n). */
static void add_square(Sint16 *buf, int start, int n, double freq, double vol) {
    for (int i = 0; i < n; i++) {
        double t = (double) i / SND_FREQ;
        double env = 1.0 - (double) i / n;
        double s = sin(2.0 * M_PI * freq * t) >= 0.0 ? 1.0 : -1.0;

        int v = buf[start + i] + (int) (s * vol * env * 9000.0);

        if (v > 32767) {
            v = 32767;
        } else if (v < -32768) {
            v = -32768;
        }

        buf[start + i] = (Sint16) v;
    }
}

/* Adds a decaying white-noise burst into buf[start .. start+n). */
static void add_noise(Sint16 *buf, int start, int n, double vol) {
    for (int i = 0; i < n; i++) {
        double env = 1.0 - (double) i / n;
        env = env * env;

        int r = rand() % 2000 - 1000;
        int v = buf[start + i] + (int) (r * vol * env);

        if (v > 32767) {
            v = 32767;
        } else if (v < -32768) {
            v = -32768;
        }

        buf[start + i] = (Sint16) v;
    }
}

/* Builds a clip made of successive square-wave notes of equal duration. */
static struct clip build_notes(const double *freqs, int count, int note_ms, double vol) {
    int ns = ms_to_samples(note_ms);
    struct clip c;

    c.length = ns * count;
    c.data = xcalloc(c.length, sizeof(Sint16));

    for (int k = 0; k < count; k++) {
        add_square(c.data, k * ns, ns, freqs[k], vol);
    }

    return c;
}

static void synthesize(void) {
    double bomb[] = {110};
    effects[SOUND_BOMB] = build_notes(bomb, 1, 140, 0.8);

    effects[SOUND_EXPLOSION] = make_clip(350);
    add_noise(effects[SOUND_EXPLOSION].data, 0, effects[SOUND_EXPLOSION].length, 1.0);
    add_square(effects[SOUND_EXPLOSION].data, 0, effects[SOUND_EXPLOSION].length, 70, 0.4);

    double bonus[] = {660, 990};
    effects[SOUND_BONUS] = build_notes(bonus, 2, 90, 0.7);

    double key[] = {1200};
    effects[SOUND_KEY] = build_notes(key, 1, 120, 0.6);

    double door[] = {300, 500};
    effects[SOUND_DOOR] = build_notes(door, 2, 100, 0.7);

    double hit[] = {392, 196};
    effects[SOUND_HIT] = build_notes(hit, 2, 110, 0.8);

    double level[] = {523, 659, 784};
    effects[SOUND_LEVEL] = build_notes(level, 3, 110, 0.7);

    double win[] = {523, 659, 784, 1046};
    effects[SOUND_WIN] = build_notes(win, 4, 150, 0.7);

    double lose[] = {392, 311, 196};
    effects[SOUND_LOSE] = build_notes(lose, 3, 180, 0.7);

    double menu_move[] = {784};
    effects[SOUND_MENU_MOVE] = build_notes(menu_move, 1, 45, 0.5);

    double menu_select[] = {659, 988};
    effects[SOUND_MENU_SELECT] = build_notes(menu_select, 2, 70, 0.6);

    double melody[] = {
            392, 392, 440, 392, 523, 494,
            392, 392, 440, 392, 587, 523,
            392, 392, 784, 659, 523, 494, 440,
            698, 698, 659, 523, 587, 523
    };
    music = build_notes(melody, (int) (sizeof(melody) / sizeof(melody[0])), 200, 0.30);
}

void sound_init(void) {
    SDL_AudioSpec desired;

    memset(&desired, 0, sizeof(desired));
    desired.freq = SND_FREQ;
    desired.format = AUDIO_S16SYS;
    desired.channels = 1;
    desired.samples = 1024;
    desired.callback = mix_audio;

    if (SDL_OpenAudio(&desired, NULL) < 0) {
        audio_ready = 0;
        return;
    }

    synthesize();

    audio_ready = 1;
    SDL_PauseAudio(0);
}

void sound_play(enum sound_effect effect) {
    if (!audio_ready || effect < 0 || effect >= NUM_SOUND_EFFECTS) {
        return;
    }

    SDL_LockAudio();

    for (int c = 1; c < MAX_CHANNELS; c++) {
        if (!channels[c].active) {
            channels[c].data = effects[effect].data;
            channels[c].length = effects[effect].length;
            channels[c].pos = 0;
            channels[c].loop = 0;
            channels[c].active = 1;
            break;
        }
    }

    SDL_UnlockAudio();
}

/** The sound effect of each game event. */
static const enum sound_effect EVENT_SOUNDS[NUM_GAME_EVENTS] = {
    [EVENT_BOMB_DROPPED] = SOUND_BOMB,
    [EVENT_EXPLOSION] = SOUND_EXPLOSION,
    [EVENT_BONUS_TAKEN] = SOUND_BONUS,
    [EVENT_KEY_TAKEN] = SOUND_KEY,
    [EVENT_DOOR_OPENED] = SOUND_DOOR,
    [EVENT_PLAYER_HIT] = SOUND_HIT,
    [EVENT_LEVEL_CHANGED] = SOUND_LEVEL
};

void sound_play_events(void) {
    for (int event = 0; event < NUM_GAME_EVENTS; event++) {
        for (int count = events_take(event); count > 0; count--) {
            sound_play(EVENT_SOUNDS[event]);
        }
    }
}

void sound_play_music(void) {
    if (!audio_ready) {
        return;
    }

    SDL_LockAudio();

    channels[0].data = music.data;
    channels[0].length = music.length;
    channels[0].pos = 0;
    channels[0].loop = 1;
    channels[0].active = 1;

    SDL_UnlockAudio();
}

void sound_free(void) {
    if (audio_ready) {
        SDL_CloseAudio();
        audio_ready = 0;
    }

    for (int i = 0; i < NUM_SOUND_EFFECTS; i++) {
        free(effects[i].data);
        effects[i].data = NULL;
    }

    free(music.data);
    music.data = NULL;
}
