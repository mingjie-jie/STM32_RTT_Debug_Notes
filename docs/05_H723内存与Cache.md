# 05 - STM32H723：RTT 内存位置与 D-Cache

本章结合本次 STM32H723 RTT 排查时的 MAP 文件记录。

## 1. MAP 文件中的地址

| 符号 | 起始地址 | 大小 |
|---|---:|---:|
| `_SEGGER_RTT` | `0x20000030` | `0xA8` |
| `_acUpBuffer` | `0x200000D8` | `0x400` |
| `_acDownBuffer` | `0x200004D8` | `0x10` |

当时 MAP 文件中的 RAM 区域摘要：

| 区域 | 起始地址 | 大小 |
|---|---:|---:|
| DTCMRAM | `0x20000000` | `0x20000`（128 KB） |
| RAM_D1 | `0x24000000` | `0x50000`（320 KB） |
| RAM_D2 | `0x30000000` | `0x8000`（32 KB） |
| RAM_D3 | `0x38000000` | `0x4000`（16 KB） |

这些地址来自本次工程的 MAP 文件。实际工程以当前芯片、链接脚本和新 MAP 文件为准。

## 2. 为什么控制块位置重要

RTT 主机工具必须能通过调试探针读取控制块和缓冲区。自动扫描不一定覆盖全部 RAM 区域。

本案例首先可验证 `_SEGGER_RTT = 0x20000030`。如果调试工具不能访问该 RAM，才考虑把 RTT 专用段放到另一个经实测可访问的 RAM 区域。不要仅凭 DTCM 名称就断言 ST-Link 一定读不到，应用调试器实际读取验证。

## 3. RTT 段定位宏

```c
#define SEGGER_RTT_SECTION        ".rtt_cb"
#define SEGGER_RTT_BUFFER_SECTION ".rtt_buf"
```

- `SEGGER_RTT_SECTION`：控制 RTT Control Block 放在哪个输入段。
- `SEGGER_RTT_BUFFER_SECTION`：控制默认 Up/Down Buffer 放在哪个输入段。

这不是运行时搬迁 API。`SEGGER_RTT_ConfigUpBuffer()` 配置通道缓冲区，不会搬迁 `_SEGGER_RTT`。

建议复制官方 `SEGGER_RTT_Conf.h` 到项目配置目录后修改。

## 4. GNU ld 链接脚本片段

放入 `.ld` 文件的 `SECTIONS` 区域。示例假设内存区域名称确实为 `RAM_D1`：

```ld
.rtt_cb (NOLOAD) :
{
    . = ALIGN(32);
    KEEP(*(.rtt_cb))
    . = ALIGN(32);
} >RAM_D1

.rtt_buf (NOLOAD) :
{
    . = ALIGN(32);
    KEEP(*(.rtt_buf))
    . = ALIGN(32);
} >RAM_D1
```

- `KEEP()` 防止链接器垃圾回收移除 RTT 段。
- `NOLOAD` 不从 Flash 加载初始化数据。
- 因为是 NOLOAD 段，必须在首次 RTT API 前执行 `SEGGER_RTT_Init()`。
- 32 字节对齐是 Cortex-M7 常见 D-Cache line size 的示例，必须与实际 RTT 配置一致。

此片段只负责段定位，不负责 MPU 和 Cache 配置。

## 5. STM32H723 D-Cache

STM32H723 使用 Cortex-M7。若 D-Cache 开启，CPU Cache 与调试探针直接访问的 RAM 之间可能出现一致性问题。

SEGGER 对 Cortex-M Cache 系统的要求包括：
1. RTT 控制块和所有缓冲区起始地址按 Cache line 对齐。
2. 控制块和缓冲区大小按 Cache line 对齐/补齐。
3. 按 RTT 版本设置 `SEGGER_RTT_CPU_CACHE_LINE_SIZE`。
4. 段初始化完成、首次 RTT 使用前，对 RTT 控制块及缓冲区执行适当的 Cache clean + invalidate。
5. CPU 和调试探针必须通过一致的非缓存访问配置/地址映射观察这些数据。

当前 SEGGER RTT 源码在启用 `SEGGER_RTT_CPU_CACHE_LINE_SIZE` 时还要求定义 `SEGGER_RTT_UNCACHED_OFF`。请以正在使用的 RTT 源码版本为准。

对于 Cortex-M7 常见的 32-byte Cache line，如果希望同时使用当前 RTT 源码的自定义 section 宏，可采用手动对齐配置示意：

```c
/* 让 RTT 对象按 32-byte Cache line 对齐 */
#define SEGGER_RTT_ALIGNMENT          (32)
#define SEGGER_RTT_BUFFER_ALIGNMENT   (32)

/* 把控制块和默认缓冲区放入独立段 */
#define SEGGER_RTT_SECTION            ".rtt_cb"
#define SEGGER_RTT_BUFFER_SECTION     ".rtt_buf"

/*
 * 当前 RTT 源码版本中，SEGGER_RTT_CPU_CACHE_LINE_SIZE != 0
 * 会进入专用 Cache-line 对象定义路径；该路径与自定义
 * SEGGER_RTT_SECTION / SEGGER_RTT_BUFFER_SECTION 段放置宏
 * 不能想当然地混用。请以实际版本 SEGGER_RTT.c 为准。
 *
 * 当 Cache line 为 32 bytes 时，可通过 ALIGNMENT /
 * BUFFER_ALIGNMENT 手动对齐；CPU_CACHE_LINE_SIZE 保持默认 0。
 * 如果平台 Cache line 大于 32 bytes，应按 SEGGER 文档要求
 * 使用 SEGGER_RTT_CPU_CACHE_LINE_SIZE，并重新核对段定位方案。
 */
```

`SEGGER_RTT_ALIGNMENT` 和 `SEGGER_RTT_BUFFER_ALIGNMENT` 只负责对象对齐，不会自动配置 MPU。

如果 MPU 将 RTT 专用区域映射为同地址 non-cacheable，默认 `SEGGER_RTT_UNCACHED_OFF` 为 0 的设置才可能适用；如果使用独立 uncached alias，则必须按实际映射设置偏移。不能在 RAM 仍为 cacheable 时仅设置 0 就认为 Cache 问题解决。

此外，链接脚本要把输出段末尾也补齐到 32 字节，避免相邻对象共享 Cache line；本仓库 `.ld.inc` 示例已经做了段尾对齐。

不要直接复制未经验证的 MPU 初始化代码。MPU 区域大小、基地址、属性、优先级和工程已有配置必须一起核对。

## 6. 建议排查顺序

1. 从新 MAP 文件读取 `_SEGGER_RTT` 地址。
2. 用调试器 Memory/读内存功能验证探针能否访问该地址。
3. 检查前 16 字节是否为 `SEGGER RTT`。
4. 检查 `SEGGER_RTT_Init()` 是否在首次输出前执行。
5. 检查 RTT Assistant 芯片型号、SWD 连接和控制块地址。
6. 若 D-Cache 开启，核对 MPU、Cache line 对齐和缓存维护。
7. 如果 DTCM 确实无法被所用探针读取，再迁移 RTT 专用段到已验证可访问的 SRAM。

参考：
- https://kb.segger.com/General_information_about_RTT
- https://github.com/SEGGERMicro/RTT/blob/main/RTT/SEGGER_RTT.c
- https://github.com/SEGGERMicro/RTT/blob/main/RTT/SEGGER_RTT.h
