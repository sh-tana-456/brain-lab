/* SPDX-License-Identifier: GPL-2.0+ */
/* Discover a Brain user volume independently of the outer partition table. */
struct user_volume {
	struct disk_partition part;
	ulong clusters;
	char folder[9]; /* Actual FAT short alias of the Japanese app directory. */
};

static struct user_volume internal;

static unsigned int volume_le16(const u8 *p)
{
	return p[0] | ((unsigned int)p[1] << 8);
}

static ulong volume_le32(const u8 *p)
{
	return volume_le16(p) | ((ulong)volume_le16(p + 2) << 16);
}

/* Return the relative root sector, or zero for a non-FAT16/invalid BPB. */
static ulong user_bpb(const u8 *b, ulong available, struct user_volume *v)
{
	ulong total, root, data, clusters;
	unsigned int entries, reserved, fatsz, spc;

	if (b[510] != 0x55 || b[511] != 0xaa ||
	    (b[0] != 0xeb && b[0] != 0xe9) || memcmp(b + 54, "FAT16   ", 8))
		return 0;
	spc = b[13];
	reserved = volume_le16(b + 14);
	entries = volume_le16(b + 17);
	fatsz = volume_le16(b + 22);
	total = volume_le16(b + 19);
	if (!total)
		total = volume_le32(b + 32);
	if (volume_le16(b + 11) != 512 || !spc || spc > 128 || (spc & (spc - 1)) ||
	    !reserved || (b[16] != 1 && b[16] != 2) || !fatsz ||
	    !entries || entries % 16 || total > available)
		return 0;
	root = reserved + b[16] * fatsz;
	data = root + entries / 16;
	if (data >= total)
		return 0;
	clusters = (total - data) / spc;
	if (clusters < 4085 || clusters >= 65525 || clusters + 2 > fatsz * 256UL)
		return 0;
	v->clusters = clusters;
	v->part.blksz = 512;
	v->part.size = total;
	return root;
}

static u8 alias_checksum(const u8 *entry)
{
	u8 sum = 0;
	int i;

	for (i = 0; i < 11; i++)
		sum = ((sum & 1) << 7) + (sum >> 1) + entry[i];
	return sum;
}

/* Match BOOK and the UTF-16LE long name アプリ. U-Boot's FAT reader
 * accepts the matching short alias, even when it is not ASCII. */
static int user_root(struct blk_desc *dev, const u8 *b, ulong start,
		     struct user_volume *v, u8 *sector)
{
	static const u8 app_name16[] = {0xa2, 0x30, 0xd7, 0x30, 0xea, 0x30, 0, 0};
	ulong root = user_bpb(b, dev->lba - start, v);
	unsigned int i, j, n = volume_le16(b + 17) / 16;
	int pending = -1;
	bool book = false;

	if (!root)
		return 0;
	v->part.start = start;
	v->folder[0] = 0;
	for (i = 0; i < n; i++) {
		if (blk_dread(dev, start + root + i, 1, sector) != 1)
			return -1;
		for (j = 0; j < 512; j += 32) {
			const u8 *e = sector + j;
			int checksum = pending;
			unsigned int k, cluster;

			pending = -1;
			if (!e[0])
				return 0;
			if (e[0] == 0xe5)
				continue;
			if (e[11] == 0x0f) {
				if (e[0] == 0x41 && !memcmp(e + 1, app_name16, sizeof(app_name16)))
					pending = e[13];
				continue;
			}
			cluster = volume_le16(e + 26);
			if ((e[11] & 0x18) != 0x10 || volume_le16(e + 20) ||
			    cluster < 2 || cluster >= 0xfff0 || cluster >= v->clusters + 2)
				continue;
			if (!memcmp(e, "BOOK       ", 11))
				book = true;
			if (checksum == alias_checksum(e) && !memcmp(e + 8, "   ", 3)) {
				for (k = 0; k < 8 && e[k] != ' '; k++) {
					if (e[k] < 0x20 || e[k] == '/' || e[k] == '\\' || e[k] == '.')
						return 0;
					v->folder[k] = e[k];
				}
				v->folder[k] = 0;
			}
			if (book && v->folder[0])
				return 1;
		}
	}
	return 0;
}

/* DIAG.TXT is an optional hint. Never mount an address without checking
 * the BPB and the actual directory entries on this device. */
static bool read_diag(char *data)
{
	const char *input = env_get("stdin");
	char *saved = strdup(input ? input : "serial");
	bool ok = false;

	if (saved && !env_set("stdin", "serial")) {
		gpio_direction_output(MX28_PAD_SSP2_SS2__GPIO_2_21, 0);
		mdelay(50);
		ok = read_sd_text(DIAG_FILE, data, DIAG_CAPACITY);
		gpio_direction_input(MX28_PAD_SSP2_SS2__GPIO_2_21);
		env_set("stdin", saved);
	}
	free(saved);
	return ok;
}

static bool probe_user(struct blk_desc *dev, ulong lba, struct user_volume *v,
		       u8 *boot, u8 *sector)
{
	return lba < dev->lba && blk_dread(dev, lba, 1, boot) == 1 &&
	       user_root(dev, boot, lba, v, sector) == 1;
}

static bool indexed_user(struct blk_desc *dev, struct user_volume *v, u8 *buf)
{
	char *text = (char *)buf, *line;
	u8 *boot = buf + DIAG_CAPACITY;
	unsigned int i;

	for (i = 0; i < scan.count; i++)
		if (!strcmp(scan.hits[i].type, "FAT16") &&
		    probe_user(dev, scan.hits[i].sector, v, boot, boot + 512))
			return true;

	if (BRAIN_INTERNAL_BOOT || !read_diag(text) || strncmp(text, "mmc 0:", 6))
		return false;
	i = 0;
	while (i < SCAN_LIMIT && (line = strsep(&text, "\r\n"))) {
		ulong lba = 0;
		int j;

		if (strlen(line) != 21 || strncmp(line, "LBA 0x", 6) ||
		    strcmp(line + 14, "  FAT16"))
			continue;
		for (j = 6; j < 14; j++) {
			int c = line[j];

			if (c >= '0' && c <= '9')
				c -= '0';
			else if (c >= 'a' && c <= 'f')
				c -= 'a' - 10;
			else
				break;
			lba = lba * 16 + c;
		}
		i++;
		if (j == 14 && probe_user(dev, lba, v, boot, boot + 512))
			return true;
	}
	return false;
}

/* Brain local tables: an extended partition followed by a logical volume.
 * The inner type can be 0x0b even when the actual filesystem is FAT16. */
static bool local_user(struct blk_desc *dev, ulong lba, const u8 *table,
		       struct user_volume *v, u8 *scratch)
{
	ulong remaining = dev->lba - lba;
	int depth;

	for (depth = 0; depth < 2; depth++) {
		const u8 *entry = table + 446;
		ulong offset = volume_le32(entry + 8), size = volume_le32(entry + 12);

		if (table[510] != 0x55 || table[511] != 0xaa ||
		    (!depth && entry[4] != 0x05 && entry[4] != 0x0f) ||
		    (depth && entry[4] != 0x06 && entry[4] != 0x0b && entry[4] != 0x0e) ||
		    !offset || !size || offset >= remaining || size > remaining - offset)
			return false;
		lba += offset;
		remaining = size;
		if (blk_dread(dev, lba, 1, scratch) != 1)
			return false;
		table = scratch;
	}
	return user_bpb(table, remaining, v) &&
	       user_root(dev, table, lba, v, scratch + 512) == 1;
}

static void search_progress(ulong sector, ulong total, bool tables)
{
	char text[56];

	layout(BOOT_TAB);
	label(36, ROW_Y, "Internal storage", INK);
	snprintf(text, sizeof(text), "%lu / %lu MiB", sector / 2048, total / 2048);
	label(36, ROW_Y + 2 * ROW_STEP, text, INK);
	help_text(tables ? "Checking partition\ntables." : "Looking for the\nuser volume.\n\nRead only.", INK);
	box(0, FOOT_Y, W, BAR, INK);
	shortcut(16, FOOT_Y + 3, "Esc/Q", "Cancel");
	brain_blit(canvas, 0, H);
}

enum { STORAGE_ERROR = -1, NO_VOLUME = -2, CANCEL_SEARCH = -3 };

/* Check the first 8 KiB of each MiB first. Alignment is a hint only. */
static int search_user(struct blk_desc *dev, struct user_volume *v, u8 *buf, bool tables)
{
	ulong lba, n, i, last;
	const ulong stride = tables ? 2048 : SCAN_BATCH;
	const ulong batch = tables ? 16 : SCAN_BATCH;

	search_progress(0, dev->lba, tables);
	last = get_timer(0);
	for (lba = 0; lba < dev->lba; lba += stride) {
		if (tstc()) {
			int key = getchar();

			if (key == 27 || key == 3 || key == 'q' || key == 'Q') {
				return CANCEL_SEARCH;
			}
		}
		n = dev->lba - lba;
		if (n > batch)
			n = batch;
		if (blk_dread(dev, lba, n, buf) != n)
			return STORAGE_ERROR;
		for (i = 0; i < n; i++) {
			const u8 *block = buf + 512 * i;
			u8 *scratch = buf + SCAN_BATCH * 512;
			int found = tables ? local_user(dev, lba + i, block, v, scratch) :
					     user_root(dev, block, lba + i, v, scratch);

			if (found < 0)
				return STORAGE_ERROR;
			if (found)
				return 0;
		}
		if (dev->lba - lba <= stride)
			break;
		if (get_timer(last) >= 500) {
			search_progress(lba + stride, dev->lba, tables);
			last = get_timer(0);
		}
	}
	return NO_VOLUME;
}

static int open_internal(bool search)
{
	struct blk_desc *dev = emmc_user_device();
	struct user_volume v = {0};
	ulong lba;
	u8 *buf, *sector;
	int found, rc = STORAGE_ERROR;

	if (!dev)
		return STORAGE_ERROR;
	buf = memalign(ARCH_DMA_MINALIGN, (SCAN_BATCH + 2) * 512);
	if (!buf)
		return STORAGE_ERROR;
	sector = buf + SCAN_BATCH * 512;
	if (internal.part.size && internal.part.start < dev->lba) {
		lba = internal.part.start;
		if (blk_dread(dev, lba, 1, buf) != 1)
			goto done;
		found = user_root(dev, buf, lba, &v, sector);
		if (found < 0)
			goto done;
		if (found &&
		    internal.part.size == v.part.size && !strcmp(internal.folder, v.folder))
			goto mount;
		internal.part.size = 0;
	}
	if (!search)
		goto done;
	if (!indexed_user(dev, &v, buf)) {
		rc = search_user(dev, &v, buf, true);
		if (rc == NO_VOLUME)
			rc = search_user(dev, &v, buf, false);
		if (rc)
			goto done;
	}
mount:
	rc = STORAGE_ERROR;
	if (!fat_set_blk_dev(dev, &v.part)) {
		internal = v;
		rc = 0;
	}
done:
	free(buf);
	return rc;
}
