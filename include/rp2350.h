#ifndef HART0_RP2350_H
#define HART0_RP2350_H

#include <stdint.h>

#define REG32(addr) (*(volatile uint32_t *)(addr))

/* 1. 模块基地址*/
#define RESETS_BASE     0x40020000u
#define IO_BANK0_BASE   0x40028000u
#define PADS_BANK0_BASE 0x40038000u
#define SIO_BASE        0xd0000000u
#define XOSC_BASE       0x40048000u

/* 2. RESETS */
#define RESETS_RESET            REG32(RESETS_BASE + 0x000u)
#define RESETS_RESET_DONE       REG32(RESETS_BASE + 0x008u)
#define RESETS_IO_BANK0         (1u << 6)
#define RESETS_PADS_BANK0       (1u << 9)

/* 3. IO_BANK0 (每引脚8字节：+0x0为STATUS，+0x4 为CTRL) */
#define IO_BANK0_GPIO_CTRL(n)    REG32(IO_BANK0_BASE + 0x004u + ((uint32_t)(n) * 8u))
#define IO_FUNC_SIO              5u

/* 4. PADS_BANK0(0x00为VOLTAGE_SELECT，0x04起每引脚4字节) */
#define PADS_BANK0_GPIO(n)       REG32(PADS_BANK0_BASE + 0x004u + ((uint32_t)(n) * 4u))
#define PADS_ISO                 (1u << 8)
#define PADS_OD                  (1u << 7)
#define PADS_IE                  (1u << 6)

/* SIO */
#define SIO_GPIO_OUT_XOR          REG32(SIO_BASE + 0x028u)
#define SIO_GPIO_OE_SET           REG32(SIO_BASE + 0x038u)

/* 6. XOSC */
#define XOSC_CTRL                   REG32(XOSC_BASE + 0x00u)
#define XOSC_STATUS                 REG32(XOSC_BASE + 0x04u)
#define XOSC_STARTUP                REG32(XOSC_BASE + 0x0cu)

#define XOSC_CTRL_FREQ_1_15MHZ      0xaa0
#define XOSC_CTRL_ENABLE            (0xfab << 12)
#define XOSC_STARTUP_DELAY          47u
#define XOSC_STATUS_STABLE          (1u << 31)




#endif /* HART0_RP2350_H */



