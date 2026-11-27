/*
 * FreeRTOS RTT logger task example.
 * Create xRttLogQueue before starting the scheduler.
 * Only this task writes RTT Channel 0.
 */

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "SEGGER_RTT.h"

typedef struct
{
    uint32_t tick;
    uint16_t adc;
    uint16_t event;
} RttLogMessage_t;

extern QueueHandle_t xRttLogQueue;

void RttLoggerTask(void *argument)
{
    RttLogMessage_t message;
    (void)argument;

    for (;;)
    {
        if (xQueueReceive(xRttLogQueue, &message, portMAX_DELAY) == pdPASS)
        {
            SEGGER_RTT_printf(
                0U,
                "tick=%u adc=%u event=%u\\r\\n",
                (unsigned int)message.tick,
                (unsigned int)message.adc,
                (unsigned int)message.event
            );
        }
    }
}

/*
 * Producer-side example:
 * RttLogMessage_t msg = {
 *     .tick = (uint32_t)xTaskGetTickCount(),
 *     .adc = adc_value,
 *     .event = 1U
 * };
 * (void)xQueueSend(xRttLogQueue, &msg, 0U);
 *
 * If queue is full, count dropped messages instead of blocking
 * a high-priority control task.
 */
