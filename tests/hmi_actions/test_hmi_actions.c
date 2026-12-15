#include <stdio.h>
#include "hmi_actions.h"

int main(void)
{
    struct hmi_application_state state;
    int failures = 0;

    hmi_actions_init(&state);

    if (hmi_action_for_gesture(GESTURE_WRIST_FLICK) !=
        HMI_ACTION_TOGGLE)
    {
        failures++;
    }

    if (hmi_action_execute(
            &state,
            hmi_action_for_gesture(GESTURE_WRIST_FLICK)) != 0 ||
        !state.toggle_state)
    {
        failures++;
    }

    hmi_action_execute(
        &state,
        hmi_action_for_gesture(GESTURE_CLOCKWISE));
    hmi_action_execute(
        &state,
        hmi_action_for_gesture(GESTURE_CLOCKWISE));
    hmi_action_execute(
        &state,
        hmi_action_for_gesture(GESTURE_ANTICLOCKWISE));

    if (state.value != 1)
    {
        failures++;
    }

    hmi_action_execute(
        &state,
        hmi_action_for_gesture(GESTURE_DOUBLE_MOVEMENT));

    if (state.confirm_count != 1U)
    {
        failures++;
    }

    if (hmi_action_execute(&state, HMI_ACTION_NONE) == 0)
    {
        failures++;
    }

    if (hmi_action_execute(NULL, HMI_ACTION_TOGGLE) == 0)
    {
        failures++;
    }

    if (failures == 0)
    {
        printf("ALL HMI ACTION TESTS PASSED\n");
        return 0;
    }

    printf("%d HMI ACTION TEST(S) FAILED\n", failures);
    return 1;
}
