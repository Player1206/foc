# CanFestival

Source:

```text
00_iRDT-Driver/CANopen资料/CANopen代码与文档-非常重要/CANopen/
Mongo-canfestival-3-asc-1a25f5151a8d
```

Imported components:

- Generic CanFestival headers and `src/` protocol stack.
- Cortex-M4 platform headers from `include/cm4`.
- Project-specific `include/platform/config.h`.

The protocol stack is LGPL. See `LICENCE`, `COPYING`, and `README.md`.

`src/symbols.c` is intentionally not built because it targets the Linux kernel
symbol export mechanism rather than a bare-metal STM32 application.

Initial project policy:

- CANopen LSS is disabled.
- One SDO transfer at a time.
- Maximum SDO transfer length is 64 bytes.
- The STM32 FDCAN and timer port must be implemented outside this directory.
