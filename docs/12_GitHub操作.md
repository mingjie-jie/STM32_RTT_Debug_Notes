# 12 - 上传 GitHub 与后续更新

## 1. 首次上传

在 GitHub 网页创建空仓库，例如 `STM32_RTT_Debug_Notes`。不要勾选自动生成 README（本地已经有 README）。

解压本项目 ZIP，进入项目目录，在 VSCode 终端执行：

```bash
git init
git add .
git commit -m "docs: add STM32 RTT learning notes"
git branch -M main
git remote add origin https://github.com/<你的用户名>/STM32_RTT_Debug_Notes.git
git push -u origin main
```

将 `<你的用户名>` 替换为自己的 GitHub 用户名。

## 2. 后续修改

```bash
git status
git add .
git commit -m "docs: update RTT notes"
git push
```

## 3. 推荐提交信息

```text
docs: add RTT fundamentals
feat: add STM32H723 RTT section config
docs: explain RTT and UART differences
fix: correct CMake map generation example
docs: add FreeRTOS logger example
```

## 4. 维护习惯

- 每完成一个实践步骤，就更新对应文档。
- 将可复现配置与理论示例明确区分。
- 每次修改链接脚本后保存新的 MAP 关键地址记录。
- 不要把芯片序列号、私有密钥、账号密码或敏感日志提交到公开仓库。
- 不要把 SEGGER 官方源码复制进仓库，除非确认其许可证允许并保留必要版权信息；本项目只提供集成说明和原创示例。
