#include <stddef.h>

#include "gesture_deduplicator.h"

void gesture_deduplicator_init(
    struct gesture_deduplicator *deduplicator)
{
    if (deduplicator == NULL)
    {
        return;
    }

    deduplicator->last_type = GESTURE_NONE;
    deduplicator->inactive_windows = 0U;
    deduplicator->armed = true;
}

bool gesture_deduplicator_should_publish(
    struct gesture_deduplicator *deduplicator,
    enum gesture_type type)
{
    if (deduplicator == NULL)
    {
        return false;
    }

    if (type == GESTURE_NONE)
    {
        deduplicator->inactive_windows++;

        if (deduplicator->inactive_windows >=
            GESTURE_INACTIVE_WINDOWS_TO_REARM)
        {
            deduplicator->inactive_windows =
                GESTURE_INACTIVE_WINDOWS_TO_REARM;
            deduplicator->armed = true;
        }

        return false;
    }

    deduplicator->inactive_windows = 0U;

    if (!deduplicator->armed)
    {
        return false;
    }

    deduplicator->last_type = type;
    deduplicator->armed = false;
    return true;
}
