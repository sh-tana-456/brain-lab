/* SPDX-License-Identifier: MIT */
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include "../apps/pairs/main.c"

static unsigned ticks, frames, index_key;
static unsigned long clock_ms(unsigned long base) { return ticks-base; }
static void delay(unsigned long us) { ticks+=us/1000; }
static int next_key(void)
{
    static const int keys[]={2,6,16,14,' ','r','q'};
    return index_key<7 ? keys[index_key++] : 'q';
}
static int present(const unsigned short *p,unsigned row,unsigned rows)
{
    assert(p==pixels && row==0 && rows==H);
    frames++;
    return 0;
}
int main(void)
{
    struct brain_api api={1,NULL,next_key,clock_ms,delay,present,W,H};
    assert(app_main(&api)==0 && frames==7);
    assert(!fits(-1,1,0) && !fits(6,2,0) && !fits(2,11,1));
    grid[11][0]=grid[11][1]=grid[11][2]=1;
    grid[10][0]=grid[11][3]=grid[11][4]=2;
    settle();
    assert(score==3 && grid[11][0]==2);
    memset(grid,0,sizeof grid);
    score=0;
    grid[11][0]=grid[10][0]=grid[9][0]=1;
    grid[8][0]=grid[11][1]=grid[11][2]=2;
    settle();
    assert(score==9 && !grid[11][0]);
    grid[0][3]=1; assert(!spawn()); draw(1);
    memset(grid,0,sizeof grid);
    seed=17; score=0;
    for (int k=0;k<9;k++) {
        assert(spawn()); x=(k*3)%6;
        while(fits(x,y+1,dir)) y++;
        grid[y][x]=a; grid[y][x+1]=b; settle();
    }
    assert(spawn()); y=4; draw(0);
    FILE *f=fopen("build/pairs.raw","wb"); assert(f);
    assert(fwrite(pixels,2,W*H,f)==W*H); fclose(f);
    puts("PASS controls, restart, exit, boundaries, gravity, chains, game over");
}
