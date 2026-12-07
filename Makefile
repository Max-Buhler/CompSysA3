TOOLCHAIN_PREFIX ?= ./xpacks/.bin/riscv-none-elf-
LIB_DIR = ./
CC      = $(TOOLCHAIN_PREFIX)gcc
OBJCOPY = $(TOOLCHAIN_PREFIX)objcopy
SIZE    = $(TOOLCHAIN_PREFIX)size

CFLAGS  = -march=rv32im -mabi=ilp32 -fno-tree-loop-distribute-patterns -static -nostartfiles -nostdlib
CFLAGS += -I$(LIB_DIR)

interpreter: interpreter.c $(LIB_DIR)/lib.c $(LIB_DIR)/lib.h
	$(CC) $(CFLAGS) -I$(LIB_DIR) interpreter.c $(LIB_DIR)/lib.c -o interpreter.elf

.PHONY: run
run: interpreter
	$(shell cat path.txt) interpreter.elf
