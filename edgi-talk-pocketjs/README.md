# PocketJS Edgi-Talk 独立工程

这是 PocketJS 的 PSoC E84 Edgi-Talk M55 RT-Thread 专用输出，保留 PocketJS 的 UI 框架、Solid/TSX 编译器、bundle 生成器、Runtime archive 和 QuickJS guest；不包含 PSP、Vita、3DS、ESP-IDF、Linux、Web、GBA 等其他平台实现。

## 快速开始

要求：Bun、Rust 1.93+、RT-Thread Studio Python 2/SCons，以及 Edgi-Talk BSP。

在本目录执行：

```powershell
bun install --frozen-lockfile
bun tools/edgi-talk.ts
```

BSP 恢复、源码同步和固件构建：

```powershell
.\tools\rt-thread\restore-edgi-talk.ps1 -Build
```

脚本会从固定的 BSP commit 获取 `sdk-bsp-psoc_e84-edgi-talk`，把 `platforms/rt-thread/edgi-talk` 同步到 `Edgi_Talk_M55_LVGL/applications/pocketjs`，并使用 `programs/rt-thread/archive` 的 Rust archive。

## 目录

```text
contracts/                  PocketJS ABI、profile、bundle contracts
framework/                  PocketJS UI framework 和 TSX/Solid compiler
microts/                    MicroTS compiler/runtime 支持
engine/                     Runtime、core、package、render、raster、drivers
programs/sdk/               PocketJS SDK archive
programs/rt-thread/         RT-Thread Runtime archive crate
platforms/rt-thread/        Edgi-Talk host adapter、QuickJS、demo
tools/edgi-talk.ts          独立 bundle 编译入口
tools/rt-thread/            BSP 恢复和构建脚本
```

其他平台的实现没有复制到该目录。原始完整仓库仍保留在上一级仓库中，独立输出目录用于快速交付和后续 Edgi-Talk 开发。
