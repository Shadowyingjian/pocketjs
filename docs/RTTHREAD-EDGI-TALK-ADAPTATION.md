# PocketJS RT-Thread Edgi-Talk 适配记录

## 结论

PocketJS 已在 RT-Thread 5.0.2、PSoC E84 Edgi-Talk M55 LVGL BSP 上完成适配，并在真实开发板上验证：

- PocketJS bundle 可以在 M55 RT-Thread 线程中启动；
- 480×800 RGB565 UI 可以显示到板载 MIPI-DSI LCD；
- ST7102 触摸输入可以驱动 PocketJS UI 交互；
- PocketJS host profile、profile hash 与 bundle 使用同一轮生成结果；
- 当前方案使用同步软件 rasterizer，LCD 刷新路径为 framebuffer 到 BSP LCD flush 函数。

实板最终日志包含：

```text
PocketJS: starting bundle (413992 bytes)
PocketJS: started (rtthread-edgi-talk, ABI 12)
```

并已确认触摸功能正常。

## 适配结构

仓库中的 `edgi-talk-pocketjs/` 是面向其他用户的独立输出，只保留 PocketJS 编译/框架核心、RT-Thread Runtime archive 和 Edgi-Talk 适配；PSP、Vita、3DS、ESP-IDF、Linux、Web、GBA 等平台实现未复制到该目录。独立输出的入口和说明见 `edgi-talk-pocketjs/README.md`。

目标工程为：

```text
RT-Thread-Studio/sdk-bsp-psoc_e84-edgi-talk/
  projects/Edgi_Talk_M55_LVGL/
```

PocketJS 侧文件位于：

- `platforms/rt-thread/SConscript`：RT-Thread 平台组件入口；
- `platforms/rt-thread/edgi-talk/src/edgi_talk_pocket.c`：Edgi-Talk 显示、触摸、bundle source host adapter；
- `platforms/rt-thread/edgi-talk/src/pocket_guest_quickjs.c`：QuickJS guest 和 RT-Thread allocator/random hook；
- `platforms/rt-thread/edgi-talk/src/pocketjs_main.c`：PocketJS 线程和自动启动入口；
- `platforms/rt-thread/edgi-talk/quickjs/`：QuickJS 组件源码；
- `platforms/rt-thread/edgi-talk/libpocket_archive.a`：PocketJS Runtime archive；
- `platforms/rt-thread/edgi-talk/demo/`：Edgi-Talk demo、host config 和 profile 输入；
- `programs/rt-thread/archive/`：Runtime archive 的 Rust 构建成员。

显示和输入链路：

```text
PocketJS/QuickJS
  -> PocketJS runtime
  -> software rasterizer
  -> 480x800 RGB565 framebuffer
  -> lcd_flush_rgb565_area()

ST7102_get_single_touch()
  -> PocketJS input source
  -> UI hit testing / onPress
```

## 适配过程中遇到的问题

### 1. bundle 缺少输入源

早期启动日志为：

```text
PocketJS[0]: boot failed: MissingInput
```

原因是 LVGL BSP 已经初始化并注册了 ST7102 touch，PocketJS adapter 又尝试重复注册设备，导致 `rt_touch register err code: -255`。最终改为复用 BSP 已初始化的 `ST7102_get_single_touch()`，不再重复注册 touch device。

### 2. QuickJS runtime 创建失败

早期日志包括：

```text
guest error=JS_NewRuntime failed
guest error=JS_NewRuntime2 failed
```

QuickJS 组件默认路径依赖 FreeRTOS 风格的运行时初始化和随机源，而目标工程运行在 RT-Thread。解决方式是使用 `JS_NewRuntime3()`，注入 RT-Thread allocator 和随机字节回调，并保留 `pvPortMalloc/vPortFree` 兼容符号。

### 3. 线程栈溢出

交互 demo bundle 变大后，启动求值阶段出现：

```text
thread:pocketjs stack overflow
```

仅增加 `rt_thread_create()` 的动态栈大小不能稳定解决问题，因为栈和 framebuffer、QuickJS allocator 共用 RT-Thread 通用堆。该 BSP 的通用堆位于约 1.4 MiB 的外部 RAM 中，而 PocketJS 还需要 480×800×2 字节 framebuffer 及运行时对象。

最终方案：

- 在 linker 的 `.cy_gpu_buf` 区域放置 512 KiB PocketJS 专用栈；
- 使用 `rt_thread_init()` 绑定该静态栈；
- 保留 RT-Thread 栈哨兵检查；
- 避免 PocketJS 启动栈和运行时 heap 竞争。

### 4. 静态 demo 看起来没有触摸效果

最初的 `main.tsx` 只渲染静态 UI，没有 `onPress` 行为，因此触摸链路虽然存在，画面不会变化。验证 demo 增加了 A/B/C 三个可聚焦卡片、点击计数和最近点击项，最终确认触摸输入正常。

### 5. RTC 警告

实板启动时有：

```text
[W/time] Cannot find a RTC device!
```

Edgi-Talk 当前工程没有 RTC 设备注册。该警告不影响 PocketJS bundle 启动、LCD 显示和触摸输入；如果应用需要墙上时钟或持久化时间，需要另行接入 RTC 驱动。

## 构建和验证

### Git 中的构建快照

为方便快速复原，已提交 `platforms/rt-thread/edgi-talk/artifacts/` 中的 bundle、ELF、HEX 和 MAP 构建产物，以及 `tools/rt-thread/restore-edgi-talk.ps1` 恢复脚本。`.pocket-build` 仍保持忽略，不提交工具链、BSP 中间文件和 SCons 缓存。补充工具链环境 ZIP 不提交 Git，需要按照 `platforms/rt-thread/environment/README.md` 人工拷贝和解压。

```powershell
.\tools\rt-thread\restore-edgi-talk.ps1 -Build
```

脚本固定使用 BSP commit `6cc6f6ff2b78243e5caf7def36fdf4371ecdb6e7`，同步已提交的 PocketJS 适配文件，再执行 Python 2 SCons 构建。

### Bundle

```powershell
$bun='D:\shadowliang\github\pocketjs\.pocket-build\toolchain\bun-npm\node_modules\bun\bin\bun.exe'
& $bun tools/pocket.ts compile `
  --config platforms/rt-thread/edgi-talk/demo/pocket.host.config.ts `
  --target platforms/rt-thread/edgi-talk/pocket.host.json `
  --output platforms/rt-thread/edgi-talk/demo/.pocket-build/rtthread/edgi-talk-demo.pkb
```

当前交互 bundle：413,992 字节。

### RT-Thread firmware

```powershell
cd D:\shadowliang\github\pocketjs\.pocket-build\bsp\sdk-bsp-psoc_e84-edgi-talk\projects\Edgi_Talk_M55_LVGL
$env:RTT_EXEC_PATH='D:\RT-ThreadStudio\platform\env_released\env\tools\gnu_gcc\arm_gcc\mingw\bin'
$env:PYTHONIOENCODING='utf-8'
& 'D:\RT-ThreadStudio\platform\env_released\env\tools\Python27\Scripts\scons.bat' -j4
```

最近一次构建成功，固件信息如下：

| 文件 | 大小 | SHA256 |
| --- | ---: | --- |
| `rt-thread.elf` | 9,021,696 bytes | `BB7B40208A52543FB8AF33A1D292780D1837BF20829C7523A5D501E2A630F894` |
| `rtthread.hex` | 8,967,140 bytes | `B276A0E4BE18B6790B9E39BBF2B12C3DCDF3FB1C11D409A811BCFEAB7FA0195D` |

烧录文件：

```text
D:\shadowliang\github\pocketjs\.pocket-build\bsp\sdk-bsp-psoc_e84-edgi-talk\projects\Edgi_Talk_M55_LVGL\rtthread.hex
```

### 实板验收

- RT-Thread 启动：通过；
- LCD 初始化：通过；
- PocketJS runtime 创建：通过；
- bundle/profile/hash 校验和启动：通过；
- PocketJS UI 显示：通过；
- A/B/C 触摸交互：通过；
- RTC：未提供，只有非致命警告。

## 后续工作

- 如果要提高刷新性能，可把同步 LCD flush 改为 AXIDMAC 或异步提交；
- 如果要运行更大的应用，需继续控制 QuickJS heap、bundle 大小和 framebuffer 占用；
- 如果需要时间 API，应增加 Edgi-Talk RTC 设备适配；
- 量产烧录仍需按 Edgi-Talk BSP 要求同时处理 M33/Secure-M33 启动镜像，不应只依赖 M55 应用镜像。
