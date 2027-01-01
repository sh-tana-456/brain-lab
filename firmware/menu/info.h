/* SPDX-License-Identifier: GPL-2.0+ */
static void info_row(int row, const char *key, const char *value)
{
	int y = ROW_Y + 1 + row * ROW_STEP;

	label(32, y, key, INK);
	label(454 - ui_width * strlen(value), y, value, INK);
}

static void info_card(int row, const char *name, int dev)
{
	struct mmc *card = find_mmc_device(dev);
	char buf[24];

	/* Only report cached capacity. Never change MMC selection or scan pins. */
	if (!card || !card->has_init) {
		info_row(row, name, "Not initialized");
		return;
	}
	snprintf(buf, sizeof(buf), "%lu MiB", (ulong)(card->capacity_user >> 20));
	info_row(row, name, buf);
}

static void draw_info(void)
{
	char buf[48];

	layout(INFO_TAB);
	info_row(0, "CPU", "ARM926EJ-S");
	info_row(1, "SoC", "i.MX28");
	snprintf(buf, sizeof(buf), "%u MHz", mxc_get_clock(MXC_ARM_CLK) / 1000000);
	info_row(2, "CPU clock", buf);
	snprintf(buf, sizeof(buf), "%u MHz", mxc_get_clock(MXC_AHB_CLK) / 1000000);
	info_row(3, "AHB clock", buf);
	snprintf(buf, sizeof(buf), "%lu MiB", (ulong)(gd->ram_size >> 20));
	info_row(4, "RAM", buf);
	info_card(6, "eMMC (0)", 0);
	info_card(7, "SD (1)", 1);
	snprintf(buf, sizeof(buf), "%lu s", get_timer(0) / 1000);
	info_row(9, "Uptime", buf);
	snprintf(buf, sizeof(buf), "%.20s", env_get("stdin") ? env_get("stdin") : "-");
	info_row(10, "Input", buf);
	help_text("SHARP " BRAIN_MODEL "\n854 x 480 RGB565\n\n" U_BOOT_VERSION_STRING
		  "\n\nStorage shows only\ninitialized cards.\nR refreshes values.", INK);
}

static int info_tab(void)
{
	for (;;) {
		draw_info();
		brain_blit(canvas, 0, H);
		switch (getchar()) {
		case 2: return ADVANCED_TAB;
		case 's': case 'S':
			return SETUP_TAB;
		case 6: case '\t': return TOOLS_TAB;
		case 27: case 'q': case 'Q': case 3:
			return BOOT_TAB;
		}
	}
}
