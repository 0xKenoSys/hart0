CC		:= riscv64-elf-gcc
OBJDUMP	:= riscv64-elf-objdump

CFLAGS	:= -g -march=rv32imac -mabi=ilp32 -ffreestanding -nostdlib
LDFLAGS	:= -T link.ld
SRCS	:= boot/image_def.S boot/start.S kernel/main.c

.PHONY: all dump clean

all: hart0.elf

hart0.elf: $(SRCS) link.ld
		$(CC) $(CFLAGS) $(LDFLAGS) $(SRCS) -o $@

dump: hart0.elf
		$(OBJDUMP) -h -d hart0.elf

clean:
		rm -f hart0.elf