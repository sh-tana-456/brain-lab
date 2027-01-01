/* SPDX-License-Identifier: MIT */
/* Signal Pairs: steer a linked pair and connect three equal symbols. */
#include "brain_api.h"
enum { W=854, H=480, COLS=7, ROWS=12, CELL=36 };
static unsigned short pixels[W*H];
static unsigned char grid[ROWS][COLS];
static unsigned seed, score;
static int x,y,dir,a,b;
static const int dx[]={1,0,-1,0}, dy[]={0,1,0,-1};

static int symbol(void)
{
    seed = 1664525u * seed + 1013904223u;
    return 1 + (seed >> 30);
}

static int empty(int i,int j)
{
    return (unsigned)i<COLS && (unsigned)j<ROWS && !grid[j][i];
}

static int fits(int i,int j,int d)
{
    return empty(i,j) && empty(i+dx[d],j+dy[d]);
}

static int spawn(void)
{
    x=3; y=0; dir=0;
    a=symbol(); b=symbol();
    return fits(x,y,dir);
}

static void settle(void)
{
    for (unsigned chain=1;;chain++) {
        unsigned char remove[ROWS][COLS]={0};
        for (int i=0;i<COLS;i++) {
            int dest=ROWS;
            for (int j=ROWS-1;j>=0;j--)
                if (grid[j][i]) grid[--dest][i]=grid[j][i];
            while (dest) grid[--dest][i]=0;
        }
        unsigned count=0;
        for (int j=0;j<ROWS;j++) for (int i=0;i<COLS;i++) {
            int c=grid[j][i];
            if (!c) continue;
            if (i>=2 && grid[j][i-1]==c && grid[j][i-2]==c)
                remove[j][i]=remove[j][i-1]=remove[j][i-2]=1;
            if (j>=2 && grid[j-1][i]==c && grid[j-2][i]==c)
                remove[j][i]=remove[j-1][i]=remove[j-2][i]=1;
        }
        for (int j=0;j<ROWS;j++) for (int i=0;i<COLS;i++)
            if (remove[j][i]) { grid[j][i]=0; count++; }
        if (!count) return;
        score+=count*chain;
    }
}

static void rect(int i,int j,int w,int h,unsigned short c)
{
    for (int v=j;v<j+h;v++) for (int u=i;u<i+w;u++) pixels[v*W+u]=c;
}

static void tile(int i,int j,int c)
{
    static const unsigned short color[]={0x192a,0xff06,0x3ebd,0xf2ad,0x9ef0};
    int l=301+i*CELL,t=24+j*CELL;
    rect(l+1,t+1,34,34,color[c]);
    if (!c) return;
    rect(l+4,t+3,28,2,0xffff);
    for (int k=0;k<c;k++) rect(l+18-3*c+6*k,t+13,4,11,0x1086);
}

/* Minimal 3x5 glyphs, one row per octal digit. */
static void text(int l,int t,int scale,const char *s,unsigned short color)
{
    static const unsigned short glyph[128]={
        ['0']=075557,['1']=026227,['2']=071747,['3']=071717,['4']=055711,
        ['5']=074717,['6']=074757,['7']=071111,['8']=075757,['9']=075717,
        ['A']=025755,['B']=065656,['C']=074447,['D']=065556,['E']=074647,
        ['F']=074644,['G']=074557,['H']=055755,['I']=072227,['J']=011157,
        ['K']=055655,['L']=044447,['M']=057755,['N']=057775,['O']=075557,
        ['P']=075744,['Q']=075571,['R']=065655,['S']=074717,['T']=072222,
        ['U']=055557,['V']=055552,['W']=055775,['X']=055255,['Y']=055222,
        ['Z']=071247
    };
    for (;*s;s++,l+=4*scale)
        for (int k=0;k<15;k++)
            if (glyph[(unsigned char)*s] & (1u<<(14-k)))
                rect(l+k%3*scale,t+k/3*scale,scale,scale,color);
}

static void draw(int over)
{
    char digits[7]={0};
    unsigned n=score;
    for (int i=5;i>=0;i--) { digits[i]='0'+n%10; n/=10; }
    rect(0,0,W,H,0x0805);
    text(32,80,9,"SIGNAL",0x3ebd);
    text(32,137,9,"PAIRS",0xffff);
    text(32,265,4,"SCORE",0x9ef0);
    text(32,304,9,digits,0xffff);
    text(590,80,5,"MATCH 3",0xff06);
    text(590,148,4,"LEFT RIGHT",0xffff);
    text(590,186,4,"UP TURN",0xffff);
    text(590,224,4,"DOWN STEP",0xffff);
    text(590,262,4,"SPACE DROP",0xffff);
    text(590,350,4,"R RESTART",0x9ef0);
    text(590,388,4,"Q EXIT",0x9ef0);
    for (int j=0;j<ROWS;j++) for (int i=0;i<COLS;i++) tile(i,j,grid[j][i]);
    if (over) {
        rect(301,202,252,64,0x0805);
        text(321,219,6,"GAME OVER",0xf2ad);
    } else {
        tile(x,y,a); tile(x+dx[dir],y+dy[dir],b);
    }
}

int app_main(const struct brain_api *api)
{
    if (api->width!=W || api->height!=H) return 1;
    seed=api->millis(0);
restart:
    for (int j=0;j<ROWS;j++) for (int i=0;i<COLS;i++) grid[j][i]=0;
    score=0;
    int over=!spawn(), dirty=1;
    unsigned long last=api->millis(0);
    for (;;) {
        if (dirty) {
            draw(over);
            if (api->present(pixels,0,H)) return 2;
            dirty=0;
        }
        api->delay_us(5000);
        int key=api->key();
        if (key=='q'||key=='Q'||key==27) return 0;
        if (key=='r'||key=='R') goto restart;
        if (over) continue;
        if (key==2 && fits(x-1,y,dir)) { x--; dirty=1; }
        if (key==6 && fits(x+1,y,dir)) { x++; dirty=1; }
        if (key==16 && fits(x,y,(dir+1)%4)) { dir=(dir+1)%4; dirty=1; }
        if (key==' ') while (fits(x,y+1,dir)) y++;
        if (key==14 || key==' ' || api->millis(last)>=650) {
            if (fits(x,y+1,dir)) y++;
            else {
                grid[y][x]=a;
                grid[y+dy[dir]][x+dx[dir]]=b;
                settle();
                over=!spawn();
            }
            last=api->millis(0);
            dirty=1;
        }
    }
}
