/* SPDX-License-Identifier: MIT */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MX28_PAD_SSP2_SS2__GPIO_2_21 21
#define CMD_RET_SUCCESS 0
#define U_BOOT_CMD(...)
struct cmd_tbl {int x;};
static char *seq;
static int resets,paused;
static int mock_key(void){assert(*seq);return *seq++;}
#define getchar mock_key
static void video_clear(void){}
static void video_position_cursor(int a,int b){}
static void mdelay(int a){}
static void gpio_direction_output(int g,int v){}
static char *env_get(char *s){return "serial,brainkbd";}
static int env_set(char *s,char *v){paused=!strcmp(v,"serial");return 0;}
static int launches;
static int run_command(char *s,int f){
 if(!strcmp(s,"reset")){resets++;return 0;}
 assert(0 && "unexpected command");
 return 1;
}
#define CMD_RET_FAILURE 1
#include <stdint.h>
#include <stdbool.h>
typedef uint16_t u16;
typedef uint8_t u8;
#define __maybe_unused
static u16 lcd[480*854];
static int flips;
static int brain_blit(const u16 *p, unsigned y, unsigned n){
 assert(y+n<=480);
 memcpy(lcd+y*854,p+y*854,854*n*2);
 flips++;
 if (y==0 && n==480 && flips==1){
 FILE *f=fopen("builtin.raw","wb");
 fwrite(p,2,854*480,f);
 fclose(f);
 }
 if(n==344 || n==376){
 static int part;
 if(++part) assert(!memcmp(lcd,p,sizeof lcd));
}
 return 0;
}


#define FS_DT_REG 8
struct fs_dir_stream { int i; };
struct fs_dirent { int type; long size; char name[256]; };
static int program_mode;
#define LONG_ARM "VVVF test_2027.01.01 - release version.ARM"
static const char *sd_program = "bars.arm";
static struct fs_dir_stream stream;
static struct fs_dir_stream *fs_opendir(const char *s){
 assert(paused && !strcmp(s,"/")); stream.i=0; return program_mode<0 ? NULL:&stream;
}
static struct fs_dirent *fs_readdir(struct fs_dir_stream *d){
 static struct fs_dirent files[]={{8,3976,"SCOPE.ARM"},{8,10,"boot.ini"},{8,1,"x;bad.arm"},{4,1,"dir.arm"},{8,242,"bars.arm"},{8,12,"123456789.arm"},{8,512,"EDSA3EXE.BIN"},{8,8,"old.app"}};
 static struct fs_dirent tmp;
 assert(paused);
 static struct fs_dirent more[]={{8,12,"vvvf-irq.arm"},{8,12,LONG_ARM},{8,8,".arm"},{8,8,"bad.arm.bak"}};
 if(program_mode==3 && d->i<4) return &more[d->i++];
 if (program_mode==2 && d->i<32){tmp.type=8;sprintf(tmp.name,"z%02d.arm",d->i++);return &tmp;}
 return program_mode==1 && d->i<8 ? &files[d->i++] : NULL;
}
static void fs_closedir(struct fs_dir_stream *dir){assert(paused);}
static int cell_width;
static void brain_set_font(int w){cell_width=w;}
#define SZ_1M 1048576
#define ARCH_DMA_MINALIGN 32
#define FS_TYPE_FAT 1
#define ALIGN(n,a) (((n)+(a)-1)&~((a)-1))
#include <malloc.h>
#include "tjpgd.h"
static int present,reads,exists,blocked,writes;
static char cfg[1024];
static char diag[16384];
static int fs_write(const char *n,ulong addr,loff_t off,loff_t len,loff_t *got){
 if(!strcmp(n,"DIAG.TXT")){assert(paused && len<sizeof(diag));memcpy(diag,(void*)addr,len);diag[len]=0;*got=len;return 0;}
 assert(paused && !strcmp(n,"BRNSETUP.INI") && len<1024);
 if(blocked)return 1;
 memcpy(cfg,(void*)addr,len);cfg[len]=0;exists=1;writes++;*got=len;return 0;
}
static unsigned long get_timer(unsigned long base){ static unsigned long t;return (t+=5)-base; }
static int ready;
static int tstc(void){return ready;}
static int sd_probes, allow_probe;
static int fs_set_blk_dev(const char *bus,const char *dev,int type){
 assert(!BRAIN_INTERNAL_BOOT || allow_probe);
 sd_probes++;
 assert(!strcmp(bus,"mmc")&&!strcmp(dev,"1:1")&&type==1);return 0;
}
#define BRAIN_MENU_HOST 1
static u8 binary[2097152] __attribute__((aligned(32)));
#define BINARY_BASE ((ulong)binary)
static int internal_runs;
static int sd_length = 12, short_read;
static void jump_binary(ulong address, ulong size)
{
 assert(!paused && address==BINARY_BASE);
 if(size == 600) {
  assert(!memcmp(binary,"CODE",4) && binary[512]==0x56 && binary[599]==0x78);
  internal_runs++;
 } else {
  assert(size==12 && binary[0]==42);
  launches++;
 }
}
static int fs_size(const char *name,loff_t *size){
 if(!strcmp(name,sd_program) || !strcmp(name,"SCOPE.ARM")){assert(paused);*size=sd_length;return 0;}
 if(!strcmp(name,"boot_2.cmd")){*size=5;return 0;}
 if(!strcmp(name,"DIAG.TXT")){assert(paused);*size=strlen(diag);return !*size;}
 if(!strcmp(name,"BRNSETUP.INI")){*size=strlen(cfg);return !exists;}
 reads++;
 if(!present || strcmp(name,present==1?"logo.jpg":"logo.jpeg"))return 1;
 FILE *f=fopen("fixture.jpg","rb");assert(f); fseek(f,0,SEEK_END);*size=ftell(f);fclose(f);return 0;
}
static int fs_read(const char *name,ulong addr,loff_t off,loff_t n,loff_t *got){
 if(!strcmp(name,sd_program) || !strcmp(name,"SCOPE.ARM")){assert(paused && addr==BINARY_BASE && n==12);binary[0]=42;*got=n-short_read;return 0;}
 if(!strcmp(name,"boot_2.cmd")){assert(paused);memcpy((void*)addr,"reset",5);*got=5;return 0;}
 if(!strcmp(name,"DIAG.TXT")){assert(paused);memcpy((void*)addr,diag,n);*got=n;return 0;}
 if(!strcmp(name,"BRNSETUP.INI")){memcpy((void*)addr,cfg,n);*got=n;return 0;}
 FILE *f=fopen("fixture.jpg","rb");*got=fread((void*)addr,1,n,f);fclose(f);return 0;
}

#define DECLARE_GLOBAL_DATA_PTR
#define U_BOOT_VERSION_STRING "U-Boot (host test)"
#define MXC_ARM_CLK 0
#define MXC_AHB_CLK 1
static unsigned mxc_get_clock(int id){return id?151000000:454000000;}
static struct {unsigned long ram_size;} sim_gd={128UL<<20}, *gd=&sim_gd;
static u8 *disk;
static ulong disk_blocks=2049;
struct mmc {int has_init; unsigned long long capacity_user;};
static struct mmc *find_mmc_device(int dev){
 static struct mmc devices[2]={{0,0},{1,1920ULL<<20}};
 return &devices[dev];
}

#define CONFIG_SYS_CBSIZE 256
struct blk_desc {ulong hwpart, blksz, lba; int devnum;};
static int mmc_init(struct mmc *m){assert(m==find_mmc_device(0));m->capacity_user=disk_blocks*512;return 0;}
static struct blk_desc *mmc_get_blk_desc(struct mmc *m){
 static struct blk_desc d={0,512,2049};d.lba=disk_blocks;return &d;
}
static int read_error;
static ulong sectors_read;
static ulong blk_dread(struct blk_desc *d,ulong l,ulong n,u8 *buf){
 assert(l+n<=disk_blocks && n<=256);
 sectors_read+=n;
 if(read_error)return 0;
 if(disk){memcpy(buf,disk+l*512,n*512);return n;}
 memset(buf,0,n*512);
 if(!l){buf[510]=85;buf[511]=170;buf[450]=11;buf[458]=1;}
 else if(l==2048) memcpy(buf+64,"ECEC",4);
 return n;
}

#include "fat_host.h"
