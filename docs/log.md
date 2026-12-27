# hart0 Engineering Log

<!-- 每次收工复制这四行，两分钟填完即可：
## YYYY-MM-DD — 一句话标题
- **变更**：改了哪些文件 / 模块
- **验证**：实测现象、烧录体积或 GDB 关键读数
- **排障**：踩到的坑与修复方式（没踩坑就删掉这行）
-->

## 2026-12-27 — Stage 1.1: 12MHz XOSC 外部晶振起振与 GDB 实测

### 完成事项
- **参考库与构建配置**：浅克隆官方 `pico-sdk` 至本地 `refs/pico-sdk`（已加入 `.gitignore`）作为寄存器与初始化流程对照库；在 `Makefile` 中补充 `HEADERS := $(wildcard include/*.h)` 头文件依赖。
- **硬件原理核对**：查阅《Hardware design with RP2350》第 4 章晶振电路（`ABM8-272-T3` 12MHz 晶体，两颗 `15 pF` 负载电容串联得 `7.5 pF` 叠加约 `3 pF` PCB 寄生电容凑足 `10.5 pF`；`3.3V` `IOVDD` 下串联 `1 kΩ` 限流电阻 `R2` 防止晶体过驱损坏）。
- **XOSC 裸机初始化**：
  - 在 `include/rp2350.h` 新增 `XOSC` 模块定义（`XOSC_BASE = 0x40048000u`、`CTRL` / `STATUS` / `STARTUP` 寄存器及位掩码）。
  - 在 `kernel/main.c` 实现 `xosc_init()`：配置 1–15MHz 频率档位（`0xaa0`）-> 设定约 1ms 预热延时（`STARTUP = 47`，即 `47 * 256 = 12032` 周期）-> 写入使能密码（`0xfab << 12`）-> 轮询等待 `XOSC_STATUS.STABLE`（Bit 31）置位。
- **新增文档**：沉淀裸机 GDB 排障流程至 `docs/debug-card.md`。

### 踩坑与排障记录
1. **基地址串门导致死循环**：首次烧录后绿灯不闪，GDB `frame` 定位停在 `xosc_init()` 的 `while` 等待循环；执行 `x/4wx 0x40048004` 发现 `XOSC_STARTUP` 仍为复位默认值 `0x000000c3`，查出 `rp2350.h` 复制宏定义时误将 `XOSC_BASE` 写成 `SIO_BASE`。修正基地址后正常起振。
2. **Makefile 缩进问题**：修复规则命令行误用空格代替 `Tab` 导致的 `Nothing to be done for 'all'`。

### 硬件验证证据
- 烧录运行后板载 GPIO25 LED 恢复正常闪烁（证明顺利通过 `XOSC_STATUS_STABLE` 轮询）。
- GDB 停机读取 `x/wx 0x40048004`，返回 `0x81001000`：
  - Bit 31 (`STABLE`) = `1`（晶振波形稳定）
  - Bit 12 (`ENABLED`) = `1`（晶振已启用）
  - Bit 24 (`BADWRITE`) = `1`（首步单独写入 `0xaa0` 时高 12 位使能密码段为 `0x000` 触发记录，属预期硬件行为）

### 下一步计划
- Stage 1.2：配置 `CLOCKS` 模块，将系统参考时钟（`clk_ref` / `clk_sys`）及外设时钟（`clk_peri`）切换至稳定的 `XOSC` 时钟源，为 `UART0` 波特率分频做准备。

## 2026-12-26 — 硬件寄存器头文件抽离与 OpenOCD 调试目标封装
- 变更：
  - 新增 `include/rp2350.h`：抽离 `REG32`、`RESETS`、`IO_BANK0`、`PADS_BANK0`、`SIO` 基地址与单比特原子掩码，将引脚控制封装为参数宏 `IO_BANK0_GPIO_CTRL(n)` 与 `PADS_BANK0_GPIO(n)`。
  - 重构 `kernel/main.c`：移除硬编码寄存器宏，仅保留板级 `LED_PIN`（GPIO25）与闪烁逻辑。
  - 更新 `Makefile`：`CFLAGS` 增加 `-Iinclude`；新增 `ocd` 伪目标，封装树莓派分支 OpenOCD（`rp2350-riscv.cfg`）启动命令。
- 验证：`-O0` 下 `.text` 段与 `load size` 为 272 Bytes（`0x110`，局部掩码变量入栈增加 16 Bytes）；`objdump` 反汇编核对参数宏折叠地址（`0x400280cc`、`0x40038068`）与重构前完全一致，烧录后板载 LED 独立闪烁正常。
- 排障：
  - 修正手敲宏定义时的八进制字面量（`09`）与类型名拼写问题。
  - GDB 中按 `Ctrl+C` 后直接 `quit` 会使 Hazard3 核心停留在 Halt 状态导致 LED 停闪；确认退出前执行 `detach`（或重新上电冷启动）可保持 Flash XIP 独立运行。

## 2026-12-24 — Makefile 构建封装与裸机寄存器点亮 GPIO25（Stage 0 闭环）
- **变更**：
    - 新增 `Makefile`，封装 `all`、`dump`、`clean` 目标。
    - 改写 `kernel/main.c`，不依赖任何 SDK 头文件，直接操作 `RESETS`（`0x40020000`）、`IO_BANK0`（`0x40028000`）、`PADS_BANK0`（`0x40038000`）与 `SIO`（`0xd0000000`）寄存器翻转 `GPIO25`。
- **验证**：`load size` 为 256 Bytes；`monitor reset halt` 复位运行后，板载绿色 LED 按延时循环正常闪烁。
- **排障**：
    - `Makefile` 变量名误写为 `LDFLGS` 导致 `-T link.ld` 未传入链接器，修正为 `LDFLAGS`。
    - 首次烧录后灯未亮，GDB 中断检查确认 `$pc` 已进入延时循环、`0x400280cc` 为 `0x5`（`FUNCSEL=SIO`）、`0xd0000030` 为 `0x02000000`（`OE` 已使能），定位到 `PADS_BANK0_GPIO25` 基地址误填为 `IO_BANK0_BASE`，导致 `PADS_BANK0` 偏移 `0x068` 处的 `ISO`（Bit 8 焊盘隔离位）未清零；修正基地址后点亮。

## 2026-12-15 — 自研 Flash XIP 启动链路与 C 运行环境验证
- **变更**：
    - 新增 `link.ld`：划定 `FLASH`（`0x10000000`, 4M）与 `RAM`（`0x20000000`, 512K），栈顶 `0x20080000`；`.data` 采用 VMA（RAM）/ LMA（Flash）分离，`.bss` 标记 `NOLOAD`。
    - 新增 `boot/image_def.S`：写入 RP2350 RISC-V 最小 20 字节 `IMAGE_DEF` 块（落位 `0x1000005c`）。
    - 新增 `boot/start.S` 与 `kernel/main.c`：在 `_start`（`0x10000000`）初始化 `sp`、拷贝 `.data`、清零 `.bss` 并跳转 `kmain`。
- **验证**：通过 Debug Probe（OpenOCD + GDB）烧录，总大小 128 Bytes（`.text` `0x7c` + `.data` `0x4`）。复位运行后中断核验：`$pc = 0x10000078`（确认 Flash 原地 XIP 执行）、`$sp = 0x2007fff0`、`test_data = 0x12345678`、`test_bss = 0x0`。

## 2026-12-13 — 主机工具链与目标板硬件基线确认
- **变更**：配通 macOS arm64 下 `riscv64-elf-gcc` 16.2.0、`binutils` 2.47 与 `picotool` v2.3.1，记录于 `docs/00-baseline.md`。
- **验证**：核实目标芯片为 RP2350 Rev A2，通过外部无 SDK 汇编示例（168 Bytes，搬运至 SRAM 执行）验证板载 LED 硬件完好。

