
#include <math.h>
#include <errno.h>
#include <stddef.h>
#include <stdbool.h>

#include "gesture_features.h"

#define ACCEL_ACTIVITY_THRESHOLD_MG   50.0f
#define GYRO_ACTIVITY_THRESHOLD_MDPS  500.0f

static float calculate_accel_magnitude(
    const struct imu_sample *sample)
{
    float x = (float)sample->accel_x;
    float y = (float)sample->accel_y;
    float z = (float)sample->accel_z;

    return sqrtf(x * x + y * y + z * z);
}

static float calculate_gyro_magnitude(
    const struct imu_sample *sample)
{
    float x = (float)sample->gyro_x;
    float y = (float)sample->gyro_y;
    float z = (float)sample->gyro_z;

    return sqrtf(x * x + y * y + z * z);
}

int gesture_extract_features(
    const struct imu_sample *samples,
    uint32_t sample_count,
    uint32_t sample_period_ms,
    struct gesture_features *features)
{
    if (samples == NULL ||
        features == NULL ||
        sample_count == 0U ||
        sample_period_ms == 0U)
    {
        return -EINVAL;
    }

    *features = (struct gesture_features){0};

    bool previous_accel_active = false;
    bool previous_gyro_active = false;

    int64_t gyro_z_sum = 0;

    for (uint32_t i = 0; i < sample_count; i++)
    {
        float accel_mag =
            calculate_accel_magnitude(&samples[i]);

        float gyro_mag =
            calculate_gyro_magnitude(&samples[i]);

        float dynamic_accel =
            fabsf(accel_mag - 1000.0f);

        /* Track maximum gyro magnitude */
        if (gyro_mag > features->peak_gyro_magnitude)
        {
            features->peak_gyro_magnitude = gyro_mag;
        }

        /* Track signed peak gyro values */
        if (fabsf((float)samples[i].gyro_x) >
            fabsf((float)features->peak_gyro_x))
        {
            features->peak_gyro_x = samples[i].gyro_x;
        }

        if (fabsf((float)samples[i].gyro_y) >
            fabsf((float)features->peak_gyro_y))
        {
            features->peak_gyro_y = samples[i].gyro_y;
        }

        if (fabsf((float)samples[i].gyro_z) >
            fabsf((float)features->peak_gyro_z))
        {
            features->peak_gyro_z = samples[i].gyro_z;
        }

        /* Track maximum dynamic acceleration */
        if (dynamic_accel > features->peak_dynamic_accel)
        {
            features->peak_dynamic_accel = dynamic_accel;
        }

        bool accel_active =
            dynamic_accel > ACCEL_ACTIVITY_THRESHOLD_MG;

        bool gyro_active =
            gyro_mag > GYRO_ACTIVITY_THRESHOLD_MDPS;

        bool active = accel_active || gyro_active;

        if (active)
        {
            features->active_sample_count++;
        }

        /* Count acceleration activity bursts */
        if (accel_active && !previous_accel_active)
        {
            features->accel_peak_count++;
        }

        /* Count rotational activity bursts */
        if (gyro_active && !previous_gyro_active)
        {
            features->gyro_peak_count++;
        }

        if (gyro_active)
        {
            gyro_z_sum += samples[i].gyro_z;
        }

        previous_accel_active = accel_active;
        previous_gyro_active = gyro_active;
    }

    features->movement_peak_count =
        features->accel_peak_count +
        features->gyro_peak_count;

    features->active_duration_ms =
        features->active_sample_count * sample_period_ms;

    /* Determine dominant rotational axis */
    float peak_x = fabsf((float)features->peak_gyro_x);
    float peak_y = fabsf((float)features->peak_gyro_y);
    float peak_z = fabsf((float)features->peak_gyro_z);

    if (peak_x > peak_y && peak_x > peak_z)
    {
        features->dominant_axis = GESTURE_AXIS_X;
    }
    else if (peak_y > peak_x && peak_y > peak_z)
    {
        features->dominant_axis = GESTURE_AXIS_Y;
    }
    else if (peak_z > 0.0f)
    {
        features->dominant_axis = GESTURE_AXIS_Z;
    }

    if (gyro_z_sum > 0)
    {
        features->z_direction = GESTURE_DIRECTION_POSITIVE;
    }
    else if (gyro_z_sum < 0)
    {
        features->z_direction = GESTURE_DIRECTION_NEGATIVE;
    }

    return 0;
}
