#ifndef HMI_MANAGER_H
#define HMI_MANAGER_H

#include <zephyr/kernel.h>
#include "gesture_event.h"

#ifdef CONFIG_GESTURE_HMI_QUEUE_SIZE
#define HMI_EVENT_QUEUE_SIZE CONFIG_GESTURE_HMI_QUEUE_SIZE
#else
#define HMI_EVENT_QUEUE_SIZE 8
#endif

int hmi_manager_init(void);

int hmi_manager_send_event(
    const struct gesture_event *event
);

int hmi_manager_receive_event(
    struct gesture_event *event,
    k_timeout_t timeout
);

uint32_t hmi_manager_queue_full_count(void);

#endif
