# SPDX-License-Identifier: MIT
JOBS ?= 6
CROSS ?= $(if $(shell command -v arm-none-eabi-gcc),arm-none-eabi-,arm-linux-gnueabi-)
.PHONY: all test baremetal
.SECONDARY:
all: baremetal firmware
baremetal:
	$(MAKE) -C baremetal CROSS=$(CROSS)
build:
	mkdir -p $@
test: baremetal log-test
	$(CROSS)readelf -h build/bars.elf | grep -q '0x42000000'
	test "$$(stat -c%s build/bars.arm)" -ge 4

.PHONY: firmware preview
firmware: | build
	JOBS=$(JOBS) bash tools/firmware.sh
preview: test menu-test
	python3 tools/preview.py

.PHONY: menu-test setup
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
