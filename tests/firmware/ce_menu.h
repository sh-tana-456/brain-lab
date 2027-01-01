/* SPDX-License-Identifier: MIT */
static void test(char *s, int reset)
{
	seq = s;
	assert(!do_brainmenu(NULL,0,0,NULL));
	assert(!*seq && !paused && resets == reset);
}
#include "internal_cases.h"
static void install_loader(ulong start)
{
	static const int offsets[] = {1,3,5,7,9,14,16,18,20,22,24,28,30};
	u8 *fat = disk + (start+3)*512;
	u8 *dir = disk + (start+45)*512;
	u8 *lfn = dir+32, *entry = dir+64, *loader = dir+6*512;
	int i;

	for (i=8; i<=9; i++)
		put16(fat+i*2,0xffff);
	memcpy(fat+20*512,fat,20*512);
	memcpy(entry,"BRAINL~1   ",11);
	entry[11]=0x10;
	put16(entry+26,8);
	lfn[0]=0x41;
	lfn[11]=15;
	lfn[13]=alias_checksum(entry);
	for (i=0; i<13; i++)
		put16(lfn+offsets[i],i<10 ? "BrainLILO"[i] : 0xffff);
	memcpy(loader,"U-BOOT  BIN",11);
	loader[11]=32;
	put16(loader+26,9);
	put16(loader+28,4);
}

int main(void)
{
	disk_blocks = 6000;
	disk = calloc(disk_blocks, 512);
	assert(disk);
	make_user_disk(517);
	install_loader(517);
	/* Boot, simulate an internal program launch without SD. */
	test("jj\r\rqq", 0);
	assert(internal_runs == 1 && !launches);
	find_mmc_device(1)->has_init = 0;
	test("jj\r\t\r\t\tqq", 0);
	assert(!sd_probes);
	allow_probe = 1;
	program_mode = -1;
	test("jj\r\tRqq", 0);
	assert(sd_probes == 1);
	find_mmc_device(1)->has_init = 1;
	test("jj\r\tqq", 0);
	assert(sd_probes == 1);
	program_mode = 1;
	test("jj\r\tr\t\tqq", 0);
	assert(sd_probes == 3);
	allow_probe = 0;
	puts("PASS: SD probe only on R when uninitialized or after failure");
	test("s\rj\r\002q", 0);
	assert(!writes && !reads && cell_width == 12);
	settings = defaults;
	assert(internal_setup(NULL) && settings.option[TEXT_SIZE] == 1);
	settings.option[STARTUP_SCRIPT] = 1;
	strcpy(settings.filename, "CUSTOM.CMD");
	assert(internal_setup(&settings));
	loff_t written;
	strcpy(filebuf, "echo check");
	assert(!file_fat_write("\x83\x41\x83\x76\x83\x8a/BrainLILO/CUSTOM.CMD",
			       filebuf, 0, 10, &written) && written == 10);
	canvas = malloc(W * H * sizeof(*canvas));
	memset(&internal, 0, sizeof(internal));
	assert(internal_setup(NULL) && boot_script && !strcmp(boot_script, "echo check"));
	free(canvas);
	canvas = NULL;
	free(boot_script);
	boot_script = NULL;
	assert(internal_setup(&defaults));
	assert(internal_setup(NULL) && same_setup(&settings,&defaults));
	fail_write = 1;
	assert(!internal_setup(&defaults));
	assert(!reads && !writes);
	free(disk);
	puts("PASS: internal boot menu, program launch and FAT settings without SD");
}
