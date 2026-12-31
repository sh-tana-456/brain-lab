// SPDX-License-Identifier: GPL-2.0+
/* Small diagnostic commands for the PW-SH3 monitor. */
#include <common.h>
#include "brain_board.h"
#include <command.h>
#include <env.h>
#include <asm/global_data.h>
#include <asm/arch/clock.h>

DECLARE_GLOBAL_DATA_PTR;

static int do_uptime(struct cmd_tbl *cmdtp, int flag, int argc,
		     char *const argv[])
{
	ulong ms = get_timer(0);

	printf("Uptime: %lu.%03lu s\n", ms / 1000, ms % 1000);
	return CMD_RET_SUCCESS;
}

U_BOOT_CMD(uptime, 1, 1, do_uptime,
	   "show elapsed time since timer initialization", "");

static int do_brain(struct cmd_tbl *cmdtp, int flag, int argc,
		    char *const argv[])
{
	const char *input = env_get("stdin");
	unsigned int hz = mxc_get_clock(MXC_ARM_CLK);

	puts("SHARP " BRAIN_MODEL " | i.MX28 ARM926EJ-S\n");
	if (hz)
		printf("CPU: %u MHz\n", hz / 1000000);
	printf("RAM: %lu MiB | LCD: 854 x 480\n", (ulong)(gd->ram_size >> 20));
	printf("Input: %s\n", input ? input : "unknown");
	do_uptime(cmdtp, flag, argc, argv);
	puts("Try: keytest, cls, clocks, bdinfo, coninfo, help\n");
	return CMD_RET_SUCCESS;
}

U_BOOT_CMD(brain, 1, 1, do_brain,
	   "show Brain board and console information", "");
