
#include <errno.h>
#include <stddef.h>

#include "gesture_classifier.h"
#include "gesture_config.h"

int gesture_classify(
    const struct gesture_features *features,
    struct gesture_result *result)
{
    if (features == NULL || result == NULL)
    {
        return -EINVAL;
    }

    result->type = GESTURE_NONE;
    result->confidence = 0U;

    /* Reject weak movements */
    if (!features->gesture_segment_valid)
    {
        return 0;
    }

    if (features->peak_gyro_magnitude < GESTURE_MIN_GYRO_PEAK_MDPS &&
        features->peak_dynamic_accel < GESTURE_MIN_DYNAMIC_ACCEL_MG)
    {
        return 0;
    }

    /* Double movement */
    if (features->accel_peak_count >= GESTURE_DOUBLE_MIN_PEAKS &&
        features->peak_dynamic_accel >= GESTURE_MIN_DYNAMIC_ACCEL_MG)
    {
        result->type = GESTURE_DOUBLE_MOVEMENT;
        result->confidence = 90U;
        return 0;
    }

    /* Clockwise / anticlockwise */
    if (features->dominant_axis == GESTURE_AXIS_Z &&
        features->peak_gyro_magnitude >= GESTURE_MIN_GYRO_PEAK_MDPS &&
        features->active_duration_ms >= GESTURE_ROTATION_MIN_DURATION_MS)
    {
        if (features->z_direction == GESTURE_DIRECTION_POSITIVE)
        {
            result->type = GESTURE_CLOCKWISE;
            result->confidence = 90U;
        }
        else if (features->z_direction == GESTURE_DIRECTION_NEGATIVE)
        {
            result->type = GESTURE_ANTICLOCKWISE;
            result->confidence = 90U;
        }

        return 0;
    }

    /* Short wrist flick */
    if (features->peak_gyro_magnitude >= GESTURE_MIN_GYRO_PEAK_MDPS &&
        features->active_duration_ms <= GESTURE_FLICK_MAX_DURATION_MS)
    {
        result->type = GESTURE_WRIST_FLICK;
        result->confidence = 85U;
        return 0;
    }

    return 0;
}
