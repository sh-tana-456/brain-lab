# SPDX-License-Identifier: MIT
JOBS ?= 6
CROSS ?= arm-linux-gnueabi-
APPS := $(patsubst apps/%/main.c,%,$(wildcard apps/*/main.c))
FLAGS := -mcpu=arm926ej-s -marm -mfloat-abi=soft -ffixed-r9 -ffreestanding -fno-builtin \
         -fno-pic -fno-pie -fno-stack-protector -Os -Wall -Wextra -Werror -Isdk/include
.PHONY: all test
.SECONDARY:
all: apps firmware
apps: $(addprefix build/,$(addsuffix .app,$(APPS)))
build:
	mkdir -p $@
build/%.elf: apps/%/main.c sdk/entry.c sdk/runtime.c sdk/app.ld sdk/include/brain_api.h Makefile | build
	$(CROSS)gcc $(FLAGS) -nostdlib -static -no-pie -Wl,--build-id=none,-T,sdk/app.ld sdk/entry.c sdk/runtime.c $< -lgcc -o $@
build/%.app: build/%.elf tools/pack.py
	$(CROSS)objcopy -O binary $< build/$*.bin
	python3 tools/pack.py build/$*.bin $@
test: apps log-test
	cc -Isdk/include -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined tests/check.c -o build/check
	build/check
	python3 tests/images.py

.PHONY: firmware preview
firmware: | build
	JOBS=$(JOBS) bash tools/firmware.sh
preview: test menu-test
	python3 tools/preview.py

.PHONY: apps menu-test setup
setup:
	git submodule update --init --recursive
menu-test: | build
	python3 tests/menu.py

.PHONY: log-test
log-test: | build
	sed -n '/^static int do_logstart/,$$p' firmware/commands/commands.c >build/log_cmd.inc
	cc -Ibuild -fsanitize=address,undefined tests/log.c -o build/log-test
	build/log-test

.PHONY: internal
internal: | build
	JOBS=$(JOBS) bash tools/firmware.sh --internal
	bash tools/brainlilo.sh

.PHONY: internal-test
internal-test: internal menu-test
