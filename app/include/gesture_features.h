
#ifndef GESTURE_FEATURES_H
#define GESTURE_FEATURES_H

#include <stdint.h>

#include "imu_data.h"

enum gesture_axis
{
    GESTURE_AXIS_NONE,
    GESTURE_AXIS_X,
    GESTURE_AXIS_Y,
    GESTURE_AXIS_Z
};

enum gesture_direction
{
    GESTURE_DIRECTION_NONE,
    GESTURE_DIRECTION_POSITIVE,
    GESTURE_DIRECTION_NEGATIVE
};

struct gesture_features
{
    /* Overall rotational activity */
    float peak_gyro_magnitude;

    /* Signed peak values on individual axes */
    int16_t peak_gyro_x;
    int16_t peak_gyro_y;
    int16_t peak_gyro_z;

    /* Dominant rotational axis */
    enum gesture_axis dominant_axis;

    /* Direction based on Z-axis rotation */
    enum gesture_direction z_direction;

    /* Acceleration information */
    float peak_dynamic_accel;

    /* Movement characteristics */
    uint32_t active_sample_count;
    uint32_t active_duration_ms;
    uint32_t movement_peak_count;
    uint32_t accel_peak_count;
    uint32_t gyro_peak_count;
};

int gesture_extract_features(
    const struct imu_sample *samples,
    uint32_t sample_count,
    uint32_t sample_period_ms,
    struct gesture_features *features
);

#endif
