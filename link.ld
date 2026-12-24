OUTPUT_ARCH(riscv)
ENTRY(_start)

MEMORY{
    FLASH   (rx)    : ORIGIN = 0x10000000, LENGTH = 4M
    RAM     (rwx)   : ORIGIN = 0x20000000, LENGTH = 512K
}

SECTIONS {
    .text : {
        *(.text.start)
        . = ALIGN(4);
        KEEP(*(.image_def))
        *(.text*)
        . = ALIGN(4);
        *(.rodata*) *(.srodata*)
        . = ALIGN(4);
    } > FLASH

    .data : {
        __data_start = .;
        *(.sdata*) *(.data*)
        . = ALIGN(4);
        __data_end = .;
    } > RAM AT > FLASH
    __data_lma = LOADADDR(.data);

    .bss (NOLOAD) : {
        __bss_start = .;
        *(.sbss*) *(.bss*) *(COMMON)
        . = ALIGN(4);
        __bss_end = .;
    } > RAM

    __stack_top = ORIGIN(RAM) + LENGTH(RAM);
}