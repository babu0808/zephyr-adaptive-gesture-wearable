
#include <stdio.h>
#include "gesture_classifier.h"
#include "gesture_config.h"

static int run_test(
    const char *name,
    struct gesture_features features,
    enum gesture_type expected)
{
    struct gesture_result result;

    int ret = gesture_classify(&features, &result);

    if (ret != 0)
    {
        printf("%s: ERROR\n", name);
        return 1;
    }

    printf("%s: ", name);

    if (result.type == expected)
    {
        printf("PASS (type=%d, confidence=%u%%)\n",
               result.type, result.confidence);
        return 0;
    }

    printf("FAIL (expected=%d, actual=%d)\n",
           expected, result.type);

    return 1;
}

int main(void)
{
    int failures = 0;

    struct gesture_features features = {0};

    /* Test 1: Wrist flick */
    features.peak_gyro_magnitude = 12000.0f;
    features.active_duration_ms = 200U;
    features.dominant_axis = GESTURE_AXIS_X;
    features.movement_peak_count = 1U;
    features.gesture_segment_valid = true;

    failures += run_test(
        "WRIST FLICK",
        features,
        GESTURE_WRIST_FLICK
    );

    /* Test 2: Clockwise */
    features = (struct gesture_features){0};
    features.peak_gyro_magnitude = 12000.0f;
    features.active_duration_ms = 600U;
    features.dominant_axis = GESTURE_AXIS_Z;
    features.z_direction = GESTURE_DIRECTION_POSITIVE;
    features.movement_peak_count = 1U;
    features.gesture_segment_valid = true;

    failures += run_test(
        "CLOCKWISE",
        features,
        GESTURE_CLOCKWISE
    );

    /* Test 3: Anticlockwise */
    features.z_direction = GESTURE_DIRECTION_NEGATIVE;

    failures += run_test(
        "ANTICLOCKWISE",
        features,
        GESTURE_ANTICLOCKWISE
    );

    /* Test 4: Double movement */
    features = (struct gesture_features){0};
    features.peak_dynamic_accel = 300.0f;
    features.accel_peak_count = 2U;
    features.gesture_segment_valid = true;
    
    failures += run_test(
        "DOUBLE MOVEMENT",
        features,
        GESTURE_DOUBLE_MOVEMENT
    );

    /* Test 5: No movement */
    features = (struct gesture_features){0};

    failures += run_test(
        "NO GESTURE",
        features,
        GESTURE_NONE
    );

    /* Test 6: Exact gyro threshold is accepted */
    features = (struct gesture_features){0};
    features.peak_gyro_magnitude = GESTURE_MIN_GYRO_PEAK_MDPS;
    features.active_duration_ms = GESTURE_FLICK_MAX_DURATION_MS;
    features.dominant_axis = GESTURE_AXIS_X;
    features.gesture_segment_valid = true;

    failures += run_test(
        "GYRO THRESHOLD BOUNDARY",
        features,
        GESTURE_WRIST_FLICK
    );

    /* Test 7: Ambiguous Z direction is rejected */
    features = (struct gesture_features){0};
    features.peak_gyro_magnitude = 12000.0f;
    features.active_duration_ms = 600U;
    features.dominant_axis = GESTURE_AXIS_Z;
    features.z_direction = GESTURE_DIRECTION_NONE;
    features.gesture_segment_valid = true;

    failures += run_test(
        "AMBIGUOUS Z DIRECTION",
        features,
        GESTURE_NONE
    );

    /* Test 8: Invalid segment is rejected */
    features = (struct gesture_features){0};
    features.peak_gyro_magnitude = 12000.0f;
    features.active_duration_ms = 200U;
    features.dominant_axis = GESTURE_AXIS_X;
    features.gesture_segment_valid = false;

    failures += run_test(
        "INVALID SEGMENT",
        features,
        GESTURE_NONE
    );

    printf("\n========================\n");

    if (failures == 0)
    {
        printf("ALL CLASSIFIER TESTS PASSED\n");
        return 0;
    }

    printf("%d TEST(S) FAILED\n", failures);
    return 1;
}
