#include <stdint.h>

#define REG32(addr) (*(volatile uint32_t *)(addr))

/* 1. 模块基地址*/
#define RESETS_BASE     0x40020000u
#define IO_BANK0_BASE   0x40028000u
#define PADS_BANK0_BASE 0x40038000u
#define SIO_BASE        0xd0000000u

/* 2. 具体寄存器门牌号（基地址+查出来的Offset）*/
#define RESETS_RESET            REG32(RESETS_BASE + 0x000u)
#define RESETS_RESET_DONE       REG32(RESETS_BASE + 0x008u)
#define IO_BANK0_GPIO25_CTRL    REG32(IO_BANK0_BASE + 0xccu)
#define PADS_BANK0_GPIO25       REG32(PADS_BANK0_BASE + 0x068u)
#define SIO_GPIO_OUT_XOR        REG32(SIO_BASE + 0x028u)
#define SIO_GPIO_OE_SET         REG32(SIO_BASE + 0x038u)

/* 3. 位掩码 */
#define RESET_IO_AND_PADS       ((1u << 6) | (1u << 9))
#define PAD_ISO_AND_OD          ((1u << 8) | (1u << 7))
#define LED_PIN_MASK            (1u << 25)

void kmain(void) {
    /*第一步：松开IO_BANK0(Bit 6)和PADS_BANK0(Bit 9)的复位锁，并等硬件就绪*/
    RESETS_RESET &= ~RESET_IO_AND_PADS;
    while ((RESETS_RESET_DONE & RESET_IO_AND_PADS) != RESET_IO_AND_PADS) {
    }

    /*第二步：把GPIO25拨到Function 5（SIO软件控制），并打开输出使能*/
    IO_BANK0_GPIO25_CTRL = 5u;
    SIO_GPIO_OE_SET = LED_PIN_MASK;

    /*第三步：配置妥当后，把焊盘的ISO隔离位(Bit 8)和OD位(Bit 7)清零*/
    PADS_BANK0_GPIO25 &= ~PAD_ISO_AND_OD;

    /*第四步：死循环翻转 GPIO25 电平，中间空转延时*/
    while (1) {
        SIO_GPIO_OUT_XOR = LED_PIN_MASK;
        for (volatile uint32_t i = 0; i < 500000u; i++) {
        }
    }
}

//
// Created by Yingmei Zhang on 15/12/2026.
//
