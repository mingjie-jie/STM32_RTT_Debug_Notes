# 04 - FreeRTOS 中使用 RTT

## 1. 多任务并发写入

多个任务同时调用 RTT 写入函数时，可能竞争同一个 Up Buffer 的写指针。

RTT 配置中的 `SEGGER_RTT_LOCK()` / `SEGGER_RTT_UNLOCK()` 可用于临界保护；默认配置可能是空宏。因此不能假设所有版本和配置下都天然支持多个任务无锁并发写入。

推荐结构：

```text
Task A ----\
Task B -----+--> FreeRTOS Queue --> Logger Task --> RTT Channel 0
Task C ----/
```

多个任务只投递日志，单一 Logger Task 负责输出。

## 2. 日志消息结构

```c
typedef struct
{
    uint32_t tick;
    uint16_t adc;
    uint16_t event;
} RttLogMessage_t;
```

创建队列：

```c
QueueHandle_t xRttLogQueue;

void RttLog_Init(void)
{
    xRttLogQueue = xQueueCreate(32, sizeof(RttLogMessage_t));
}
```

生产者任务：

```c
void SensorTask(void *argument)
{
    RttLogMessage_t msg;

    for (;;)
    {
        msg.tick  = (uint32_t)xTaskGetTickCount();
        msg.adc   = ReadAdcValue();
        msg.event = 1U;

        // 队列满时不阻塞控制任务
        (void)xQueueSend(xRttLogQueue, &msg, 0U);

        vTaskDelay(pdMS_TO_TICKS(10U));
    }
}
```

Logger Task：

```c
void RttLoggerTask(void *argument)
{
    RttLogMessage_t msg;

    for (;;)
    {
        if (xQueueReceive(xRttLogQueue, &msg, portMAX_DELAY) == pdPASS)
        {
            SEGGER_RTT_printf(
                0U,
                "tick=%u adc=%u event=%u\\r\\n",
                (unsigned int)msg.tick,
                (unsigned int)msg.adc,
                (unsigned int)msg.event
            );
        }
    }
}
```

`ReadAdcValue()` 需要由实际工程实现。

## 3. 临界区配置

如果确实需要多个任务直接写 RTT，可根据 FreeRTOS 端口在 `SEGGER_RTT_Conf.h` 中配置适当锁，例如：

```c
#include "FreeRTOS.h"
#include "task.h"

#define SEGGER_RTT_LOCK()   taskENTER_CRITICAL()
#define SEGGER_RTT_UNLOCK() taskEXIT_CRITICAL()
```

这只是任务上下文示意配置：
- 不要把任务临界区配置直接用于 ISR 调用路径。
- 确认 RTT 版本、FreeRTOS 端口和宏展开方式。
- 不要在临界区中进行可能阻塞的输出。
- 更稳妥的方式通常是单一 Logger Task。

## 4. 不建议在中断中大量打印

ISR 只记录必要事件/数据，使用 FromISR API 投递队列或任务通知，再由任务输出 RTT。不要在高频 ADC、PWM、DMA 或电机控制中断中频繁 `printf()`。

## 5. RTT 不应影响控制闭环

FOC、电机电流环、位置环等高优先级控制路径，不要依赖 RTT 是否成功发送。日志是观测数据，不是控制链路。
