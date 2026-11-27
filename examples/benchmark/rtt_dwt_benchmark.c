/*
 * Measure target-side RTT call cost with DWT CYCCNT.
 * This does NOT measure PC-side end-to-end latency.
 */

#include "core_cm7.h"
#include "SEGGER_RTT.h"
#include <stdint.h>

void DWT_CycleCounter_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0U;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

uint32_t RTT_MeasureWriteCycles(const void *data, uint32_t length)
{
    uint32_t start = DWT->CYCCNT;
    (void)SEGGER_RTT_Write(0U, data, length);
    uint32_t end = DWT->CYCCNT;
    return (uint32_t)(end - start);
}

/* Measure several payload sizes and check return values / dropped data. */
