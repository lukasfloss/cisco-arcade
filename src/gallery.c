#include "shell.h"

// Small, live marquees. Never call a game's start/step from the library.
static void block(int x,int y,int c) {
    rect(x,y,10,10,c);
    rect(x+1,y+1,8,1,WHITE);
    rect(x+2,y+8,7,2,GRID);
}
static void art(int id,int x,int y,int c,unsigned tick) {
    int bob=(int)(tick/10%4);
    if(bob==3) bob=1;
    for(int i=0;i<18;i++) {
        int a=(i*17+2)%60-30, b=(i*i*3+i*7)%34-17;
        pixel(x+a,y+b,(i+tick/12)%8 ? GRID : DIM);
    }
    switch(id) {
    case 0:
        rect(x-22,y+5,7,7,MINT);
        rect(x-17,y+5,13,7,MINT);
        rect(x-9,y-9,7,18,MINT);
        rect(x-9,y-10,16,7,MINT);
        rect(x+3,y-13,12,12,WHITE);
        rect(x+10,y-11,2,3,NIGHT);
        rect(x+10,y-6,2,3,NIGHT);
        rect(x+15,y-8,3+bob,2,PINK);
        for(int i=0;i<4;i++) rect(x-8+i*5,y-10,2,2,CYAN);
        disk(x+20,y+7,4+bob,0x522437);
        disk(x+20,y+7,3,RED);
        pixel(x+19,y+6,WHITE);
        break;
    case 1:
        for(int j=-16;j<=14;j+=6) rect(x,y+j,1,3,GRID);
        rect(x-24,y-12+bob,5,16,c);
        rect(x+19,y-4-bob,5,16,PINK);
        for(int i=0;i<4;i++) disk(x-8+4*i,y-6+3*i-bob,i+1,i==3?WHITE:GRID);
        break;
    case 2:
        for(int i=-2;i<=1;i++) block(x+11*i,y+6,i<0?PINK:CYAN);
        block(x-22,y-5,PINK); block(x,y-5,GOLD);
        block(x-11,y-16+bob,PINK); block(x,y-16+bob,GOLD);
        break;
    case 3:
        for(int j=0;j<4;j++) {
            int dx=(int[]){1,0,1,1}[j]*12;
            int dy=(int[]){0,1,-1,1}[j]*12;
            line(x-dx,y-dy,x+dx,y+dy,GOLD);
            disk(x+dx,y+dy,2,GOLD); disk(x-dx,y-dy,2,GOLD);
        }
        disk(x,y,10,RED); disk(x,y,7,0x801f49);
        rect(x-4,y-5,4,3,WHITE); rect(x+19,y-12,2,22,WHITE);
        for(int i=0;i<9;i++)rect(x+10+i,y-8-i/2,1,i+1,c);
        break;
    case 4:
        for(int i=0;i<3;i++){
            int left=x-27+18*i, top=y-8+(i==2?-bob:0);
            rect(left,top,16,16,i==2?c:0x4774b1);
            center(left+8,top+5,i==2?"16":"8",1,i==2?NIGHT:WHITE);
        }
        break;
    case 5:
        for(int i=0;i<9;i++) {
            int a=x-15+i%3*11,b=y-15+i/3*11;
            int active=(tick/12)%9==(unsigned)i;
            rect(a,b,9,9,active ? WHITE:c);
            rect(a+2,b+2,5,5,active?PINK:0x60479b);
        }
        for(int i=-1;i<2;i+=2)
            for(int j=0;j<3;j++)
                rect(x-1+i*(20+j*4),y-6+j+bob,2,13-2*j-2*bob,MINT);
        break;
    case 6:
        for(int i=0;i<8;i++) if(i!=5)
            rect(x-25+(i%4)*13,y-14+(i/4)*8,11,6,i<4?c:GOLD);
        line(x-8,y+1,x+3,y+10,GRID);
        disk(x-1-bob,y+7-bob,3,WHITE);
        rect(x-13+bob,y+13,26,4,MINT);
        break;
    default:
        for(int i=0;i<=12;i++) {
            rect(x-i,y+2*i-13,2*i+1,2,i<8?WHITE:c);
            if(i>=8) rect(x-i+3,y+2*i-13,2*i-5,2,NIGHT);
        }
        rect(x-3,y+2,7,10,c); rect(x-1,y-4,3,6,BLUE);
        rect(x-2,y+12,5,3+bob,ORANGE); rect(x,y+12,1,4+bob,GOLD);
        for(int i=-1;i<=1;i+=2) {
            rect(x+18*i,y-12+bob,2,9,PINK); rect(x+24*i,y-2+bob,2,6,BLUE);
        }
    }
}

void gallery(unsigned timer) {
    rect(0,0,320,240,NIGHT);
    for(int i=0;i<60;i++) pixel((i*71)%320,(i*19+timer/7)%240,GRID);
    // Handheld emblem
    rect(9,12,30,13,CYAN); rect(13,9,22,19,CYAN);
    rect(11,14,26,9,NIGHT); rect(15,11,18,14,NIGHT);
    rect(14,17,7,2,WHITE); rect(16,15,2,6,WHITE);
    disk(28,19,2,PINK); disk(33,16,2,GOLD);
    label(47,12,"CISCO",2,WHITE); label(115,12,"ARCADE",2,CYAN);
    for(int i=0;i<4;i++) rect(193+i*4,22-i*3,3,4+i*3,volume>i?MINT:GRID);
    for(int i=0;i<GAMES;i++) {
        const Game *g=games[i];
        int x=9+i%4*77, y=40+i/4*73;
        int select=chosen==i;
        int color=select?g->color:GRID;
        rect(x,y,71,66,INK);
        frame(x,y,71,66,color);
        if(select) {
            frame(x-2,y-2,75,70,color);
            rect(x+1,y+1,69,46,PANEL);
            rect(x,y+47,71,19,color);
        } else rect(x+1,y+47,69,18,PANEL);
        art(i,x+35,y+24,g->color,select?timer:0);
        center(x+35,y+53,g->name,1,select?NIGHT:WHITE);
    }
    char buf[32];
    snprintf(buf,sizeof buf,"REKORD  %u",best[chosen]);
    label(10,194,storage_error?"SPEICHERFEHLER":buf,1,storage_error?RED:GOLD);
    rect(213,187,97,20,games[chosen]->color);
    center(262,194,"5  STARTEN",1,NIGHT);
    rect(9,214,301,1,GRID);
    label(10,223,"2468 AUSWAHL",1,WHITE);
    label(105,223,"# OPTIONEN",1,DIM);
    label(185,223,"0 FPS",1,DIM);
    label(242,223,"* BEENDEN",1,DIM);
}
