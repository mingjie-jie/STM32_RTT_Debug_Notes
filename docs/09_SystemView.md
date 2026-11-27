# 09 - SystemView 与 RTT 的关系

## 1. 两者不是同一个工具

| 名称 | 作用 |
|---|---|
| RTT | 目标与主机之间的数据传输通道 |
| RTT Viewer / RTT Assistant | 接收、显示 RTT 通道数据 |
| SystemView | 记录并分析 RTOS 任务、中断和事件时间线 |

可以把 RTT 看作传输管道，SystemView 看作事件记录和分析工具。

## 2. SystemView 可以观察什么

在正确移植和配置追踪接口后，可以分析：
- 任务创建、运行、阻塞和切换；
- 中断进入和退出；
- RTOS API 事件；
- 任务执行时间与系统时序。

## 3. 与 PendSV 上下文切换的联系

Cortex-M FreeRTOS 移植层通常通过 PendSV 完成上下文切换：
1. 保存当前任务上下文；
2. 调用调度器选择下一个任务；
3. 恢复下一个任务上下文；
4. 异常返回后继续执行新任务。

SystemView 通过 RTOS Trace Hook / 适配层记录任务事件，不是简单地由 PC 端直接读取 PendSV 的 R0、R1、R2 来推断全部调度行为。

## 4. 移植注意事项

- 使用与 FreeRTOS 版本匹配的 SEGGER SystemView 适配文件。
- 不要混用不同 FreeRTOS 版本的 Trace Hook 配置。
- 确认时间戳源、CPU 频率和中断追踪配置。
- SystemView 主机端录制接口是否支持当前 ST-Link + PyOCD 组合，需要按具体工具版本确认；能接收普通 RTT 文本不等于能录制 SystemView 事件流。
- SEGGER 官方 SystemView 的探针/连接支持与第三方 RTT Assistant 的普通终端显示能力是两件事。

官方资料：
- https://www.segger.com/products/development-tools/systemview/
- https://github.com/SEGGERMicro/SystemView
