
#include <stdio.h>
#include <math.h>

#include "signal_processing.h"

#define SAMPLE_COUNT 50

static int run_test(
    const char *test_name,
    struct imu_sample *samples,
    bool expected_active)
{
    struct signal_features features;

    int ret = signal_process_window(
        samples,
        SAMPLE_COUNT,
        &features
    );

    if (ret != 0)
    {
        printf("%s: PROCESSING ERROR\n", test_name);
        return 1;
    }

    printf("\n%s\n", test_name);
    printf("-------------------------\n");

    printf("Average Acceleration: %.2f mg\n",
           features.avg_accel_magnitude);

    printf("Maximum Acceleration: %.2f mg\n",
           features.max_accel_magnitude);

    printf("Average Gyroscope: %.2f mdps\n",
           features.avg_gyro_magnitude);

    printf("Maximum Gyroscope: %.2f mdps\n",
           features.max_gyro_magnitude);

    printf("Maximum Dynamic Acceleration: %.2f mg\n",
           features.max_dynamic_accel);

    printf("Activity: %s\n",
           features.is_active ? "MOVING" : "STATIONARY");

    if (features.is_active == expected_active)
    {
        printf("RESULT: PASS\n");
        return 0;
    }

    printf("RESULT: FAIL\n");
    return 1;
}
static int test_noise_reduction(void)
{
    struct imu_sample samples[SAMPLE_COUNT] = {0};
    struct signal_features features;

    for (uint32_t i = 0; i < SAMPLE_COUNT; i++)
    {
        samples[i].accel_z =
            (i % 2U == 0U) ? 1100 : 900;
    }

    int ret = signal_process_window(
        samples,
        SAMPLE_COUNT,
        &features
    );

    if (ret != 0)
    {
        printf("TEST 4: PROCESSING ERROR\n");
        return 1;
    }

    printf("\nTEST 4: NOISE REDUCTION\n");
    printf("-------------------------\n");

    printf("Raw Acceleration Variance: %.2f\n",
           features.raw_accel_variance);

    printf("Filtered Acceleration Variance: %.2f\n",
           features.filtered_accel_variance);

    if (features.filtered_accel_variance <
        features.raw_accel_variance)
    {
        printf("RESULT: PASS - NOISE REDUCED\n");
        return 0;
    }

    printf("RESULT: FAIL - NOISE NOT REDUCED\n");
    return 1;
}
int main(void)
{
    struct imu_sample samples[SAMPLE_COUNT] = {0};

    int failures = 0;

    /* Test 1: Stationary wrist */
    for (int i = 0; i < SAMPLE_COUNT; i++)
    {
        samples[i].accel_z = 1000;
    }

    failures += run_test(
        "TEST 1: STATIONARY",
        samples,
        false
    );

    /* Test 2: Sudden acceleration */
    for (int i = 0; i < SAMPLE_COUNT; i++)
    {
        samples[i] = (struct imu_sample){0};
        samples[i].accel_z = 1000;
    }

    /* Simulate a sudden acceleration */
    samples[25].accel_x = 500;
    samples[25].accel_z = 1000;

    failures += run_test(
        "TEST 2: SUDDEN ACCELERATION",
        samples,
        true
    );

    /* Test 3: Strong wrist rotation */
    for (int i = 0; i < SAMPLE_COUNT; i++)
    {
        samples[i] = (struct imu_sample){0};
        samples[i].accel_z = 1000;
    }
failures += test_noise_reduction();

    /* Simulate strong rotational movement */
    samples[25].gyro_z = 2000;

    failures += run_test(
        "TEST 3: STRONG ROTATION",
        samples,
        true
    );

    printf("\n=========================\n");

    if (failures == 0)
    {
        printf("ALL TESTS PASSED\n");
        return 0;
    }

    printf("%d TEST(S) FAILED\n", failures);
    return 1;
}
