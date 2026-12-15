#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>

#include "hmi_actions.h"

void hmi_actions_init(struct hmi_application_state *state)
{
    if (state == NULL)
    {
        return;
    }

    state->toggle_state = false;
    state->value = 0;
    state->confirm_count = 0U;
}

enum hmi_action_type hmi_action_for_gesture(
    enum gesture_type gesture)
{
    switch (gesture)
    {
        case GESTURE_WRIST_FLICK:
            return HMI_ACTION_TOGGLE;
        case GESTURE_CLOCKWISE:
            return HMI_ACTION_INCREASE;
        case GESTURE_ANTICLOCKWISE:
            return HMI_ACTION_DECREASE;
        case GESTURE_DOUBLE_MOVEMENT:
            return HMI_ACTION_CONFIRM;
        default:
            return HMI_ACTION_NONE;
    }
}

int hmi_action_execute(
    struct hmi_application_state *state,
    enum hmi_action_type action)
{
    if (state == NULL)
    {
        return -EINVAL;
    }

    switch (action)
    {
        case HMI_ACTION_TOGGLE:
            state->toggle_state = !state->toggle_state;
            break;
        case HMI_ACTION_INCREASE:
            state->value++;
            break;
        case HMI_ACTION_DECREASE:
            state->value--;
            break;
        case HMI_ACTION_CONFIRM:
            state->confirm_count++;
            break;
        default:
            return -EINVAL;
    }

    return 0;
}
