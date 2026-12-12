
#include <stdio.h>
#include <string.h>

#include "gesture_features.h"

#define SAMPLE_COUNT 50U
#define SAMPLE_PERIOD_MS 20U

static int test_rotation(
    int16_t gyro_z,
    enum gesture_direction expected_direction)
{
    struct imu_sample samples[SAMPLE_COUNT] = {0};
    struct gesture_features features;

    for (uint32_t i = 0; i < SAMPLE_COUNT; i++)
    {
        samples[i].accel_z = 1000;
    }

    for (uint32_t i = 10; i < 20; i++)
    {
        samples[i].gyro_z = gyro_z;
    }

    int ret = gesture_extract_features(
        samples,
        SAMPLE_COUNT,
        SAMPLE_PERIOD_MS,
        &features
    );

    if (ret != 0)
        return 1;

    printf("\nPeak gyro: %.2f mdps\n",
           features.peak_gyro_magnitude);

    printf("Active duration: %u ms\n",
           features.active_duration_ms);

    printf("Movement peaks: %u\n",
           features.movement_peak_count);

    printf("Dominant axis: %d\n",
           features.dominant_axis);

    printf("Direction: %d\n",
           features.z_direction);

    return (features.dominant_axis == GESTURE_AXIS_Z &&
            features.z_direction == expected_direction &&
            features.movement_peak_count == 1U) ? 0 : 1;
}

static int test_double_movement(void)
{
    struct imu_sample samples[SAMPLE_COUNT] = {0};
    struct gesture_features features;

    for (uint32_t i = 0; i < SAMPLE_COUNT; i++)
    {
        samples[i].accel_z = 1000;
    }

    /* First acceleration pulse */
    for (uint32_t i = 5; i < 8; i++)
    {
        samples[i].accel_x = 500;
    }

    /* Second acceleration pulse */
    for (uint32_t i = 15; i < 18; i++)
    {
        samples[i].accel_x = 500;
    }

    int ret = gesture_extract_features(
        samples,
        SAMPLE_COUNT,
        SAMPLE_PERIOD_MS,
        &features
    );

    if (ret != 0)
        return 1;

    printf("\nDouble movement test\n");
    printf("Movement peaks: %u\n",
           features.movement_peak_count);

    printf("Active duration: %u ms\n",
           features.active_duration_ms);

    return (features.movement_peak_count == 2U) ? 0 : 1;
}

int main(void)
{
    int failures = 0;

    printf("TEST 1: POSITIVE Z ROTATION\n");

    failures += test_rotation(
        12000,
        GESTURE_DIRECTION_POSITIVE
    );

    printf("\nTEST 2: NEGATIVE Z ROTATION\n");

    failures += test_rotation(
        -12000,
        GESTURE_DIRECTION_NEGATIVE
    );

    printf("\nTEST 3: DOUBLE MOVEMENT\n");

    failures += test_double_movement();

    printf("\n========================\n");

    if (failures == 0)
    {
        printf("ALL GESTURE FEATURE TESTS PASSED\n");
        return 0;
    }

    printf("%d TEST(S) FAILED\n", failures);
    return 1;
}
