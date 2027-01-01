# SPDX-License-Identifier: MIT
JOBS ?= 6
.PHONY: all test
all: firmware
build:
	mkdir -p $@
test: log-test menu-test

.PHONY: firmware preview
firmware: | build
	JOBS=$(JOBS) bash tools/firmware.sh
preview: test
	python3 tools/preview.py

.PHONY: menu-test setup
setup:
	git submodule update --init --recursive
menu-test: | build
	python3 tests/firmware/menu.py

.PHONY: log-test
log-test: | build
	sed -n '/^static int do_logstart/,$$p' firmware/commands/commands.c >build/log_cmd.inc
	cc -Ibuild -fsanitize=address,undefined tests/firmware/log.c -o build/log-test
	build/log-test

.PHONY: internal
internal: | build
	JOBS=$(JOBS) bash tools/firmware.sh --internal
	bash tools/brainlilo.sh

.PHONY: internal-test
internal-test: internal menu-test
