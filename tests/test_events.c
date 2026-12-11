#include "../sources/include/events.h"
#include "test_framework.h"

void suite_events(void) {
    events_clear();
    CHECK_INT_EQ(events_take(EVENT_KEY_TAKEN), 0, "nothing happened yet");

    events_emit(EVENT_KEY_TAKEN);
    events_emit(EVENT_KEY_TAKEN);
    events_emit(EVENT_EXPLOSION);

    CHECK_INT_EQ(events_take(EVENT_KEY_TAKEN), 2, "every emission is counted");
    CHECK_INT_EQ(events_take(EVENT_KEY_TAKEN), 0, "taking the events resets their count");
    CHECK_INT_EQ(events_take(EVENT_EXPLOSION), 1, "events are counted by kind");

    events_emit(EVENT_BONUS_TAKEN);
    events_clear();
    CHECK_INT_EQ(events_take(EVENT_BONUS_TAKEN), 0, "clearing forgets every event");
}
