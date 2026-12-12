
#include <string.h>
#include "gesture_window.h"

void gesture_window_init(struct gesture_window *window)
{
    if (window == NULL)
    {
        return;
    }

    memset(window, 0, sizeof(*window));
}

bool gesture_window_add_sample(
    struct gesture_window *window,
    const struct imu_sample *sample)
{
    if (window == NULL || sample == NULL)
    {
        return false;
    }

    /* Insert new sample */
    window->samples[window->write_index] = *sample;

    /* Advance circular buffer index */
    window->write_index =
        (window->write_index + 1U) % GESTURE_WINDOW_SIZE;

    /* Track collected samples */
	if (window->sample_count < GESTURE_WINDOW_SIZE)
{
    window->sample_count++;

    if (window->sample_count == GESTURE_WINDOW_SIZE)
    {
        window->ready = true;
        window->samples_since_update = 0U;

        return true;
    }

    return false;
}

window->samples_since_update++;

if (window->samples_since_update >= GESTURE_WINDOW_HOP_SIZE)
{
    window->samples_since_update = 0U;
    return true;
}
    return false;
}

bool gesture_window_get_samples(
    struct gesture_window *window,
    struct imu_sample *output)
{
    if (window == NULL || output == NULL || !window->ready)
    {
        return false;
    }

    /* Oldest sample is at write_index */
    for (uint32_t i = 0; i < GESTURE_WINDOW_SIZE; i++)
    {
        uint32_t index =
            (window->write_index + i) % GESTURE_WINDOW_SIZE;

        output[i] = window->samples[index];
    }

    return true;
}
