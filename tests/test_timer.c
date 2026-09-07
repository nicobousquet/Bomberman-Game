#include "../sources/include/timer.h"
#include "test_framework.h"

void suite_timer(void) {
    struct timer *t = timer_new();

    CHECK_INT_EQ(timer_is_over(t), 1, "a fresh timer is already over");

    timer_start(t, 1000);
    CHECK_INT_EQ(timer_is_over(t), 0, "a started timer is not over");
    CHECK_INT_EQ(timer_get_duration(t), 1000, "duration is stored");

    timer_update(t);
    CHECK(timer_get_remaining(t) > 0 && timer_get_remaining(t) <= 1000,
          "remaining stays within (0, duration]");

    /* Force the elapsed time past the duration by moving the start far into the
     * past (SDL_GetTicks() can be near zero this early in the run). */
    timer_start(t, 10);
    timer_set_start_time(t, -100000);
    timer_update(t);
    CHECK_INT_EQ(timer_is_over(t), 1, "timer is over once elapsed exceeds duration");

    timer_free(t);
}
