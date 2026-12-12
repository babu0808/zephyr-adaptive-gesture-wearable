
#include <math.h>
#include <errno.h>
#include <stddef.h>

#include "signal_processing.h"

#define ACCEL_ACTIVITY_THRESHOLD_MG    50.0f
#define GYRO_ACTIVITY_THRESHOLD_MDPS   500.0f

#define FILTER_WINDOW_SIZE 5U

static float calculate_accel_magnitude(const struct imu_sample *sample)
{
    float x = (float)sample->accel_x;
    float y = (float)sample->accel_y;
    float z = (float)sample->accel_z;

    return sqrtf(x*x + y*y + z*z);
}

static float calculate_gyro_magnitude(const struct imu_sample *sample)
{
    float x = (float)sample->gyro_x;
    float y = (float)sample->gyro_y;
    float z = (float)sample->gyro_z;

    return sqrtf(x*x + y*y + z*z);
}

static void update_variance(
    float value,
    float *mean,
    float *m2,
    uint32_t count)
{
    float delta = value - *mean;

    *mean += delta / count;

    float delta2 = value - *mean;

    *m2 += delta * delta2;
}
int signal_process_window(
    const struct imu_sample *samples,
    uint32_t sample_count,
    struct signal_features *features)
{
    if (samples == NULL || features == NULL || sample_count == 0U)
    {
        return -EINVAL;
    }

    float accel_sum = 0.0f;
    float gyro_sum = 0.0f;

    float max_accel = 0.0f;
    float min_accel = INFINITY;

    float max_gyro = 0.0f;
    float min_gyro = INFINITY;

    float max_dynamic_accel = 0.0f;

    /* Moving-average filter state */
    float accel_history[FILTER_WINDOW_SIZE] = {0};
    float gyro_history[FILTER_WINDOW_SIZE] = {0};

    float accel_filter_sum = 0.0f;
    float gyro_filter_sum = 0.0f;

    float filtered_accel_sum = 0.0f;
    float filtered_gyro_sum = 0.0f;

	float raw_accel_mean = 0.0f;
	float raw_accel_m2 = 0.0f;

	float filtered_accel_mean = 0.0f;
	float filtered_accel_m2 = 0.0f;

    uint32_t filtered_count = 0U;

    for (uint32_t i = 0; i < sample_count; i++)
    {
        float accel = calculate_accel_magnitude(&samples[i]);
        float gyro = calculate_gyro_magnitude(&samples[i]);
	update_variance(
    accel,
    &raw_accel_mean,
    &raw_accel_m2,
    i + 1U);

        /* Raw feature accumulation */
        accel_sum += accel;
        gyro_sum += gyro;

        if (accel > max_accel)
            max_accel = accel;

        if (accel < min_accel)
            min_accel = accel;

        if (gyro > max_gyro)
            max_gyro = gyro;

        if (gyro < min_gyro)
            min_gyro = gyro;

        /* Dynamic acceleration */
        float dynamic_accel = fabsf(accel - 1000.0f);

        if (dynamic_accel > max_dynamic_accel)
            max_dynamic_accel = dynamic_accel;

        /* Moving-average filter */
        uint32_t index = i % FILTER_WINDOW_SIZE;

        if (i >= FILTER_WINDOW_SIZE)
        {
            accel_filter_sum -= accel_history[index];
            gyro_filter_sum -= gyro_history[index];
        }

        accel_history[index] = accel;
        gyro_history[index] = gyro;

        accel_filter_sum += accel;
        gyro_filter_sum += gyro;

        /* Use only complete five-sample windows */
        if (i >= FILTER_WINDOW_SIZE - 1U)
        {
            float filtered_accel =
                accel_filter_sum / FILTER_WINDOW_SIZE;
		update_variance(
		    filtered_accel,
		    &filtered_accel_mean,
		    &filtered_accel_m2,
		    filtered_count + 1U
		);

            float filtered_gyro =
                gyro_filter_sum / FILTER_WINDOW_SIZE;


            filtered_accel_sum += filtered_accel;
            filtered_gyro_sum += filtered_gyro;

            filtered_count++;
        }
    }

    /* Raw features */
    features->avg_accel_magnitude =
        accel_sum / sample_count;

    features->max_accel_magnitude = max_accel;
    features->min_accel_magnitude = min_accel;

    features->avg_gyro_magnitude =
        gyro_sum / sample_count;

    features->max_gyro_magnitude = max_gyro;
    features->min_gyro_magnitude = min_gyro;

    features->max_dynamic_accel = max_dynamic_accel;

    /* Filtered features */
    features->filtered_avg_accel_magnitude =
        filtered_accel_sum / filtered_count;

    features->filtered_avg_gyro_magnitude =
        filtered_gyro_sum / filtered_count;

	features->raw_accel_variance =
    raw_accel_m2 / sample_count;

features->filtered_accel_variance =
    filtered_accel_m2 / filtered_count;

    /* Activity detection */
    features->is_active =
        (max_dynamic_accel > ACCEL_ACTIVITY_THRESHOLD_MG) ||
        (max_gyro > GYRO_ACTIVITY_THRESHOLD_MDPS);

    return 0;
}
