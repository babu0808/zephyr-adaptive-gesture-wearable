
#include <math.h>
#include <errno.h>
#include <stddef.h>
#include <stdbool.h>

#include "gesture_features.h"
#include "gesture_config.h"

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

static uint32_t count_accel_peaks(
    const struct imu_sample *samples,
    uint32_t sample_count)
{
    bool active_region = false;
    bool has_accepted_peak = false;
    uint32_t accepted_peak_index = 0U;
    uint32_t candidate_peak_index = 0U;
    float candidate_peak = 0.0f;
    uint32_t peak_count = 0U;

    for (uint32_t i = 0U; i < sample_count; i++)
    {
        float accel_magnitude =
            calculate_accel_magnitude(&samples[i]);
        float dynamic_accel =
            fabsf(accel_magnitude - 1000.0f);

        if (!active_region)
        {
            if (dynamic_accel > GESTURE_ACCEL_ENTER_THRESHOLD_MG)
            {
                active_region = true;
                candidate_peak = dynamic_accel;
                candidate_peak_index = i;
            }
        }
        else
        {
            if (dynamic_accel > candidate_peak)
            {
                candidate_peak = dynamic_accel;
                candidate_peak_index = i;
            }

            if (dynamic_accel <= GESTURE_ACCEL_LEAVE_THRESHOLD_MG)
            {
                if (!has_accepted_peak ||
                    candidate_peak_index >= accepted_peak_index +
                        GESTURE_MIN_PEAK_SEPARATION_SAMPLES)
                {
                    peak_count++;
                    accepted_peak_index = candidate_peak_index;
                    has_accepted_peak = true;
                }

                active_region = false;
                candidate_peak = 0.0f;
            }
        }
    }

    if (active_region)
    {
        if (!has_accepted_peak ||
            candidate_peak_index >= accepted_peak_index +
                GESTURE_MIN_PEAK_SEPARATION_SAMPLES)
        {
            peak_count++;
        }
    }

    return peak_count;
}

static uint32_t count_gyro_peaks(
    const struct imu_sample *samples,
    uint32_t sample_count)
{
    bool active_region = false;
    bool has_accepted_peak = false;
    uint32_t accepted_peak_index = 0U;
    uint32_t candidate_peak_index = 0U;
    float candidate_peak = 0.0f;
    uint32_t peak_count = 0U;

    for (uint32_t i = 0U; i < sample_count; i++)
    {
        float gyro_magnitude =
            calculate_gyro_magnitude(&samples[i]);

        if (!active_region)
        {
            if (gyro_magnitude > GESTURE_GYRO_ENTER_THRESHOLD_MDPS)
            {
                active_region = true;
                candidate_peak = gyro_magnitude;
                candidate_peak_index = i;
            }
        }
        else
        {
            if (gyro_magnitude > candidate_peak)
            {
                candidate_peak = gyro_magnitude;
                candidate_peak_index = i;
            }

            if (gyro_magnitude <= GESTURE_GYRO_LEAVE_THRESHOLD_MDPS)
            {
                if (!has_accepted_peak ||
                    candidate_peak_index >= accepted_peak_index +
                        GESTURE_MIN_PEAK_SEPARATION_SAMPLES)
                {
                    peak_count++;
                    accepted_peak_index = candidate_peak_index;
                    has_accepted_peak = true;
                }

                active_region = false;
                candidate_peak = 0.0f;
            }
        }
    }

    if (active_region)
    {
        if (!has_accepted_peak ||
            candidate_peak_index >= accepted_peak_index +
                GESTURE_MIN_PEAK_SEPARATION_SAMPLES)
        {
            peak_count++;
        }
    }

    return peak_count;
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

    int64_t gyro_z_sum = 0;
    bool segment_found = false;
    uint32_t segment_start_index = 0U;
    uint32_t segment_end_index = 0U;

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
            dynamic_accel > GESTURE_ACCEL_ENTER_THRESHOLD_MG;

        bool gyro_active =
            gyro_mag > GESTURE_GYRO_ENTER_THRESHOLD_MDPS;

        bool active = accel_active || gyro_active;

        if (active)
        {
            features->active_sample_count++;
        }

        bool segment_enter =
            dynamic_accel > GESTURE_ACCEL_ENTER_THRESHOLD_MG ||
            gyro_mag > GESTURE_GYRO_ENTER_THRESHOLD_MDPS;
        bool segment_release =
            dynamic_accel <= GESTURE_ACCEL_LEAVE_THRESHOLD_MG &&
            gyro_mag <= GESTURE_GYRO_LEAVE_THRESHOLD_MDPS;

        if (segment_enter)
        {
            if (!segment_found)
            {
                segment_found = true;
                segment_start_index = i;
            }

            segment_end_index = i;
        }
        else if (segment_found && !segment_release)
        {
            segment_end_index = i;
        }

        if (gyro_active)
        {
            gyro_z_sum += samples[i].gyro_z;
        }
    }

    features->accel_peak_count =
        count_accel_peaks(samples, sample_count);
    features->gyro_peak_count =
        count_gyro_peaks(samples, sample_count);

    features->movement_peak_count =
        features->accel_peak_count +
        features->gyro_peak_count;

    features->active_duration_ms =
        features->active_sample_count * sample_period_ms;

    if (segment_found)
    {
        features->gesture_start_sequence =
            samples[segment_start_index].sequence;
        features->gesture_end_sequence =
            samples[segment_end_index].sequence;
        features->gesture_start_timestamp_ms =
            samples[segment_start_index].timestamp_ms;
        features->gesture_end_timestamp_ms =
            samples[segment_end_index].timestamp_ms;

        if (features->gesture_end_timestamp_ms >
            features->gesture_start_timestamp_ms)
        {
            features->gesture_duration_ms =
                features->gesture_end_timestamp_ms -
                features->gesture_start_timestamp_ms +
                sample_period_ms;
        }
        else
        {
            features->gesture_duration_ms =
                (segment_end_index - segment_start_index + 1U) *
                sample_period_ms;
        }

        features->gesture_segment_valid =
            features->gesture_duration_ms >= GESTURE_MIN_DURATION_MS &&
            features->gesture_duration_ms <= GESTURE_MAX_DURATION_MS;
    }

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
