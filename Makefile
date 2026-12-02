TOOLCHAIN_PREFIX ?= ./xpacks/.bin/riscv-none-elf-
CC      = $(TOOLCHAIN_PREFIX)gcc
OBJCOPY = $(TOOLCHAIN_PREFIX)objcopy
SIZE    = $(TOOLCHAIN_PREFIX)size

CFLAGS  = -march=rv32im -mabi=ilp32 -fno-tree-loop-distribute-patterns -static -nostartfiles -nostdlib

interpreter: interpreter.c
	$(CC) $(CFLAGS) $< -o interpreter.elf
