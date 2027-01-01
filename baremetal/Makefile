# SPDX-License-Identifier: MIT
CROSS ?= $(if $(shell command -v arm-none-eabi-gcc),arm-none-eabi-,arm-linux-gnueabi-)
ROOT := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
PROJECT := $(ROOT)bars
NAME := $(notdir $(abspath $(PROJECT)))
OUT := $(if $(filter $(ROOT)bars,$(PROJECT)),$(ROOT)../build,$(PROJECT)/build)
CFLAGS := -mcpu=arm926ej-s -marm -mfloat-abi=soft -ffreestanding -fno-pic -fno-pie \
          -fno-stack-protector -Os -g -Wall -Wextra -I$(ROOT)../lib
LDFLAGS := -nostdlib -static -Wl,--build-id=none,-T,$(ROOT)linker.ld
SOURCES := $(wildcard $(PROJECT)/*.c)
HEADERS := $(wildcard $(PROJECT)/*.h $(ROOT)../lib/*.h)

.PHONY: all
all: $(OUT)/$(NAME).arm
$(OUT)/$(NAME).elf: $(PROJECT)/main.c $(SOURCES) $(HEADERS) $(ROOT)startup.S $(ROOT)linker.ld $(ROOT)Makefile
	mkdir -p $(OUT)
	$(CROSS)gcc $(CFLAGS) $(LDFLAGS) $(ROOT)startup.S $(SOURCES) -lgcc -o $@
$(OUT)/$(NAME).arm: $(OUT)/$(NAME).elf
	$(CROSS)objcopy -O binary $< $@
