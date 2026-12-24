# Edgi-Talk 构建产物

本目录保存一次已在真实 Edgi-Talk M55 开发板验证通过的构建快照。构建输入和输出均已固定，方便离线复核或烧录已验证固件。

| 文件 | 用途 | SHA256 |
| --- | --- | --- |
| `edgi-talk-demo.pkb` | PocketJS bundle，嵌入 M55 固件 | `D412263025AF544521456066ADC855693754719EB0464E7261825935CAA0703B` |
| `rt-thread.elf` | 调试/符号文件 | `BB7B40208A52543FB8AF33A1D292780D1837BF20829C7523A5D501E2A630F894` |
| `rtthread.hex` | 烧录文件 | `B276A0E4BE18B6790B9E39BBF2B12C3DCDF3FB1C11D409A811BCFEAB7FA0195D` |
| `rtthread.map` | 链接布局和符号排查 | `2C4AEC22D6C7054858908FF6FE013BC447217A6B59418ED1B729FF9A1EFD5942` |

烧录时优先使用 `rtthread.hex`。该固件已在真实板上确认 PocketJS UI 显示和 A/B/C 触摸交互正常。

## 恢复和重新构建

在仓库根目录执行：

```powershell
.\tools\rt-thread\restore-edgi-talk.ps1 -Build
```

脚本会：

1. 获取 `sdk-bsp-psoc_e84-edgi-talk`；
2. checkout 到 `6cc6f6ff2b78243e5caf7def36fdf4371ecdb6e7`；
3. 把仓库中的 RT-Thread adapter、QuickJS 组件和 runtime archive 同步到 BSP application 目录；
4. 使用 Git 中的 `.pkb` bundle；
5. 调用 RT-Thread Studio Python 2 SCons 构建。

脚本默认使用：

```text
D:\RT-ThreadStudio\platform\env_released\env\tools\gnu_gcc\arm_gcc\mingw\bin
D:\RT-ThreadStudio\platform\env_released\env\tools\Python27\Scripts\scons.bat
```

如果工具链安装位置不同，修改脚本中的 `$gcc` 和 `$scons`，或在命令行设置对应环境变量后执行构建步骤。
