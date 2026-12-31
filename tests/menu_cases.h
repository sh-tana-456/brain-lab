static void test(char *s,int err,int reset,int boot){
 seq=s;resets=loads=checks=0;fail=err;
 assert(!do_brainmenu(NULL,0,0,NULL));assert(!*seq&&!paused);
 assert(resets==reset&&loads==boot);
}
int main(void){
 test("\r",0,0,0);
 test("\020\rnq",0,0,0);
 test("k\ryq",0,1,0);
 for(int i=1;i<=5;i++)test("\016\rq",i,0,0);
 test("j\rq",0,0,1);
 test("jjj\rYq",0,1,0);

 test("s\rj\r\tq",0,0,0);assert(cell_width==12);
 test("s\rj\033\tq",0,0,0);assert(cell_width==12);
 test("s\rj\r\033q",0,0,0);assert(cell_width==12);
 test("sd\tq",0,0,0);assert(cell_width==8);
 test("sj\rj\rj\rj\r\002q",0,0,0);
 assert(settings[MENU_SIZE]==0 && settings[FIRST]==2 && writes==3);
 test("sk\rj\r\006q",0,0,0);assert(writes==4 && !settings[SPLASH]);
 canvas=malloc(W*H*2);memcpy(settings,defaults,sizeof(settings));setup_io(NULL);assert(settings[FIRST]==2 && settings[MENU_SIZE]==0);
 assert(!settings[SPLASH] && reads==2 && !paused);free(canvas);
 blocked=1;test("sd\t qq",0,0,0);assert(!settings[SPLASH] && writes==4);
 blocked=0;test("sd\tq",0,0,0);assert(settings[SPLASH] && writes==5);
 canvas=malloc(W*H*2);
 settings[SPLASH]=0;setup_io(NULL);assert(settings[SPLASH] && !paused);
 memcpy(settings,defaults,sizeof(settings));
 exists=0;strcpy(legacy,"logo=0\n");setup_io(NULL);assert(!settings[SPLASH]);
 exists=1;setup_io(NULL);assert(settings[SPLASH]);
 strcpy(cfg,"[Other]\nfoo=3");free(canvas);
 test("sd\033q",0,0,0);assert(writes==5);
 test("sd\tq",0,0,0);assert(writes==6 && !strncmp(cfg,"[Brain]",7));
 canvas=malloc(W*H*2);
 strcpy(cfg,"[Brain]\nconsole_font=16x32\nui_font=16x32\nstart_item=linux\nboot_logo=disabled\n");
 setup_io(NULL);assert(settings[0]==1 && settings[1]==1 && settings[2]==2 && !settings[3]);
 int custom[]={1,0,0,0};exists=0;assert(setup_io(custom));setup_io(NULL);
 assert(!memcmp(custom,settings,sizeof(custom)));
 memcpy(settings,defaults,sizeof(settings));
 struct app_item *list;
 app_mode=1;
 assert(scan_apps(&list)==2 && !paused && !strcmp(list[0].name,"hello") && !strcmp(list[1].name,"pairs"));
 draw_apps(list,2,0,false);free(list);
 FILE *out=fopen("apps.raw","wb");fwrite(canvas,2,W*H,out);fclose(out);
 free(canvas);
 test("jj\rj\rk\rR\033q",0,0,0);assert(launches==2);
 app_mode=0;test("jj\r\rjRqq",0,0,0);
 app_mode=-1;test("jj\rRqq",0,0,0);
 app_mode=2;test("jj\rkqq",0,0,0);
 test("sjj\rjj\r\t\rqq",0,0,0);assert(settings[FIRST]==APPS);
 memcpy(settings,defaults,sizeof(settings));setup_io(NULL);assert(settings[FIRST]==APPS);
 memcpy(settings,defaults,sizeof(settings));
 canvas=malloc(W*H*2);
 paint_menu(APPS,NULL);
 FILE *f=fopen("boot.raw","wb");fwrite(canvas,2,W*H,f);fclose(f);
 settings[MENU_SIZE]=0;paint_menu(MONITOR,NULL);
 f=fopen("small.raw","wb");fwrite(canvas,2,W*H,f);fclose(f);
 settings[MENU_SIZE]=1;draw_setup(1,settings);
 f=fopen("setup.raw","wb");fwrite(canvas,2,W*H,f);fclose(f);
 draw_setup(FIRST,settings);draw_choices(FIRST,MONITOR);
 f=fopen("start.raw","wb");fwrite(canvas,2,W*H,f);fclose(f);
 draw_setup(MENU_SIZE,settings);draw_choices(MENU_SIZE,0);
 f=fopen("popup.raw","wb");fwrite(canvas,2,W*H,f);fclose(f);
 for(int i=1;i<=2;i++){
 present=i;
 assert(brain_load_logo(canvas));
 assert(canvas[240*854+100]==0xf800 && canvas[240*854+700]==0x07e0);
 }
 assert(!decode_logo(canvas,(u8*)"bad!",4));
 assert(!decode_logo(canvas,(u8*)"\xff\xd8\xff\xe0",4));
 assert(!decode_logo(canvas,(u8*)"bad!",SZ_1M+1));
 free(canvas);
 puts("PASS: Apps listing, filtering, run, cancel, refresh, paging, errors, saved selection, popup, cancel, SD error, logo save and reload, logo once, JPEG names and RGB565, missing/invalid/oversize");
}