/* SPDX-License-Identifier: MIT */
/* Exercise the firmware commands with a memory-backed SD and console. */
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <malloc.h>
#define CONFIG_CONSOLE_RECORD_OUT_SIZE 65536
#define U_BOOT_CMD(...)
#define CMD_RET_FAILURE 1
#define CMD_RET_SUCCESS 0
#define GD_FLG_RECORD 1
#define ARCH_DMA_MINALIGN 32
#define ALIGN(n,a) (((n)+(a)-1)&~((a)-1))
#define MX28_PAD_SSP2_SS2__GPIO_2_21 21
#define FS_TYPE_FAT 1
struct cmd_tbl;
struct membuff { const char *start; };
static struct {struct membuff console_in,console_out; int flags;} state,*gd=&state;
static int paused,blocked,pin;
static void console_record_reset_enable(void){gd->flags=1;}
static int membuff_avail(struct membuff *m){return strlen(m->start);}
static int membuff_get(struct membuff *m,char *p,int n){memcpy(p,m->start,n);return n;}
static const char *env_get(const char *n){return "serial,brainkbd";}
static int env_set(const char *n,const char *v){paused=!strcmp(v,"serial");return 0;}
static void gpio_direction_output(int i,int val){assert(paused && i==21 && !val);pin=1;}
static void gpio_direction_input(int i){pin=0;}
static void mdelay(int n){}
static int fs_set_blk_dev(const char *bus,const char *dev,int type){
 assert(paused && pin && !strcmp(bus,"mmc") && !strcmp(dev,"1:1"));return 0;
}
static int fs_exists(const char *name){return strcmp(name,"LOG002.TXT")!=0;}
static int fs_write(const char *name,ulong data,loff_t off,loff_t n,loff_t *got){
 assert(!strcmp(name,"LOG002.TXT") && n==5 && !memcmp((void *)data,"hello",5));
 *got=blocked?0:n;return 0;
}
#include "log_cmd.inc"
int main(void){
 gd->console_in.start="";gd->console_out.start="hello";
 assert(do_logsave(NULL,0,1,NULL));
 assert(!do_logstart(NULL,0,1,NULL));
 blocked=1;
 assert(do_logsave(NULL,0,1,NULL) && gd->flags && !paused && !pin);
 blocked=0;
 assert(!do_logsave(NULL,0,1,NULL) && !gd->flags && !paused && !pin);
 puts("PASS log retry and file numbering");
}
