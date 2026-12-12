
#include <zephyr/kernel.h>
#include <errno.h>

#include "ring_buffer.h"

void ring_buffer_init(struct ring_buffer *rb)
{
    rb->head = 0;
    rb->tail = 0;
    rb->count = 0;
    rb->dropped_samples = 0;

    k_mutex_init(&rb->lock);
}

int ring_buffer_put(struct ring_buffer *rb,
                    const struct imu_sample *sample)
{
    if (rb == NULL || sample == NULL)
    {
        return -EINVAL;
    }

    k_mutex_lock(&rb->lock, K_FOREVER);

    /* Buffer full: drop newest sample */
    if (rb->count == RING_BUFFER_CAPACITY)
    {
        rb->dropped_samples++;

        k_mutex_unlock(&rb->lock);

        return -ENOSPC;
    }

    /* Insert at head */
    rb->buffer[rb->head] = *sample;

    rb->head = (rb->head + 1U) % RING_BUFFER_CAPACITY;

    rb->count++;

    k_mutex_unlock(&rb->lock);

    return 0;
}

int ring_buffer_get(struct ring_buffer *rb,
                    struct imu_sample *sample)
{
    if (rb == NULL || sample == NULL)
    {
        return -EINVAL;
    }

    k_mutex_lock(&rb->lock, K_FOREVER);

    /* Buffer empty */
    if (rb->count == 0U)
    {
        k_mutex_unlock(&rb->lock);

        return -ENODATA;
    }

    /* Read from tail */
    *sample = rb->buffer[rb->tail];

    rb->tail = (rb->tail + 1U) % RING_BUFFER_CAPACITY;

    rb->count--;

    k_mutex_unlock(&rb->lock);

    return 0;
}

uint32_t ring_buffer_dropped_count(struct ring_buffer *rb)
{
    uint32_t dropped;

    k_mutex_lock(&rb->lock, K_FOREVER);

    dropped = rb->dropped_samples;

    k_mutex_unlock(&rb->lock);

    return dropped;
}
