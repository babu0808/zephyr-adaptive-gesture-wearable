#ifndef SIGNAL_PROCESSING_H
#define SIGNAL_PROCESSING_H

#include <stdint.h>
#include <stdbool.h>

#include "imu_data.h"

struct signal_features
{
    float avg_accel_magnitude;
    float max_accel_magnitude;
    float min_accel_magnitude;

    float avg_gyro_magnitude;
    float max_gyro_magnitude;
    float min_gyro_magnitude;

    float max_dynamic_accel;

    float filtered_avg_accel_magnitude;
    float filtered_avg_gyro_magnitude;
    float raw_accel_variance;
    float filtered_accel_variance;
    bool is_active;
};

int signal_process_window(
    const struct imu_sample *samples,
    uint32_t sample_count,
    struct signal_features *features
);

#endif
