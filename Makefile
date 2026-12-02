TOOLCHAIN_PREFIX ?= ./xpacks/.bin/riscv-none-elf-
CC      = $(TOOLCHAIN_PREFIX)gcc
OBJCOPY = $(TOOLCHAIN_PREFIX)objcopy
SIZE    = $(TOOLCHAIN_PREFIX)size

CFLAGS  = -march=rv32im -mabi=ilp32 -O2 -Wall -nostdlib -ffreestanding