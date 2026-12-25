# RT-Thread host adapters

This directory contains the RT-Thread side of the PocketJS C ABI. It is a
host adapter, not a second UI runtime: `pocket-runtime`, `pocketjs-core`, the
QuickJS guest and the software rasterizer remain the shared PocketJS pieces.

The first board target is the PSoC E84 Edgi-Talk M55 application core. Its
board-specific adapter is in `edgi-talk/` and is designed to be copied into an
RT-Thread Studio project as an application component.

The initial path is deliberately synchronous:

```text
QuickJS frame -> pocket-raster -> RGB565 framebuffer -> lcd_flush_rgb565_area
```

It uses the board's existing LCD and ST7102 touch functions. AXIDMAC and
asynchronous display submission are left to a later performance pass.

## Required inputs

The RT-Thread project must provide:

- the generated headers in `contracts/generated/`;
- a PocketJS SDK archive built with `software-renderer`;
- the PocketJS QuickJS guest component;
- a compiled `.pkb` bundle and the matching exported host profile;
- the Edgi-Talk M55 BSP's LCD and ST7102 touch drivers.

The adapter does not own the M33/Secure-M33 boot chain. Flash those images in
the order required by the BSP, then run this component on the M55 application
core.

