# Stage 0: Hardware & Toolchain Baseline

- **Date**: 2026-12-13

- **Target**: Raspberry Pi Pico 2 (RP2350, Revision A2, QFN60, 4MB Flash)

- **Status**: PASS - Onboard LED (GPIO25) blinking via bare-metal RISC-V assembly sample (168 bytes, no SDK).

## 1. Host Toolchain (macOS arm64) 

- `riscv64-elf-gcc`: 16.2.0 (multilib `rv32imac/ilp32` verified)
- `riscv64-elf-binutils`: 2.47 (`2.47.20260726`)
- `picotool`: v2.3.1

## 2. Target Hardware & Image Verification (`picotool info -a`)

```text
Program Information
    target chip:            RP2350
    image type:             RISC-V
    
Metadata Block 1
    address:                0x10000094
    next block address:     0x10000094
    block type:             image def
    target chip:            RP2350
    image type:             RISC-V
    extra security:         not enabled
    
Device Information
    type:                   RP2350
    revision:               A2
    package:                QFN60
    flash devinfo:          0x0c00
    available cpus:         ARM, RISC-V
    default cpu:            ARM
    secure boot:            0 
    debug enable:           1 
    secure debug enable:    1
    rom gitrev:             0x312e22fa
    flash size:             4096K
```

## 3. Verified Build & Flash Pipeline
```sh
riscv64-elf-as digikey_coffee_cup_blink.s -o digikey_coffee_cup_blink.o -march=rv32imac
riscv64-elf-ld -o digikey_coffee_cup_blink.elf -T memmap digikey_coffee_cup_blink.o -m elf32lriscv
riscv64-elf-objcopy -O binary digikey_coffee_cup_blink.elf digikey_coffee_cup_blink.bin
picotool uf2 convert digikey_coffee_cup_blink.bin digikey_coffee_cup_blink.uf2 --family 0xe48bff57 --offset 0x10000000
picotool load -x digikey_coffee_cup_blink.uf2
```

## 4. Baseline Notes
- **Physical Chain Verified**: USB cable, BOOTSEL interface, cross-compilation toolchain, UF2 conversion (0xe48bff57 / absolute family at 0x10000000), and RP2350 Bootrom ARM-to-Hazard3 architecture switch are all confirmed working.


- **Sample Linker Script Caveat**: The vendor sample `memmap` links `.text` directly at VMA `0x20000000` (256 bytes) and relies on a 32-byte position-independent copy stub at the entry to relocate itself from Flash (`0x10000000`) to SRAM (`0x20000000`). Stage 0 next steps will replace this with a clean custom `link.ld` and separated `boot/image_def.S`.