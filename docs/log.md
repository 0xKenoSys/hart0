# hart0 Engineering Log

<!-- 每次收工复制这四行，两分钟填完即可：
## YYYY-MM-DD — 一句话标题
- **变更**：改了哪些文件 / 模块
- **验证**：实测现象、烧录体积或 GDB 关键读数
- **排障**：踩到的坑与修复方式（没踩坑就删掉这行）
-->

## 2026-12-29 | Stage 0 复盘：裸机全景链路、工具链参数、硬件通路与寄存器位运算

### 1. 工具链与交叉编译参数拆解
- **交叉编译（Host: `arm64` macOS -> Target: `rv32imac` bare-metal）**：在算力充足的宿主机上生成供异构目标裸机执行的机器码（经 `make dump` 验证产物格式为 `elf32-littleriscv`）。
- **为什么用 `riscv64-elf-gcc` 编译 32 位目标**：GNU RISC-V 工具链采用 `multilib`（多架构合一）设计，`riscv64` 仅为工具链统一命名前缀，`elf` 代表不依赖任何操作系统系统调用的裸机环境；实际产出位宽由编译参数决定。
- **`-march=rv32imac`（硬件指令集范围）**：
  - `rv32`：32 位 RISC-V 基础架构；
  - `i`（Integer）：基础整数指令集；
  - `m`（Multiply/Divide）：硬件乘除法指令扩展；
  - `a`（Atomic）：原子操作指令扩展（用于底层同步与互斥）；
  - `c`（Compressed）：16 位压缩指令扩展（将高频 32 位指令压缩为 16 位以节省 Flash 空间）。
- **`-mabi=ilp32`（应用二进制接口规约）**：指定 C 语言中 `int`、`long`、`pointer` 均为 32 位（4 字节），且无硬件浮点寄存器，函数传参统一走通用整数寄存器。

### 2. 从源文件到点灯的全景链路与存储器分工
- **构建与段表核对（`link.ld` & `make dump`）**：
  - **Flash 与 SRAM 的物理分工**：Flash 断电不丢数据但运行时只读；SRAM 可随时读写但断电即失。
  - **`.text` 段**：只读代码指令无需运行时修改，VMA 与 LMA 均位于 `0x10000000`（外部 Flash XIP 原地取指执行），当前大小 `0x160`。
  - **`.data` 与 `.bss` 段**：全局变量运行时需读写修改，运行地址（VMA）必须排在 `0x20000000`（SRAM）；其中带初值的 `.data` 需将初值备份在 Flash 的加载地址（LMA `0x10000160`），无初值的 `.bss` 不占 Flash 体积，仅在 SRAM 预留地址。
- **烧录与上电引导（RP2350 Hazard3）**：
  - OpenOCD 经 Debug Probe 的 SWD 接口将需加载段写入外部 Flash。
  - **`bootrom`**：芯片上电首先执行内部只读 ROM 中的 `bootrom`，扫描 Flash 开头的 `IMAGE_DEF`（`boot/image_def.S`），校验确认为合法 RISC-V 镜像后跳转至 `_start`。
  - **`_start`（`boot/start.S`）**：进入 C 环境前完成三项准备——设置栈指针 `sp`、将 `.data` 初值从 Flash（LMA）拷贝至 SRAM（VMA）、将 SRAM 中的 `.bss` 段清零，随后调用 `kmain`。

### 3. 硬件物理层概念与同象异因排查
- **芯片内部到外部的物理路径**：内部数字电路 -> 硅片边缘焊盘（Pad） -> 穿出封装外壳的金属引脚（Pin） -> 开发板 PCB 铜线 -> 板载 LED（GPIO25）。
- **点灯四步的底层物理含义**：
  1. **解除外设复位（Peripheral Reset）**：芯片上电默认通过复位线将外设触发器强行按在冻结默认值（复位态）以防乱跳并省电；需先在 `RESETS` 中解除 `IO_BANK0` 与 `PADS_BANK0` 的复位并轮询等待解冻完成，否则寄存器写入无效。
  2. **功能复用与输出使能**：将 `GPIO25` 拨至 CPU 直管的 `SIO` 通道并打开输出使能。
  3. **解除焊盘隔离（Pad Isolation）**：RP2350 特有的多电源域低功耗保护机制，上电默认闭合内部电路与边缘焊盘之间的隔离闸刀（`PADS_BANK0` 的 `ISO` 位）；必须手动清零拆掉隔离，内部电信号才能传到物理引脚。
  4. **翻转电平（Toggling Logic Level）**：循环切换引脚输出电压（0V 低电平 <-> 3.3V 高电平）并配合延时循环使 LED 闪烁。
- **典型“烧录成功但灯不亮”的内部状态区分**：
  - **`boot/image_def.S` 错误**：`bootrom` 拒认镜像并退回 USB BOOTSEL 模式，CPU 的 `$pc` 从未进入 `_start` 和 `kmain`。
  - **漏解除焊盘隔离（`ISO`）**：启动链路全部跑通，CPU 的 `$pc` 已在 `kmain` 死循环中正常翻转内部 `SIO` 寄存器，但电信号在硅片出口处被隔离晶体管截断，引脚无电压输出。

### 4. 寄存器位运算与十六进制寻址心算
- **位编号与 8421 法则**：32 位寄存器从右往左由 Bit 0 数至 Bit 31；每 4 位对应 1 个十六进制位（权重 8、4、2、1，`10~15` 写作 `a~f`）。
- **无符号左移（`1u << N`）**：不加 `u` 的 `1` 为 32 位有符号 `int`，执行 `1 << 31` 推入符号位会触发有符号溢出（C 标准未定义行为），故写掩码必须加 `u`。心算法：`N ÷ 4` 的商为右侧十六进制 `0` 的个数（注意数准 `0` 的位数），余数 `0, 1, 2, 3` 对应打头数字 `1, 2, 4, 8`。
- **按位或合并掩码（`|`）**：将多个独立控制位叠合进同一数值（如 `(1u << 13) | (1u << 31) = 0x80002000`）。
- **十六进制地址偏移**：内存与寄存器往后偏移一律向高地址递增（做加法），按“逢 16 进 1”竖式直加（如 `0x400280c4 + 0xc = 0x400280d0`）。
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

