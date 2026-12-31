#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MX28_PAD_SSP2_SS2__GPIO_2_21 21
#define CMD_RET_SUCCESS 0
#define U_BOOT_CMD(...)
struct cmd_tbl {int x;};
static char *seq;
static int resets,loads,fail,checks,paused;
static int key(void){assert(*seq);return *seq++;}
#define getchar key
static void video_clear(void){}
static void video_position_cursor(int a,int b){}
static void mdelay(int a){}
static void gpio_direction_input(int g){}
static void gpio_direction_output(int g,int v){}
static char *env_get(char *s){return "serial,brainkbd";}
static int env_set(char *s,char *v){paused=!strcmp(v,"serial");return 0;}
static int launches;
static int run_command(char *s,int f){
 if (!strncmp(s,"app ",4)) {assert(!paused); launches++; assert(!strcmp(s,"app pairs") || !strcmp(s,"app hello"));return launches==1;}
 if(!strcmp(s,"reset")){resets++;return 0;}
 assert(paused);
 if(!strcmp(s,"run mmcboot")){loads++;return 1;}
 return ++checks==fail;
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
static int app_mode;
static struct fs_dir_stream stream;
static struct fs_dir_stream *fs_opendir(const char *s){
 assert(paused && !strcmp(s,"/")); stream.i=0; return app_mode<0 ? NULL:&stream;
}
static struct fs_dirent *fs_readdir(struct fs_dir_stream *d){
 static struct fs_dirent files[]={{8,3976,"PAIRS.APP"},{8,10,"boot.ini"},{8,1,"x;bad.app"},{4,1,"dir.app"},{8,242,"hello.app"},{8,12,"123456789.app"}};
 static struct fs_dirent tmp;
 assert(paused);
 if (app_mode==2 && d->i<32){tmp.type=8;sprintf(tmp.name,"z%02d.app",d->i++);return &tmp;}
 return app_mode==1 && d->i<6 ? &files[d->i++] : NULL;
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
static char cfg[1024],legacy[8];
static int fs_exists(const char *n){return exists;}
static int fs_write(const char *n,ulong addr,loff_t off,loff_t len,loff_t *got){
 assert(paused && !strcmp(n,"BRNSETUP.INI") && len<1024);
 if(blocked)return 1;
 memcpy(cfg,(void*)addr,len);cfg[len]=0;exists=1;writes++;*got=len;return 0;
}
static unsigned long get_timer(unsigned long base){ static unsigned long t;return (t+=5)-base; }
static int tstc(void){return 0;}
static int fs_set_blk_dev(const char *bus,const char *dev,int type){
 assert(!strcmp(bus,"mmc")&&!strcmp(dev,"1:1")&&type==1);return 0;
}
static int fs_size(const char *name,loff_t *size){
 if(!strcmp(name,"BRNSETUP.INI")){*size=strlen(cfg);return 0;}
 if(!strcmp(name,"sh3logo.cfg")){*size=strlen(legacy);return 0;}
 reads++;
 if(!present || strcmp(name,present==1?"logo.jpg":"logo.jpeg"))return 1;
 FILE *f=fopen("fixture.jpg","rb");assert(f); fseek(f,0,SEEK_END);*size=ftell(f);fclose(f);return 0;
}
static int fs_read(const char *name,ulong addr,loff_t off,loff_t n,loff_t *got){
 if(!strcmp(name,"BRNSETUP.INI")||!strncmp(name,"sh3",3)){memcpy((void*)addr,name[0]=='B'?cfg:legacy,n);*got=n;return 0;}
 FILE *f=fopen("fixture.jpg","rb");*got=fread((void*)addr,1,n,f);fclose(f);return 0;
}
