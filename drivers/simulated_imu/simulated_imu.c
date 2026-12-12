
#include <zephyr/kernel.h>
#include <errno.h>

#include "simulated_imu.h"

#define GESTURE_CYCLE_SAMPLES  250U
#define GESTURE_PEAK_WIDTH     5U

static uint32_t sample_count;

static int16_t pulse(uint32_t phase,
                     uint32_t center,
                     int16_t amplitude)
{
    uint32_t distance =
        (phase > center) ? (phase - center) :
                           (center - phase);

    if (distance >= GESTURE_PEAK_WIDTH)
    {
        return 0;
    }

    return (int16_t)(
        amplitude *
        (GESTURE_PEAK_WIDTH - distance) /
        GESTURE_PEAK_WIDTH
    );
}

int simulated_imu_read(struct imu_sample *sample)
{
    if (sample == NULL)
    {
        return -EINVAL;
    }

    uint32_t phase = sample_count % GESTURE_CYCLE_SAMPLES;

    sample->sequence = sample_count;
    sample->timestamp_ms = k_uptime_get_32();

    /* Default: stationary wrist */
    sample->accel_x = 0;
    sample->accel_y = 0;
    sample->accel_z = 1000;

    sample->gyro_x = 0;
    sample->gyro_y = 0;
    sample->gyro_z = 0;

    /*
     * Gesture 1: Wrist flick
     * Short rotational pulse.
     */
    if (phase >= 20U && phase <= 29U)
    {
        sample->gyro_x = pulse(phase, 25U, 25000);
    }

    /*
     * Gesture 2: Clockwise rotation
     * Positive Z-axis angular velocity.
     */
    if (phase >= 60U && phase <= 89U)
    {
        sample->gyro_z = 12000;
    }

    /*
     * Gesture 3: Anticlockwise rotation
     * Negative Z-axis angular velocity.
     */
    if (phase >= 120U && phase <= 149U)
    {
        sample->gyro_z = -12000;
    }

    /*
     * Gesture 4: Double movement
     * Two distinct acceleration pulses.
     */
    if (phase >= 170U && phase <= 179U)
    {
        sample->accel_x = pulse(phase, 175U, 500);
    }

    if (phase >= 190U && phase <= 199U)
    {
        sample->accel_x = pulse(phase, 195U, 500);
    }

    sample_count++;

    return 0;
}
