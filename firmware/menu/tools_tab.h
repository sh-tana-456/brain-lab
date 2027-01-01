/* SPDX-License-Identifier: GPL-2.0+ */
/* Read only the user area, without switching the console's MMC device. */
#define SCAN_BATCH 256
#define SCAN_LIMIT 256
#define DIAG_FILE "DIAG.TXT"
#define DIAG_CAPACITY 16384
static struct {
	ulong next, total;
	unsigned int count, page;
	struct { ulong sector; const char *type; } hits[SCAN_LIMIT];
	const char *status;
} scan;

static const char *sector_type(const u8 *p)
{
	int i;

	if (!memcmp(p + 64, "ECEC", 4))
		return "CE ROM?";
	if (p[510] != 0x55 || p[511] != 0xaa)
		return NULL;
	if (p[0] == 0xeb || p[0] == 0xe9) {
		if (!memcmp(p + 3, "EXFAT   ", 8) && p[108] == 9)
			return "exFAT";
		if (!p[11] && p[12] == 2 && p[13] && !(p[13] & (p[13]-1)) &&
		    (p[14] || p[15]) && (p[16] == 1 || p[16] == 2)) {
			if (!memcmp(p + 82, "FAT32   ", 8))
				return "FAT32";
			if (!memcmp(p + 54, "FAT16   ", 8))
				return "FAT16";
		}
	}
	for (i = 446; i < 510; i += 16)
		if ((p[i] == 0 || p[i] == 0x80) && p[i+4] &&
		    (p[i+12] || p[i+13] || p[i+14] || p[i+15]))
			return "MBR?";
	return NULL;
}

static void draw_tools(int row, bool busy, const char *note)
{
	char buf[40];
	unsigned int i, first = scan.page * 5;

	layout(TOOLS_TAB);
	box(30, ROW_Y + row * ROW_STEP, SPLIT - 44, ROW_HEIGHT, INK);
	label(44, ROW_Y + 1, "Scan internal eMMC", row ? INK : WHITE_TEXT);
	label(44, ROW_Y + ROW_STEP + 1, "Reset", row ? WHITE_TEXT : INK);
	if (scan.status) {
		info_row(3, scan.status, "");
		snprintf(buf, sizeof(buf), "%lu / %lu MiB", scan.next / 2048, scan.total / 2048);
		info_row(4, "Read", buf);
		snprintf(buf, sizeof(buf), "%u", scan.count);
		info_row(5, "Candidates (hex LBA)", buf);
		for (i = first; i < scan.count && i < first + 5; i++) {
			snprintf(buf, sizeof(buf), "0x%08lx", scan.hits[i].sector);
			info_row(6 + i - first, scan.hits[i].type, buf);
		}
	}
	help_text(note ? note : row ? "Restart the device.\nConfirm with Y." :
		  "Read-only scan of\nmmc 0 user area.\nFAT16/32, exFAT,\nMBR and CE ROM.\n\nMatches are hints.\nLimit: 256 hits.\nN/P: next/prev\nL: save DIAG.TXT", INK);
	if (busy) {
		shortcut(16, FOOT_Y + 3, "Esc/Q", "Stop scan");
	} else {
		shortcut(12, FOOT_Y + 3, "Up/Dn", "Move");
		shortcut(174, FOOT_Y + 3, "Left/Right", "Tab");
		shortcut(396, FOOT_Y + 3, "Enter", "Select");
		shortcut(650, FOOT_Y + 3, "Esc", "Boot");
	}
	brain_blit(canvas, 0, H);
}

static struct blk_desc *emmc_user_device(void)
{
	struct mmc *card = find_mmc_device(0);
	struct blk_desc *dev;

	if (!card || mmc_init(card))
		return NULL;
	dev = mmc_get_blk_desc(card);
	if (!dev || dev->hwpart || dev->blksz != 512 || !dev->lba ||
	    dev->lba != (card->capacity_user >> 9) || dev->lba > ~0UL)
		return NULL;
	return dev;
}

static void scan_emmc(void)
{
	struct blk_desc *dev = emmc_user_device();
	ulong last = get_timer(0), n, i;
	u8 *data;

	memset(&scan, 0, sizeof(scan));
	scan.status = "Cannot open eMMC user area";
	if (!dev)
		return;
	scan.total = dev->lba;
	data = memalign(ARCH_DMA_MINALIGN, SCAN_BATCH * 512);
	if (!data) {
		scan.status = "Out of memory";
		return;
	}
	scan.status = "Scanning...";
	draw_tools(0, true, "Reading eMMC.\nEsc or Q to stop.");
	while (scan.next < scan.total) {
		if (tstc()) {
			int key = getchar();

			if (key == 27 || key == 3 || key == 'q' || key == 'Q') {
				scan.status = "Stopped";
				goto done;
			}
		}
		n = scan.total - scan.next;
		if (n > SCAN_BATCH)
			n = SCAN_BATCH;
		if (blk_dread(dev, scan.next, n, data) != n) {
			scan.status = "Read error (batch)";
			goto done;
		}
		for (i = 0; i < n; i++) {
			const char *type = sector_type(data + i * 512);

			if (!type)
				continue;
			scan.hits[scan.count].sector = scan.next + i;
			scan.hits[scan.count++].type = type;
			if (scan.count == SCAN_LIMIT) {
				scan.next += i + 1;
				scan.status = "Stopped at hit limit";
				goto done;
			}
		}
		scan.next += n;
		if (get_timer(last) >= 500) {
			draw_tools(0, true, "Reading eMMC.\nEsc or Q to stop.");
			last = get_timer(0);
		}
	}
	scan.status = "Complete";
done:
	free(data);
}

static const char *save_scan(void)
{
	const char *input = env_get("stdin");
	char *saved = strdup(input ? input : "serial");
	char *data = memalign(ARCH_DMA_MINALIGN, DIAG_CAPACITY);
	unsigned int i, len;
	loff_t written;
	bool ok = false;

	if (!saved || !data || env_set("stdin", "serial"))
		goto out;
	len = sprintf(data, "mmc 0: %s, scanned 0x%lx of 0x%lx sectors, %u candidates\r\n",
		      scan.status, scan.next, scan.total, scan.count);
	for (i = 0; i < scan.count; i++)
		len += sprintf(data + len, "LBA 0x%08lx  %s\r\n",
			       scan.hits[i].sector, scan.hits[i].type);
	gpio_direction_output(MX28_PAD_SSP2_SS2__GPIO_2_21, 0);
	mdelay(50);
	ok = !open_sd() && !fs_write(DIAG_FILE, (ulong)data, 0, len, &written) &&
	     written == len;
	gpio_direction_input(MX28_PAD_SSP2_SS2__GPIO_2_21);
	env_set("stdin", saved);
out:
	free(saved);
	free(data);
	return ok ? "Saved DIAG.TXT." : "Save failed.\nCheck SD card.";
}
static int tools_tab(void)
{
	int row = 0, key;
	const char *note = NULL;

	for (;;) {
		draw_tools(row, false, note);
		note = NULL;
		switch (getchar()) {
		case 2: return INFO_TAB;
		case 6: case '\t': case 27: case 'q': case 'Q': case 3: return BOOT_TAB;
		case 16: case 14: case 'j': case 'k': row ^= 1; break;
		case 'n': case 'N':
			if ((scan.page + 1) * 5 < scan.count)
				scan.page++;
			break;
		case 'p': case 'P':
			if (scan.page)
				scan.page--;
			break;
		case 'l': case 'L':
			if (scan.status) {
				draw_tools(row, false, "Write DIAG.TXT?\nReplaces old file.\nY: save\nOther: cancel");
				key = getchar();
				if (key == 'y' || key == 'Y')
					note = save_scan();
			}
			break;
		case '\r': case '\n':
			if (!row) {
				scan_emmc();
				break;
			}
			draw_tools(row, false, "Reset now?\nY: restart\nOther: cancel");
			key = getchar();
			if (key == 'y' || key == 'Y') {
				run_command("reset", 0);
				note = "Reset returned.\nUse hardware reset.";
			}
		}
	}
}
