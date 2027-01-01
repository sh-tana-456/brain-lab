// SPDX-License-Identifier: GPL-2.0+
#include <common.h>
#include <command.h>
#include <cpu_func.h>
#include <env.h>
#include <fs.h>
#include <fat.h>
#include <brain_loader.h>
#include <malloc.h>
#include <video.h>
#include <asm/gpio.h>
#include <asm/arch/iomux-mx28.h>
#include <linux/delay.h>
#include <u-boot/crc.h>
#include <brain_api.h>

#define APP_BASE 0x42000000UL
#define APP_LIMIT (2 * 1024 * 1024)
struct header { u32 magic, version, length, checksum; };

static int poll_key(void)
{
	return tstc() ? getchar() : -1;
}

static const struct brain_api api = {
	1, puts, poll_key, get_timer, udelay, brain_blit, 854, 480
};

static int read_sd_app(const char *path)
{
	const char *in = env_get("stdin");
	char *saved = strdup(in ? in : "serial");
	loff_t size, got;
	int rc = -1;

	if (!saved || env_set("stdin", "serial"))
		goto out;
	gpio_direction_output(MX28_PAD_SSP2_SS2__GPIO_2_21, 0);
	mdelay(50);
	if (!fs_set_blk_dev("mmc", "1:1", FS_TYPE_FAT) &&
	    !fs_size(path, &size) && size >= 20 && size <= APP_LIMIT &&
	    !fs_set_blk_dev("mmc", "1:1", FS_TYPE_FAT) &&
	    !fs_read(path, APP_BASE, 0, size, &got) && got == size)
		rc = size;
	gpio_direction_input(MX28_PAD_SSP2_SS2__GPIO_2_21);
	if (env_set("stdin", saved))
		rc = -1;
out:
	free(saved);
	return rc;
}

static int launch_app(const char *path, int size)
{
	struct header *h = (void *)APP_BASE;
	int (*entry)(const struct brain_api *) = (void *)(h + 1);
	int rc;

	if (size < 20 || size > APP_LIMIT ||
	    h->magic != 0x314e5242 || h->version != api.version ||
	    h->length != size - sizeof(*h) ||
	    h->checksum != crc32(0, (const u8 *)(h + 1), h->length)) {
		printf("Cannot read %s or invalid app image.\n", path);
		return CMD_RET_FAILURE;
	}
	flush_cache(APP_BASE, ALIGN(sizeof(*h) + h->length, CONFIG_SYS_CACHELINE_SIZE));
	invalidate_icache_all();
	video_clear();
	video_position_cursor(0, 0);
	rc = entry(&api);
	video_clear();
	video_position_cursor(0, 0);
	printf("%s returned %d\n", path, rc);
	return rc ? CMD_RET_FAILURE : CMD_RET_SUCCESS;
}

int brain_run_internal_app(const char *path)
{
	loff_t size, got;

	if (fat_size(path, &size) || size < 20 || size > APP_LIMIT ||
	    file_fat_read_at(path, 0, (void *)APP_BASE, size, &got) || got != size)
		return CMD_RET_FAILURE;
	return launch_app(path, size);
}

static int do_app(struct cmd_tbl *cmdtp, int flag, int argc, char *const argv[])
{
	char path[16];

	if (argc != 2 || !*argv[1] || strlen(argv[1]) > 8 ||
	    strspn(argv[1], "abcdefghijklmnopqrstuvwxyz0123456789") != strlen(argv[1]))
		return CMD_RET_USAGE;
	sprintf(path, "%s.app", argv[1]);
	return launch_app(path, read_sd_app(path));
}

U_BOOT_CMD(app, 2, 0, do_app, "run an ARM app from the boot SD",
	   "<name>  e.g. app hello");
