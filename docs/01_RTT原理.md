# 01 - RTT 工作原理

## 1. RTT 是什么

SEGGER RTT（Real Time Transfer）是一种嵌入式目标与主机之间的交互式输入/输出技术。目标端在 RAM 中维护 RTT Control Block 和环形缓冲区；主机端通过调试探针访问目标 RAM，从而读取或写入数据。

RTT 的重点不是 UART 外设，而是 **目标 RAM + 调试访问**。

## 2. RTT 数据结构

```text
                       Host PC
                          ^
                          | 调试探针内存访问
                          |
                  RTT Control Block
                  +------------------+
                  | ID = "SEGGER RTT"|
                  | Up channel desc  |
                  | Down channel desc|
                  +------------------+
                    |              |
                Up Buffer      Down Buffer
                Target -> Host Host -> Target
```

### Up Buffer

数据方向 MCU -> PC：
- Target 写入数据，更新 `WrOff`。
- Host 读取数据，更新 `RdOff`。

### Down Buffer

数据方向 PC -> MCU：
- Host 写入数据，更新 `WrOff`。
- Target 读取数据，更新 `RdOff`。

双方分别维护不同的指针，降低读写竞争。

## 3. 环形缓冲区

- 写指针到达末尾后回到开头。
- 读指针到达末尾后回到开头。
- 通常保留一个空字节区分“满”和“空”。
- 缓冲区实际可用容量小于数组声明大小。

## 4. 三种缓冲区满处理模式

| 模式 | 行为 | 代价 |
|---|---|---|
| `SEGGER_RTT_MODE_BLOCK_IF_FIFO_FULL` | 空间不足时等待 | 不易丢数据，但可能阻塞任务 |
| `SEGGER_RTT_MODE_NO_BLOCK_SKIP` | 整次写入放弃 | 不等待，但整条消息可能丢失 |
| `SEGGER_RTT_MODE_NO_BLOCK_TRIM` | 写入能容纳的部分 | 不等待，但消息可能截断 |

实时日志一般采用非阻塞模式，并统计丢日志情况。不要让高优先级控制任务无限等待日志空间。

## 5. RTT、SWO、UART

| 技术 | 数据通道 |
|---|---|
| RTT | 调试探针访问目标 RAM |
| SWO/ITM | Cortex-M Trace 输出通道 |
| UART | MCU 串口外设 TX/RX |

RTT 不需要额外 UART 引脚，也不需要 SWO 引脚；但要求目标内存可由所用调试探针/主机软件访问。

## 6. RTT 不是零开销

目标端仍会执行函数调用、格式化、数据复制、指针更新和锁保护；主机端还有轮询、USB 传输和 UI 刷新。因此目标端写入很快，不代表 PC 显示延迟固定且为零。

参考：
- https://kb.segger.com/General_information_about_RTT
- https://github.com/SEGGERMicro/RTT
