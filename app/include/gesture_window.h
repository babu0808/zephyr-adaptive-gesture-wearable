
#ifndef GESTURE_WINDOW_H
#define GESTURE_WINDOW_H

#include <stdint.h>
#include <stdbool.h>

#include "imu_data.h"

#define GESTURE_WINDOW_SIZE       50
#define GESTURE_WINDOW_HOP_SIZE  10

struct gesture_window
{
    struct imu_sample samples[GESTURE_WINDOW_SIZE];

    uint32_t write_index;
    uint32_t sample_count;
    uint32_t samples_since_update;

    bool ready;
};

void gesture_window_init(struct gesture_window *window);

bool gesture_window_add_sample(
    struct gesture_window *window,
    const struct imu_sample *sample
);

bool gesture_window_get_samples(
    struct gesture_window *window,
    struct imu_sample *output
);

#endif
