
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

static int test_peak_boundaries(void)
{
    struct imu_sample samples[SAMPLE_COUNT] = {0};
    struct gesture_features features;

    for (uint32_t i = 0U; i < SAMPLE_COUNT; i++)
    {
        samples[i].accel_z = 1000;
    }

    samples[0].accel_x = 500;
    samples[SAMPLE_COUNT - 1U].accel_x = 500;

    int ret = gesture_extract_features(
        samples,
        SAMPLE_COUNT,
        SAMPLE_PERIOD_MS,
        &features
    );

    if (ret != 0)
        return 1;

    printf("\nBoundary peaks test\n");
    printf("Acceleration peaks: %u\n",
           features.accel_peak_count);

    return (features.accel_peak_count == 2U) ? 0 : 1;
}

static int test_noise_and_plateau(void)
{
    struct imu_sample samples[SAMPLE_COUNT] = {0};
    struct gesture_features features;

    for (uint32_t i = 0U; i < SAMPLE_COUNT; i++)
    {
        samples[i].accel_z = 1000;
        samples[i].accel_x = 10;
        samples[i].gyro_z = (i % 2U == 0U) ? 200 : -200;
    }

    int ret = gesture_extract_features(
        samples,
        SAMPLE_COUNT,
        SAMPLE_PERIOD_MS,
        &features
    );

    if (ret != 0)
        return 1;

    if (features.accel_peak_count != 0U ||
        features.gyro_peak_count != 0U)
    {
        printf("\nNoise test failed\n");
        return 1;
    }

    for (uint32_t i = 0U; i < SAMPLE_COUNT; i++)
    {
        samples[i].accel_x = 0;
        samples[i].gyro_z = 0;
    }

    for (uint32_t i = 10U; i < 16U; i++)
    {
        samples[i].gyro_x = 8000;
    }

    ret = gesture_extract_features(
        samples,
        SAMPLE_COUNT,
        SAMPLE_PERIOD_MS,
        &features
    );

    if (ret != 0)
        return 1;

    printf("\nNoise and plateau test\n");
    printf("Gyroscope peaks: %u\n",
           features.gyro_peak_count);

    return (features.gyro_peak_count == 1U) ? 0 : 1;
}

static int test_close_peaks(void)
{
    struct imu_sample samples[SAMPLE_COUNT] = {0};
    struct gesture_features features;

    for (uint32_t i = 0U; i < SAMPLE_COUNT; i++)
    {
        samples[i].accel_z = 1000;
    }

    samples[10].accel_x = 500;
    samples[11].accel_x = 500;
    samples[14].accel_x = 500;
    samples[15].accel_x = 500;

    int ret = gesture_extract_features(
        samples,
        SAMPLE_COUNT,
        SAMPLE_PERIOD_MS,
        &features
    );

    if (ret != 0)
        return 1;

    printf("\nClose peaks test\n");
    printf("Acceleration peaks: %u\n",
           features.accel_peak_count);

    return (features.accel_peak_count == 1U) ? 0 : 1;
}

static int test_segment_timing(void)
{
    struct imu_sample first_window[SAMPLE_COUNT] = {0};
    struct imu_sample second_window[SAMPLE_COUNT] = {0};
    struct gesture_features first_features;
    struct gesture_features second_features;

    for (uint32_t i = 0U; i < SAMPLE_COUNT; i++)
    {
        first_window[i].sequence = i;
        first_window[i].timestamp_ms = i * SAMPLE_PERIOD_MS;
        first_window[i].accel_z = 1000;

        second_window[i].sequence = i + 10U;
        second_window[i].timestamp_ms =
            (i + 10U) * SAMPLE_PERIOD_MS;
        second_window[i].accel_z = 1000;
    }

    for (uint32_t i = 45U; i < SAMPLE_COUNT; i++)
    {
        first_window[i].gyro_x = 8000;
        second_window[i].gyro_x = 8000;
    }

    int ret = gesture_extract_features(
        first_window,
        SAMPLE_COUNT,
        SAMPLE_PERIOD_MS,
        &first_features
    );
    if (ret != 0)
        return 1;

    ret = gesture_extract_features(
        second_window,
        SAMPLE_COUNT,
        SAMPLE_PERIOD_MS,
        &second_features
    );
    if (ret != 0)
        return 1;

    printf("\nSegmentation boundary test\n");
    printf("First: start=%u end=%u duration=%u ms valid=%d\n",
           first_features.gesture_start_sequence,
           first_features.gesture_end_sequence,
           first_features.gesture_duration_ms,
           first_features.gesture_segment_valid);
    printf("Second: start=%u end=%u duration=%u ms valid=%d\n",
           second_features.gesture_start_sequence,
           second_features.gesture_end_sequence,
           second_features.gesture_duration_ms,
           second_features.gesture_segment_valid);

    return (first_features.gesture_segment_valid &&
            second_features.gesture_segment_valid &&
            first_features.gesture_start_sequence == 45U &&
            first_features.gesture_end_sequence == 49U &&
            second_features.gesture_start_sequence == 55U &&
            second_features.gesture_end_sequence == 59U) ? 0 : 1;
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

    printf("\nTEST 4: NOISE AND PLATEAU\n");

    failures += test_noise_and_plateau();

    printf("\nTEST 5: CLOSE PEAKS\n");

    failures += test_close_peaks();

    printf("\nTEST 6: PEAKS AT WINDOW BOUNDARY\n");

    failures += test_peak_boundaries();

    printf("\nTEST 7: SEGMENT TIMING ACROSS WINDOWS\n");

    failures += test_segment_timing();

    printf("\n========================\n");

    if (failures == 0)
    {
        printf("ALL GESTURE FEATURE TESTS PASSED\n");
        return 0;
    }

    printf("%d TEST(S) FAILED\n", failures);
    return 1;
}
