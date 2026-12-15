#include <stdio.h>
#include "gesture_deduplicator.h"

int main(void)
{
    struct gesture_deduplicator dedup;
    int failures = 0;

    gesture_deduplicator_init(&dedup);

    if (!gesture_deduplicator_should_publish(
            &dedup,
            GESTURE_WRIST_FLICK))
    {
        printf("First gesture should publish: FAIL\n");
        failures++;
    }

    if (gesture_deduplicator_should_publish(
            &dedup,
            GESTURE_WRIST_FLICK))
    {
        printf("Repeated active gesture should be suppressed: FAIL\n");
        failures++;
    }

    if (gesture_deduplicator_should_publish(
            &dedup,
            GESTURE_NONE))
    {
        printf("First inactive window should not publish: FAIL\n");
        failures++;
    }

    if (gesture_deduplicator_should_publish(
            &dedup,
            GESTURE_NONE))
    {
        printf("Second inactive window should not publish: FAIL\n");
        failures++;
    }

    if (!gesture_deduplicator_should_publish(
            &dedup,
            GESTURE_WRIST_FLICK))
    {
        printf("Gesture after two inactive windows: FAIL\n");
        failures++;
    }

    if (gesture_deduplicator_should_publish(NULL,
                                            GESTURE_WRIST_FLICK))
    {
        printf("NULL deduplicator should reject: FAIL\n");
        failures++;
    }

    if (failures == 0)
    {
        printf("ALL DEDUPLICATION TESTS PASSED\n");
        return 0;
    }

    printf("%d DEDUPLICATION TEST(S) FAILED\n", failures);
    return 1;
}
