// SPDX-License-Identifier: GPL-2.0+
/* Small diagnostic commands for the PW-SH3 monitor. */
#include <common.h>
#include "brain_board.h"
#include <command.h>
#include <console.h>
#include <fs.h>
#include <malloc.h>
#include <asm/cache.h>
#include <asm/gpio.h>
#include <asm/arch/iomux-mx28.h>
#include <linux/delay.h>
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


static int do_logstart(struct cmd_tbl *cmdtp, int flag, int argc, char *const argv[])
{
	if (!gd->console_out.start || !gd->console_in.start)
		return CMD_RET_FAILURE;
	console_record_reset_enable();
	puts("Recording console. Use logsave to save to SD.\n");
	return CMD_RET_SUCCESS;
}

static int do_logsave(struct cmd_tbl *cmdtp, int flag, int argc, char *const argv[])
{
	struct membuff snapshot;
	const char *input;
	char filename[16], *data, *saved;
	int size, i, rc = CMD_RET_FAILURE;
	loff_t written;

	if (!(gd->flags & GD_FLG_RECORD)) {
		puts("Run logstart first.\n");
		return CMD_RET_FAILURE;
	}
	gd->flags &= ~GD_FLG_RECORD;
	snapshot = gd->console_out;
	size = membuff_avail(&snapshot);
	input = env_get("stdin");
	saved = strdup(input ? input : "serial");
	data = memalign(ARCH_DMA_MINALIGN, ALIGN(size, ARCH_DMA_MINALIGN));
	if (!saved || !data || !size || membuff_get(&snapshot, data, size) != size ||
	    env_set("stdin", "serial"))
		goto out;
	gpio_direction_output(MX28_PAD_SSP2_SS2__GPIO_2_21, 0);
	mdelay(50);
	for (i = 1; i <= 999; i++) {
		sprintf(filename, "LOG%03d.TXT", i);
		if (fs_set_blk_dev("mmc", "1:1", FS_TYPE_FAT))
			break;
		if (fs_exists(filename))
			continue;
		if (!fs_set_blk_dev("mmc", "1:1", FS_TYPE_FAT) &&
		    !fs_write(filename, (ulong)data, 0, size, &written) &&
		    written == size)
			rc = CMD_RET_SUCCESS;
		break;
	}
	gpio_direction_input(MX28_PAD_SSP2_SS2__GPIO_2_21);
	if (env_set("stdin", saved))
		puts("Cannot restore keyboard input.\n");
out:
	free(saved);
	free(data);
	if (rc) {
		puts("Save failed. Recording retained; retry logsave.\n");
		gd->flags |= GD_FLG_RECORD;
	} else {
		printf("Saved %d bytes to %s\n", size, filename);
		if (size >= CONFIG_CONSOLE_RECORD_OUT_SIZE - 1)
			puts("Log buffer full; output may be incomplete.\n");
	}
	return rc;
}

U_BOOT_CMD(logstart, 1, 0, do_logstart, "start a fresh 64 KiB console log", "");
U_BOOT_CMD(logsave, 1, 0, do_logsave, "stop and save console log to SD", "");
