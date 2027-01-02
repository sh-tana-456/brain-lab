/* SPDX-License-Identifier: MIT */
static void put16(u8 *p, unsigned int n)
{
	p[0] = n;
	p[1] = n >> 8;
}

/* 5,000 sectors, different BPB geometry and LBA from the device.
 * The long name and its short entry straddle a sector boundary. */
static void make_user_disk(ulong start)
{
	u8 *b = disk + start * 512;
	u8 *fat = b + 3 * 512;
	u8 *root = fat + 40 * 512;
	u8 *lfn = root + 15 * 32;
	u8 *dir = root + 2 * 512;
	int i;

	b[0] = 0xeb;
	memcpy(b + 3, "MSWIN4.1", 8);
	put16(b + 11, 512);
	b[13] = 1;
	put16(b + 14, 3);
	b[16] = 2;
	put16(b + 17, 32);
	put16(b + 19, 5000);
	b[21] = 0xf8;
	put16(b + 22, 20);
	memcpy(b + 54, "FAT16   ", 8);
	put16(b + 510, 0xaa55);
	put16(fat, 0xfff8);
	put16(fat + 2, 0xffff);
	put16(fat + 4, 0xffff);
	put16(fat + 6, 7);
	put16(fat + 14, 0xffff);
	memcpy(fat + 20 * 512, fat, 20 * 512);

	memcpy(root, "BOOK       ", 11);
	root[11] = 0x10;
	put16(root + 26, 4);
	for (i = 1; i < 15; i++)
		root[i * 32] = 0xe5;
	memcpy(lfn, "\x41\xa2\x30\xd7\x30\xea\x30\0\0\xff\xff\x0f\0\x09", 14);
	memcpy(lfn + 32, "\x83\x41\x83\x76\x83\x8a     ", 11);
	lfn[43] = 0x10;
	put16(lfn + 58, 2);
	memcpy(dir, "BARS    ARM", 11);
	put16(dir + 26, 3);
	put16(dir + 28, 600);
	memcpy(dir + 512, "CODE", 4);
	dir[5 * 512] = 0x56;
	dir[5 * 512 + 87] = 0x78;
}

static void test_index(ulong start)
{
	struct program_item *list;
	u8 *table = disk;
	u8 *logical = disk + 3 * 512;

	/* The first test has no local tables, so an invalid index must fall back. */
	internal.part.size = 0;
	sectors_read = 0;
	strcpy(diag, "mmc 0: Complete\nLBA 0xffffffff  FAT16\nLBA 0x00000001  FAT16\n");
	assert(scan_programs(&list,true)==1 && sectors_read > start);
	free(list);

	/* Use non-unit relative offsets in both tables. */
	table[450] = 5;
	put16(table + 454, 3);
	put16(table + 458, start + 5000 - 3);
	put16(table + 510, 0xaa55);
	logical[450] = 0x0b;
	put16(logical + 454, start - 3);
	put16(logical + 458, 5000);
	put16(logical + 510, 0xaa55);
	internal.part.size = 0;
	sectors_read = 0;
	assert(scan_programs(&list,true)==1 && sectors_read < 64 && sectors_read >= 16);
	free(list);

	internal.part.size = 0;
	sectors_read = 0;
	sprintf(diag,"mmc 0: Complete\r\nLBA 0x%08lx  FAT16\r\n",start);
	assert(scan_programs(&list,true)==1 && sectors_read < 16 && !paused);
	free(list);
	diag[0]=0;
	puts("PASS: SD index, stale index fallback and relative partition offsets");
}

/* Replace the short entry with a multi-slot FAT long name, keeping its data. */
static void test_long_program(u8 *dir)
{
	static const int offsets[] = {1,3,5,7,9,14,16,18,20,22,24,28,30};
	const int len = strlen(LONG_ARM), slots = (len + 12) / 13;
	u8 *entry = dir + slots * 32;
	struct program_item *list;

	memcpy(entry, dir, 32);
	memcpy(entry, "VVVFTE~1ARM", 11);
	memset(dir, 0, slots * 32);
	for (int i = 0; i < slots; i++) {
		u8 *slot = dir + (slots - i - 1) * 32;

		slot[0] = (i + 1) | (i == slots - 1 ? 0x40 : 0);
		slot[11] = 15;
		slot[13] = alias_checksum(entry);
		for (int k = 0; k < 13; k++) {
			int index = 13 * i + k;

			put16(slot + offsets[k], index <= len ? LONG_ARM[index] : 0xffff);
		}
	}
	assert(scan_programs(&list, true) == 1);
	assert(!strcmp(list[0].name, LONG_ARM));
	assert(!run_selected_program(list[0].name, true));
	free(list);
}

static void test_internal(void)
{
	struct program_item *list;
	FILE *f;
	const ulong start = 517;
	u8 *b, *root;

	disk_blocks = 6000;
	disk = calloc(disk_blocks, 512);
	assert(disk);
	make_user_disk(start);
	b = disk + start * 512;
	root = b + 43 * 512;
	memcpy(disk + 512, b, 512); /* Earlier valid BPB, wrong directory. */
	canvas = malloc(W * H * 2);
	ready = 1;
	seq = "q";
	assert(scan_programs(&list,true) == CANCEL_SEARCH && !list);
	ready = 0;
	read_error = 1;
	assert(scan_programs(&list,true) == STORAGE_ERROR);
	read_error = 0;
	root[15 * 32 + 13] ^= 1;
	assert(scan_programs(&list,true) == NO_VOLUME);
	root[15 * 32 + 13] ^= 1;
	put16(root + 512 + 26, 6000);
	assert(scan_programs(&list,true) == NO_VOLUME);
	put16(root + 512 + 26, 2);
	assert(scan_programs(&list,true) == 1 && internal.part.start == start);
	assert(!strcmp(list[0].name,"BARS.ARM") && list[0].bytes == 600);
	draw_programs(list,1,0,false,true);
	f = fopen("internal.raw","wb");
	fwrite(canvas,2,W*H,f);
	fclose(f);
	free(list);
	test_index(start);
	root[0] = 0xe5;
	assert(run_selected_program("bars.arm",true) && !internal_runs);
	root[0] = 'B';
	free(canvas);
	/* Open Bare Metal, switch to eMMC, run, switch back to SD, return. */
	test("jj\r\006\r\002qq",0);
	assert(internal_runs == 1);
	test_long_program(root + 2 * 512);
	assert(internal_runs == 2);
	free(disk);
	disk = NULL;
	disk_blocks = 2049;
	memset(&internal,0,sizeof(internal));
	puts("PASS: dynamic eMMC discovery, FAT16 aliases, fragmented file, cancel, storage switch");
}
