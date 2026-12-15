#ifndef GESTURE_EVENT_H
#define GESTURE_EVENT_H

#include <stdint.h>
#include "gesture_classifier.h"

struct gesture_event
{
    enum gesture_type type;

    uint8_t confidence;

    uint32_t timestamp_ms;

    uint32_t sequence;
};

#endif
