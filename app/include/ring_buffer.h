
#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <zephyr/kernel.h>
#include <stdint.h>

#include "imu_data.h"

#ifdef CONFIG_GESTURE_RING_BUFFER_CAPACITY
#define RING_BUFFER_CAPACITY CONFIG_GESTURE_RING_BUFFER_CAPACITY
#else
#define RING_BUFFER_CAPACITY 100
#endif

struct ring_buffer
{
    struct imu_sample buffer[RING_BUFFER_CAPACITY];

    uint32_t head;
    uint32_t tail;
    uint32_t count;
    uint32_t dropped_samples;
    uint32_t max_backlog;

    struct k_mutex lock;
};

void ring_buffer_init(struct ring_buffer *rb);

int ring_buffer_put(struct ring_buffer *rb,
                    const struct imu_sample *sample);

int ring_buffer_get(struct ring_buffer *rb,
                    struct imu_sample *sample);

uint32_t ring_buffer_dropped_count(struct ring_buffer *rb);

uint32_t ring_buffer_backlog(struct ring_buffer *rb);

uint32_t ring_buffer_max_backlog(struct ring_buffer *rb);

#endif
