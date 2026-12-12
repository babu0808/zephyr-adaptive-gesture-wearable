
#ifndef GESTURE_CLASSIFIER_H
#define GESTURE_CLASSIFIER_H

#include "gesture_features.h"

enum gesture_type
{
    GESTURE_NONE,
    GESTURE_WRIST_FLICK,
    GESTURE_CLOCKWISE,
    GESTURE_ANTICLOCKWISE,
    GESTURE_DOUBLE_MOVEMENT
};

struct gesture_result
{
    enum gesture_type type;
    uint8_t confidence;
};

int gesture_classify(
    const struct gesture_features *features,
    struct gesture_result *result
);

#endif
