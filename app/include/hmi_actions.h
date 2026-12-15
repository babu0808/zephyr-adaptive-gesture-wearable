#ifndef HMI_ACTIONS_H
#define HMI_ACTIONS_H

#include <stdbool.h>
#include <stdint.h>
#include "gesture_event.h"

enum hmi_action_type
{
    HMI_ACTION_NONE,
    HMI_ACTION_TOGGLE,
    HMI_ACTION_INCREASE,
    HMI_ACTION_DECREASE,
    HMI_ACTION_CONFIRM
};

struct hmi_application_state
{
    bool toggle_state;
    int32_t value;
    uint32_t confirm_count;
};

void hmi_actions_init(struct hmi_application_state *state);

enum hmi_action_type hmi_action_for_gesture(
    enum gesture_type gesture);

int hmi_action_execute(
    struct hmi_application_state *state,
    enum hmi_action_type action);

#endif
