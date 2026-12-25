# Edgi-Talk 补充构建环境

补充构建环境不提交到 Git。需要复原完整本地构建环境时，请人工把之前生成的 ZIP 文件拷贝到仓库外或本目录后解压：

```text
pocket-build-supplemental.zip
```

ZIP 来源目录：

```text
.pocket-build/cargo-home
.pocket-build/quickjs-ng
.pocket-build/rust-cache
.pocket-build/rust-gnu
.pocket-build/rust-home
.pocket-build/rust-manual
.pocket-build/toolchain
.pocket-build/validation
```

已生成 ZIP 的校验信息：

- 大小：`1,198,053,286` bytes
- SHA256：`2A870E33B26AB36F41745C9ACDF1BD823BCFC129DC9C0AE8A154B9BA65F870F0`
- 文件数：2,179

解压后目录结构应为：

```text
.pocket-build/
  cargo-home/
  quickjs-ng/
  rust-cache/
  rust-gnu/
  rust-home/
  rust-manual/
  toolchain/
  validation/
```

BSP 不需要从 ZIP 恢复。使用仓库中的
`tools/rt-thread/restore-edgi-talk.ps1` 获取固定 BSP commit 并同步 PocketJS 适配文件：

```powershell
.\tools\rt-thread\restore-edgi-talk.ps1 -Build
```
