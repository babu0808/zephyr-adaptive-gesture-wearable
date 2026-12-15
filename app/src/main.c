
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include "gesture_window.h"

#include "simulated_imu.h"
#include "ring_buffer.h"

#include "signal_processing.h"
#include "gesture_features.h"
#include "gesture_classifier.h"
#include "gesture_deduplicator.h"
#include "hmi_manager.h"
#include "hmi_actions.h"

#ifdef CONFIG_GESTURE_SAMPLE_INTERVAL_MS
#define SAMPLE_INTERVAL_MS CONFIG_GESTURE_SAMPLE_INTERVAL_MS
#else
#define SAMPLE_INTERVAL_MS 20
#endif

#define SENSOR_STACK_SIZE 2048
#define PROCESS_STACK_SIZE 2048
#define HMI_STACK_SIZE 2048

#define SENSOR_PRIORITY 5
#define PROCESS_PRIORITY 6
#define HMI_PRIORITY 7

/* Shared ring buffer */
static struct ring_buffer imu_buffer;

/* Gesture processing sliding window */
static struct gesture_window imu_window;
static struct gesture_deduplicator gesture_dedup;

/* Timer notification */
K_SEM_DEFINE(timer_sem, 0, 1);

/* Sample available notification */
K_SEM_DEFINE(sample_available, 0,
             RING_BUFFER_CAPACITY);

/* Thread stacks */
K_THREAD_STACK_DEFINE(sensor_stack, SENSOR_STACK_SIZE);
K_THREAD_STACK_DEFINE(process_stack, PROCESS_STACK_SIZE);
K_THREAD_STACK_DEFINE(hmi_stack, HMI_STACK_SIZE);

static struct k_thread sensor_thread_data;
static struct k_thread process_thread_data;
static struct k_thread hmi_thread_data;

static uint32_t max_window_processing_ms;
static struct hmi_application_state hmi_state;

/* Timer callback */
static void sensor_timer_handler(struct k_timer *timer)
{
    ARG_UNUSED(timer);

    k_sem_give(&timer_sem);
}

K_TIMER_DEFINE(sensor_timer,
               sensor_timer_handler,
               NULL);

/* Producer: Sensor acquisition */
static void sensor_thread(void *arg1,
                          void *arg2,
                          void *arg3)
{
    struct imu_sample sample;

    ARG_UNUSED(arg1);
    ARG_UNUSED(arg2);
    ARG_UNUSED(arg3);

    while (1)
    {
        k_sem_take(&timer_sem, K_FOREVER);

        if (simulated_imu_read(&sample) == 0)
        {
            if (ring_buffer_put(&imu_buffer, &sample) == 0)
            {
                k_sem_give(&sample_available);
            }
        }
    }
}

static const char *gesture_name(enum gesture_type type);

static const char *hmi_gesture_name(enum gesture_type type)
{
    return gesture_name(type);
}

static const char *hmi_action_name(enum hmi_action_type action)
{
    switch (action)
    {
        case HMI_ACTION_TOGGLE:
            return "TOGGLE";
        case HMI_ACTION_INCREASE:
            return "INCREASE";
        case HMI_ACTION_DECREASE:
            return "DECREASE";
        case HMI_ACTION_CONFIRM:
            return "CONFIRM";
        default:
            return "NONE";
    }
}

static void hmi_thread(void *arg1, void *arg2, void *arg3)
{
    struct gesture_event event;

    ARG_UNUSED(arg1);
    ARG_UNUSED(arg2);
    ARG_UNUSED(arg3);

    while (1)
    {
        if (hmi_manager_receive_event(
                &event,
                K_FOREVER) == 0)
        {
            printk("\n[HMI EVENT RECEIVED]\n");
            printk("Gesture: %s\n",
                   hmi_gesture_name(event.type));
            printk("Confidence: %u%%\n", event.confidence);
            printk("Timestamp: %u ms\n", event.timestamp_ms);
            printk("Sequence: %u\n", event.sequence);

            enum hmi_action_type action =
                hmi_action_for_gesture(event.type);
            if (hmi_action_execute(&hmi_state, action) == 0)
            {
                printk("[HMI ACTION] %s\n",
                       hmi_action_name(action));
                printk("[HMI STATE] toggle=%u value=%d confirms=%u\n",
                       hmi_state.toggle_state ? 1U : 0U,
                       (int)hmi_state.value,
                       (unsigned int)hmi_state.confirm_count);
            }
        }
    }
}

static const char *gesture_name(enum gesture_type type)
{
    switch (type)
    {
        case GESTURE_WRIST_FLICK:
            return "WRIST FLICK";

        case GESTURE_CLOCKWISE:
            return "CLOCKWISE";

        case GESTURE_ANTICLOCKWISE:
            return "ANTICLOCKWISE";

        case GESTURE_DOUBLE_MOVEMENT:
            return "DOUBLE MOVEMENT";

        default:
            return "NONE";
    }
}

/* Consumer: Gesture processing */
static void processing_thread(void *arg1,
                              void *arg2,
                              void *arg3)
{
    struct imu_sample sample;

    /* Holds chronological snapshot of 50 samples */
    static struct imu_sample window_data[GESTURE_WINDOW_SIZE];
    uint32_t window_processing_start_ms;

    uint32_t processed_count = 0;

    ARG_UNUSED(arg1);
    ARG_UNUSED(arg2);
    ARG_UNUSED(arg3);

    while (1)
    {
        /* Wait until data is available */
        k_sem_take(&sample_available, K_FOREVER);

        if (ring_buffer_get(&imu_buffer, &sample) == 0)
        {
            processed_count++;

            /* Insert sample into sliding window */
            bool window_updated =
                gesture_window_add_sample(&imu_window, &sample);

            /* A complete or updated window is available */
	if (window_updated)
	{
	    window_processing_start_ms = k_uptime_get_32();
	    if (gesture_window_get_samples(
	            &imu_window, window_data))
	    {
	        struct signal_features signal;
	        struct gesture_features gesture;
	        struct gesture_result result;

	        int ret;

	        /* Stage 1: Signal processing */
	        ret = signal_process_window(
	            window_data,
	            GESTURE_WINDOW_SIZE,
	            &signal
	        );

	        if (ret != 0)
	        {
	            printk("[ERROR] Signal processing failed\n");
	            continue;
	        }

	        /* Stage 2: Gesture feature extraction */
	        ret = gesture_extract_features(
	            window_data,
	            GESTURE_WINDOW_SIZE,
	            SAMPLE_INTERVAL_MS,
	            &gesture
	        );

	        if (ret != 0)
	        {
	            printk("[ERROR] Feature extraction failed\n");
	            continue;
	        }

	        /* Stage 3: Gesture classification */
	        ret = gesture_classify(&gesture, &result);

	        if (ret != 0)
	        {
	            printk("[ERROR] Gesture classification failed\n");
	            continue;
	        }

	        printk("\n[GESTURE WINDOW]\n");
	        printk("Sequence: %u - %u\n",
	               window_data[0].sequence,
	               window_data[GESTURE_WINDOW_SIZE - 1].sequence);

		printk("Peak Gyro: %d mdps\n",
      			 (int)gesture.peak_gyro_magnitude);
	        printk("Active Duration: %u ms\n",
	               gesture.active_duration_ms);

	        printk("Movement Peaks: %u\n",
	               gesture.movement_peak_count);
	        printk("Gesture Segment: %u - %u, %u ms\n",
	               gesture.gesture_start_sequence,
	               gesture.gesture_end_sequence,
	               gesture.gesture_duration_ms);

	        if (result.type != GESTURE_NONE)
	        {
	            printk("\n[GESTURE DETECTED]\n");
	            printk("Type: %s\n",
	                   gesture_name(result.type));

	            printk("Confidence: %u%%\n",
	                   result.confidence);
	        }

	        if (gesture_deduplicator_should_publish(
	                &gesture_dedup,
	                result.type))
	        {
	            struct gesture_event event;

	            event.type = result.type;
	            event.confidence = result.confidence;
	            event.timestamp_ms =
	                gesture.gesture_start_timestamp_ms;
	            event.sequence =
	                gesture.gesture_start_sequence;

	            if (hmi_manager_send_event(&event) == 0)
	            {
	                printk("\n[EVENT] Gesture queued: %s\n",
	                       gesture_name(result.type));
	            }
	            else
	            {
	                printk("\n[ERROR] HMI event queue full\n");
	            }
	        }

	        uint32_t window_processing_ms =
	            k_uptime_get_32() - window_processing_start_ms;
	        if (window_processing_ms > max_window_processing_ms)
	        {
	            max_window_processing_ms = window_processing_ms;
	        }
	    }
	}
            /* Existing processing information */
            if (processed_count % 10U == 0U)
            {
                printk("\n[PROCESSING] Sample: %u\n",
                       sample.sequence);

                printk("ACC: X=%d Y=%d Z=%d mg\n",
                       sample.accel_x,
                       sample.accel_y,
                       sample.accel_z);

                printk("GYR: X=%d Y=%d Z=%d mdps\n",
                       sample.gyro_x,
                       sample.gyro_y,
                       sample.gyro_z);

                printk("Processed: %u | Dropped: %u\n",
                       processed_count,
                       ring_buffer_dropped_count(&imu_buffer));
                printk("Backlog: %u | Max backlog: %u\n",
                       ring_buffer_backlog(&imu_buffer),
                       ring_buffer_max_backlog(&imu_buffer));
                printk("Queue-full events: %u\n",
                       hmi_manager_queue_full_count());
                printk("Max window processing: %u ms\n",
                       max_window_processing_ms);
            }
        }
    }
}

int main(void)
{
    printk("\n");
    printk("================================\n");
    printk(" Adaptive Gesture Wearable\n");
    printk(" Ring Buffer Implementation\n");
    printk("================================\n");

    ring_buffer_init(&imu_buffer);
    gesture_window_init(&imu_window);
    gesture_deduplicator_init(&gesture_dedup);
    hmi_manager_init();
    hmi_actions_init(&hmi_state);

   /* Create sensor producer thread */
    k_thread_create(&sensor_thread_data,
                    sensor_stack,
                    K_THREAD_STACK_SIZEOF(sensor_stack),
                    sensor_thread,
                    NULL, NULL, NULL,
                    SENSOR_PRIORITY,
                    0,
                    K_NO_WAIT);

    /* Create processing consumer thread */
    k_thread_create(&process_thread_data,
                    process_stack,
                    K_THREAD_STACK_SIZEOF(process_stack),
                    processing_thread,
                    NULL, NULL, NULL,
                    PROCESS_PRIORITY,
                    0,
                    K_NO_WAIT);

    k_thread_create(&hmi_thread_data,
                    hmi_stack,
                    K_THREAD_STACK_SIZEOF(hmi_stack),
                    hmi_thread,
                    NULL, NULL, NULL,
                    HMI_PRIORITY,
                    0,
                    K_NO_WAIT);

    size_t sensor_unused;
    size_t process_unused;
    size_t hmi_unused;

    if (k_thread_stack_space_get(&sensor_thread_data,
                                 &sensor_unused) == 0 &&
        k_thread_stack_space_get(&process_thread_data,
                                 &process_unused) == 0 &&
        k_thread_stack_space_get(&hmi_thread_data,
                                 &hmi_unused) == 0)
    {
        printk("[RTOS] Thread stack free bytes: "
               "sensor=%u process=%u hmi=%u\n",
               (unsigned int)sensor_unused,
               (unsigned int)process_unused,
               (unsigned int)hmi_unused);
    }

    /* Start 50 Hz timer */
    k_timer_start(&sensor_timer,
                  K_MSEC(SAMPLE_INTERVAL_MS),
                  K_MSEC(SAMPLE_INTERVAL_MS));

    while (1)
    {
        k_sleep(K_FOREVER);
    }

    return 0;
}
