CC		:= riscv64-elf-gcc
OBJDUMP	:= riscv64-elf-objdump

CFLAGS	:= -g -march=rv32imac -mabi=ilp32 -ffreestanding -nostdlib -Iinclude
LDFLAGS	:= -T link.ld
SRCS	:= boot/image_def.S boot/start.S kernel/main.c
HEADERS := $(wildcard include/*.h)

.PHONY: all dump clean ocd

all: hart0.elf

hart0.elf: $(SRCS) $(HEADERS) link.ld
		$(CC) $(CFLAGS) $(LDFLAGS) $(SRCS) -o $@

dump: hart0.elf
		$(OBJDUMP) -h -d hart0.elf

clean:
		rm -f hart0.elf

OPENOCD_DIR := $(HOME)/Workspace/pico2-blink/openocd

ocd:
		$(OPENOCD_DIR)/src/openocd -s $(OPENOCD_DIR)/tcl -f interface/cmsis-dap.cfg -f target/rp2350-riscv.cfg -c "adapter speed 5000"