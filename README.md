# STM32_RTT_Debug_Notes

STM32 RTT（Real Time Transfer）实时调试技术学习与实践笔记。

**重点环境：STM32H723 / STM32F407、VSCode + CMake + ARM GCC、ST-Link V2、SWD、FreeRTOS。**

本仓库是复习资料和代码片段，不是可直接烧录的完整 STM32 工程。芯片时钟、GPIO、启动文件、FreeRTOS 配置需要按自己的工程补齐。

## 学习路线

1. [RTT 原理](docs/01_RTT原理.md)
2. [调试器与 SWD/JTAG](docs/02_调试器与调试接口.md)
3. [STM32 裸机移植](docs/03_STM32移植.md)
4. [FreeRTOS 使用](docs/04_FreeRTOS使用.md)
5. [H723 内存与 D-Cache](docs/05_H723内存与Cache.md)
6. [ST-Link 与主机工具](docs/06_STLink与主机工具.md)
7. [速度与实时性](docs/07_速度与实时性.md)
8. [RTT 与 UART 选型](docs/08_RTT与UART选型.md)
9. [SystemView](docs/09_SystemView.md)
10. [故障排查](docs/10_故障排查.md)
11. [CMake 与 MAP 文件](docs/11_CMake与MAP文件.md)
12. [GitHub 上传与更新](docs/12_GitHub操作.md)

## 本次学习对应环境

| 项目 | 环境 |
|---|---|
| MCU | STM32H723（RTT 定位案例）、STM32F407（通用示例） |
| IDE | VSCode |
| 构建 | CMake + ARM GNU Toolchain |
| 调试器 | ST-Link V2 |
| 接口 | SWD |
| RTT 主机 | RTT Assistant（第三方工具，使用 PyOCD 后端） |
| RTOS | FreeRTOS |

### ST-Link V2 固件提醒

PyOCD 当前文档列出 STLinkV2 / STLinkV3 支持，并要求 ST-Link V2 固件至少达到 **V2J24**。USB 能枚举到探针，不代表目标内存访问一定正常；还要检查固件、目标型号、SWD 连接和 RAM 访问。

## 核心结构

```text
STM32 应用
    |
    | SEGGER_RTT_Write / SEGGER_RTT_printf
    v
RTT Control Block + Up/Down Ring Buffer（RAM）
    ^
    | 调试探针通过 SWD/JTAG 访问目标内存
    |
ST-Link / J-Link
    |
RTT Assistant / OpenOCD / J-Link RTT Viewer 等主机工具
```

- Up Buffer：Target -> Host。
- Down Buffer：Host -> Target。
- RTT 不使用 UART TX/RX，也不需要 SWO 引脚。
- RTT 不是零开销：目标端仍然执行函数、复制数据、更新指针；主机端也有轮询和传输延迟。

## 重要结论

1. RTT 控制块位置由编译期段配置和链接脚本决定；`SEGGER_RTT_ConfigUpBuffer()` 配置的是通道缓冲区，不会搬迁 `_SEGGER_RTT`。
2. GCC 下可用 `SEGGER_RTT_SECTION`、`SEGGER_RTT_BUFFER_SECTION` 将控制块和默认缓冲区放入指定段。
3. STM32H723 的 D-Cache 必须认真处理。只把 RTT 移到 AXI SRAM 并不会自动解决 Cache 一致性。
4. FreeRTOS 多任务同时写 RTT 时要考虑互斥。推荐单一 Logger Task 统一输出。
5. RTT 适合调试观测，不应成为硬实时控制闭环的一部分。
6. ST-Link V2 的理论 SWD 速率不是 RTT 实际吞吐量；实际值要测。

## 官方资料

- [SEGGER RTT GitHub](https://github.com/SEGGERMicro/RTT)
- [SEGGER RTT Knowledge Base](https://kb.segger.com/RTT)
- [SEGGER RTT General Information](https://kb.segger.com/General_information_about_RTT)
- [OpenOCD RTT 命令](https://openocd.org/doc-release/html/General-Commands.html)
- [PyOCD Debug Probes](https://pyocd.io/docs/debug_probes.html)

本仓库不打包 SEGGER RTT 官方源码。请从官方仓库获取并遵守其 LICENSE。建议作为 Git submodule 或单独依赖管理。
