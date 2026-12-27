#include "rp2350.h"

#define LED_PIN                 25u
#define LED_PIN_MASK            (1u << LED_PIN)

static void xosc_init(void) {
    XOSC_CTRL = XOSC_CTRL_FREQ_1_15MHZ;

    // Set xosc startup delay
    XOSC_STARTUP = XOSC_STARTUP_DELAY;

    // Set the enable bit now that we have set freq range and startup delay
    XOSC_CTRL |= XOSC_CTRL_ENABLE;

    // Wait for XOSC to be stable
    while(!(XOSC_STATUS & XOSC_STATUS_STABLE)) {
    }
}

void kmain(void) {
    xosc_init();
    /*第一步：松开IO_BANK0(Bit 6)和PADS_BANK0(Bit 9)的复位锁，并等硬件就绪*/
    uint32_t rst_mask = RESETS_IO_BANK0 | RESETS_PADS_BANK0;
    RESETS_RESET &= ~rst_mask;
    while ((RESETS_RESET_DONE & rst_mask) != rst_mask) {
    }

    /*第二步：把GPIO25拨到Function 5（SIO软件控制），并打开输出使能*/
    IO_BANK0_GPIO_CTRL(LED_PIN) = IO_FUNC_SIO;
    SIO_GPIO_OE_SET = LED_PIN_MASK;

    /*第三步：配置妥当后，把焊盘的ISO隔离位(Bit 8)和OD位(Bit 7)清零*/
    PADS_BANK0_GPIO(LED_PIN) &= ~(PADS_ISO | PADS_OD);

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
