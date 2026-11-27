# 06 - ST-Link V2 + PyOCD / OpenOCD / RTT Assistant

## 1. 工具链关系

```text
STM32 + RTT firmware
       |
       | SWD
       v
ST-Link V2
       |
       v
PyOCD / OpenOCD
       |
       v
RTT Assistant / TCP terminal
```

RTT Assistant 是第三方桌面工具，不是 SEGGER 官方 RTT Viewer。本次讨论的 RTT Assistant 诊断日志显示它使用 PyOCD 后端，因此要分别确认 PyOCD 能否连接目标、能否读取 RTT 控制块。

## 2. PyOCD 对 ST-Link 的支持

PyOCD 官方文档列出 `stlink` 插件，支持 STLinkV2 和 STLinkV3。文档给出的 ST-Link V2 最低固件版本为 V2J24。建议检查固件版本；升级前确认探针确实是 ST 官方硬件还是兼容克隆版，并按实际硬件选择升级方式。

参考：https://pyocd.io/docs/debug_probes.html

## 3. 连接前检查

- 退出 Keil、STM32CubeProgrammer、其他 OpenOCD/PyOCD 会话，避免多个程序同时占用 ST-Link。
- 确认目标板供电和共地。
- 确认 SWDIO、SWCLK、GND、VTref；推荐连接 NRST。
- 目标型号选择实际芯片，例如 STM32H723xx，不要误选 `mps2_an521` 或通用 `cortex_m`。
- 先用较低 SWD 速度确认连接稳定，再逐步提高。
- 确认 ST-Link 固件版本满足 PyOCD 要求。

## 4. PyOCD 命令行检查

安装：

```powershell
python -m pip install -U pyocd
```

查看探针：

```powershell
pyocd list
```

查看支持目标：

```powershell
pyocd list --targets
```

如果目标没有自动识别，需要手动指定目标类型。参考：
https://pyocd.io/docs/target_support.html

## 5. RTT Assistant 配置建议

以本次 STM32H723 案例为例：
- Probe：选择 PyOCD 枚举出的 STM32 STLink。
- Target：选择准确的 STM32H723 目标类型。
- Interface：SWD。
- SWD Speed：先用较低速度（例如 400 kHz 或 1 MHz）验证，稳定后再提高。
- RTT Control Block：从 MAP 文件读取 `_SEGGER_RTT` 地址，尝试手动指定。
- 连接前确认固件已经运行到 `SEGGER_RTT_Init()`。
- 若自动检测失败，不要直接判断 RTT 没初始化；可能是扫描范围不包含控制块所在 RAM。

## 6. OpenOCD 作为另一种主机方案

OpenOCD 官方提供 RTT 命令：
- `rtt setup address size ID`
- `rtt start`
- `rtt stop`
- `rtt polling_interval`
- `rtt channels`
- `rtt server start port channel`

示例（目标配置文件名按本机 OpenOCD scripts 实际文件确认）：

```tcl
source [find interface/stlink.cfg]
transport select dapdirect_swd
adapter speed 1000

# STM32H7 的 target cfg 名称按安装版本确认
source [find target/stm32h7x.cfg]

init
reset run
sleep 500

# 从给定 RAM 起始地址向后搜索指定长度
rtt setup 0x24000000 0x10000 "SEGGER RTT"
rtt start
rtt server start 9090 0
```

注意：
- `rtt setup address size ID` 中 address 是搜索起始地址，size 是搜索长度。
- 如果控制块实际位于其他地址，调整搜索范围。
- OpenOCD RTT server 将通道暴露为 TCP 服务；终端连接本机对应端口即可。
- 不要同时用 RTT Assistant、OpenOCD TCP 客户端等多个主机程序抢读同一 RTT 通道，可能造成数据被不同客户端分流。
- OpenOCD 文档说明其 RTT 实现对 channel buffer flags 的处理存在限制，不能假设目标端设置的所有缓冲区满处理策略都能由主机端完全遵守。

参考：https://openocd.org/doc-release/html/General-Commands.html
