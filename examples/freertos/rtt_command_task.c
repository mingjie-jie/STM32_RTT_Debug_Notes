/* Non-blocking RTT input example. Run in a low-priority task, not an ISR. */

#include "FreeRTOS.h"
#include "task.h"
#include "SEGGER_RTT.h"

extern void UserLed_Toggle(void);

void RttCommandTask(void *argument)
{
    int key;
    (void)argument;

    for (;;)
    {
        key = SEGGER_RTT_GetKey();

        if (key == '1')
        {
            UserLed_Toggle();
            SEGGER_RTT_WriteString(0U, "LED toggled\\r\\n");
        }

        vTaskDelay(pdMS_TO_TICKS(10U));
    }
}
