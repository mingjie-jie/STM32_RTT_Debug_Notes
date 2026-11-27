# 11 - VSCode + CMake 生成 MAP 文件

## 1. MAP 文件用途

MAP 文件记录链接结果，包括段地址和大小、全局符号地址、RAM/Flash 使用情况以及 RTT 控制块 `_SEGGER_RTT` 地址。

RTT 控制块地址必须从当前构建的 MAP 文件读取，不能长期沿用旧地址。

## 2. 正确添加 target_link_options

`target_link_options()` 第一个参数必须是已经通过 `add_executable()` 创建的真实 CMake target 名称。

例如：

```cmake
add_executable(H723_RTT_TEXT
    ${SOURCES}
)

target_link_options(H723_RTT_TEXT PRIVATE
    "-Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/H723_RTT_TEXT.map"
    "-Wl,--cref"
)
```

如果工程是 `add_executable(firmware.elf ...)`，target 参数就必须使用 `firmware.elf`。不要只根据生成的 ELF 文件名猜测 CMake target 名称。

## 3. invalid arguments 常见原因

- `${CMAKE_PROJECT_NAME}.elf` 并不是实际 target；
- 变量展开为空；
- `target_link_options()` 放在 `add_executable()` 之前；
- CMake 版本过旧（该命令要求 CMake 3.13 或更高）；
- 参数括号或变量拼写错误。

## 4. 操作步骤

1. 在 `CMakeLists.txt` 找到 `add_executable(...)`。
2. 确认第一个参数，即 target 名称。
3. 在该目标创建之后添加 `target_link_options(...)`。
4. 清理并重新配置/构建。
5. 在构建目录查找 `.map`。
6. 搜索 `_SEGGER_RTT`。

## 5. MAP 文件示例

```text
.bss._SEGGER_RTT
    0x20000030    0xa8
    _SEGGER_RTT
```

表示控制块地址为 `0x20000030`，大小为 `0xA8` 字节。这只是本次 H723 案例的旧构建结果，重新链接后地址可能变化。

## 6. 如果 target 确实叫 PROJECT_NAME

```cmake
add_executable(${PROJECT_NAME} ${SOURCES})

target_link_options(${PROJECT_NAME} PRIVATE
    "-Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.map"
    "-Wl,--cref"
)
```

不要把 `CMAKE_PROJECT_NAME` 自动当作 target 名称。项目名和 target 名可以不同。
