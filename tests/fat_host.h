/* SPDX-License-Identifier: MIT */
/* Host declarations for the U-Boot FAT driver. */
#include <ctype.h>
#include <errno.h>
#include <linux/types.h>
typedef uint32_t u32;
struct disk_partition {
	ulong start, size, blksz;
	char name[32], type[32];
	int bootable;
};
#define FS_DT_DIR 4
#define CONFIG_FS_FAT_MAX_CLUSTSIZE 65536
#define CONFIG_IS_ENABLED(x) HOST_##x
#define HOST_FAT_WRITE 1
#define IS_ENABLED(x) 0
#define __aligned(x) __attribute__((aligned(x)))
#define ALLOC_CACHE_ALIGN_BUFFER(type,name,len) type name[len] __aligned(32)
#define malloc_cache_aligned(len) memalign(32,len)
#define min(x,y) ((x)<(y)?(x):(y))
#define min_t(t,x,y) min((t)(x),(t)(y))
#define max(x,y) ((x)>(y)?(x):(y))
#define debug(...)
#define log_debug(...)
#define blk_get_if_type_name(x) "mmc"
#define dev_print(x) ((void)0)
#define part_get_info(...) (-1)
typedef unsigned long long u64;
#define cpu_to_le32(x) (x)
#define cpu_to_le16(x) (x)
#define fls(x) ((x) ? 32 - __builtin_clz(x) : 0)
#define log_err(...) fprintf(stderr, __VA_ARGS__)
#define lldiv(x,y) ((x)/(y))
#define div_u64_rem(x,y,r) (*(r)=(x)%(y),(x)/(y))
#define do_div(x,y) ({ u32 rem=(x)%(y); (x)/=(y); rem; })
static int fail_write;
static ulong blk_dwrite(struct blk_desc *d, ulong l, ulong n, const void *buf)
{
	assert(BRAIN_INTERNAL_BOOT && disk && l >= 517+3 && l+n <= 517+5000);
	if (fail_write)
		return 0;
	memcpy(disk+l*512,buf,n*512);
	return n;
}
#include "fat.inc"

static int internal_runs;
static int brain_run_internal_app(const char *path)
{
	loff_t size, got;
	u8 bytes[600] __aligned(32);

	assert(!paused && !fat_size(path,&size) && size == sizeof(bytes));
	assert(!file_fat_read_at(path,0,bytes,size,&got) && got == size);
	assert(!memcmp(bytes,"BRN1",4) && bytes[512]==0x56 && bytes[599]==0x78);
	internal_runs++;
	return 0;
}
