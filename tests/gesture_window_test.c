
#include <stdio.h>
#include <assert.h>

#include "gesture_window.h"

int main(void)
{
    struct gesture_window window;
    struct imu_sample sample;
    struct imu_sample output[GESTURE_WINDOW_SIZE];

    gesture_window_init(&window);

    printf("\n=== Gesture Window Test ===\n");

    /* Feed 80 samples */
    for (uint32_t i = 1; i <= 80; i++)
    {
        sample.sequence = i;
        sample.timestamp_ms = i * 20;

        sample.accel_x = i;
        sample.accel_y = i * 2;
        sample.accel_z = 1000;

        sample.gyro_x = i * 3;
        sample.gyro_y = i * 4;
        sample.gyro_z = i * 5;

        bool updated = gesture_window_add_sample(
            &window, &sample);

        if (updated)
        {
            printf("Window updated at sample: %u\n", i);

            assert(gesture_window_get_samples(
                &window, output));

            printf("Oldest sample: %u\n",
                   output[0].sequence);

            printf("Newest sample: %u\n",
                   output[GESTURE_WINDOW_SIZE - 1].sequence);
        }
    }

    /* Verify final window contains samples 31-80 */
    assert(window.ready);
    assert(window.sample_count == 50);

    assert(gesture_window_get_samples(&window, output));

    assert(output[0].sequence == 31);
    assert(output[49].sequence == 80);

    printf("\nAll sliding window tests passed!\n");

    return 0;
}
