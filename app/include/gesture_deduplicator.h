#ifndef GESTURE_DEDUPLICATOR_H
#define GESTURE_DEDUPLICATOR_H

#include <stdbool.h>
#include "gesture_classifier.h"

#define GESTURE_INACTIVE_WINDOWS_TO_REARM 2U

struct gesture_deduplicator
{
    enum gesture_type last_type;
    uint32_t inactive_windows;
    bool armed;
};

void gesture_deduplicator_init(
    struct gesture_deduplicator *deduplicator);

bool gesture_deduplicator_should_publish(
    struct gesture_deduplicator *deduplicator,
    enum gesture_type type);

#endif
