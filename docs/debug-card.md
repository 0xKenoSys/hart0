# RP2350 Bare-Metal Debug Card (RISC-V)

## 1. 标准烧录与重跑四步
每次在编辑器改完代码，确认保存（`Cmd + S`）后在终端执行 `make`，随后在 GDB 中执行：

```gdb
target extended-remote :3333
monitor reset halt
load
continue
```

收工离开前先敲 detach 再敲 quit，避免板子停在断点上。
