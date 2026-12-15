
#include <zephyr/kernel.h>
#include <errno.h>

#include "hmi_manager.h"

static uint32_t hmi_queue_full_count;

/* Static message queue storage */
K_MSGQ_DEFINE(
    hmi_event_queue,
    sizeof(struct gesture_event),
    HMI_EVENT_QUEUE_SIZE,
    4
);

/* Initialize HMI manager */
int hmi_manager_init(void)
{
    k_msgq_purge(&hmi_event_queue);
    hmi_queue_full_count = 0U;

    return 0;
}

/* Send gesture event to HMI queue */
int hmi_manager_send_event(
    const struct gesture_event *event)
{
    if (event == NULL)
    {
        return -EINVAL;
    }

    int ret = k_msgq_put(
        &hmi_event_queue,
        event,
        K_NO_WAIT
    );

    if (ret != 0)
    {
        hmi_queue_full_count++;
        return -ENOMSG;
    }

    return 0;
}

/* Receive gesture event from HMI queue */
int hmi_manager_receive_event(
    struct gesture_event *event,
    k_timeout_t timeout)
{
    if (event == NULL)
    {
        return -EINVAL;
    }

    return k_msgq_get(
        &hmi_event_queue,
        event,
        timeout
    );
}

uint32_t hmi_manager_queue_full_count(void)
{
    return hmi_queue_full_count;
}
