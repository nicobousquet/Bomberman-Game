#include "../include/events.h"
#include <assert.h>

/** How many times each event was emitted since it was last taken. */
static int pending[NUM_GAME_EVENTS];

void events_emit(enum game_event event) {
    assert(event >= 0 && event < NUM_GAME_EVENTS);

    pending[event]++;
}

int events_take(enum game_event event) {
    assert(event >= 0 && event < NUM_GAME_EVENTS);

    int count = pending[event];

    pending[event] = 0;

    return count;
}

void events_clear(void) {
    for (int i = 0; i < NUM_GAME_EVENTS; i++) {
        pending[i] = 0;
    }
}
