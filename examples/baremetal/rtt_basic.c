/* RTT bare-metal example snippet. Integrate into an existing HAL project. */

#include "main.h"
#include "SEGGER_RTT.h"

void RTT_BasicExample(void)
{
    static uint32_t count = 0U;

    /* Call once at startup, before any other RTT API. */
    SEGGER_RTT_Init();
    SEGGER_RTT_WriteString(0U, "RTT ready\\r\\n");

    for (;;)
    {
        SEGGER_RTT_printf(
            0U,
            "count=%u tick=%u\\r\\n",
            (unsigned int)count++,
            (unsigned int)HAL_GetTick()
        );

        HAL_Delay(500U);
    }
}
