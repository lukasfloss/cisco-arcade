#include "shell.h"

const Game *const games[GAMES] = { &snake,&rally,&blocks,&mines,&merge,&tones,&bricks,&orbit };
enum Mode mode;
int chosen, won, leave, fps, show_fps, volume=2, storage_error;
int score, ticks;
uint32_t best[GAMES];
static int stat_value, clock_ui, record;
static char stat_name[14];
static uint32_t seed;
void gallery(unsigned timer);

int rnd(int n) {
    seed ^= seed<<13; seed ^= seed>>17; seed ^= seed<<5;
    return n>1 ? (int)(seed%(unsigned)n) : 0;
}
void init_arcade(unsigned s) {
    seed=s?s:13;
    mode=LOBBY; leave=clock_ui=chosen=score=ticks=record=0;
}
void statline(const char *caption,int n) {
    snprintf(stat_name,sizeof stat_name,"%.12s",caption);
    stat_value=n;
}
void finish(int success) {
    won=success; mode=SUMMARY;
    record=(unsigned)score>best[chosen];
    if(record) best[chosen]=score;
    sound(success?990:160,230);
}
static void play(void) {
    mode=PLAY; ticks=score=record=won=0;
    statline("STUFE",1);
    silence();
    games[chosen]->start();
}
void update(unsigned p,unsigned held) {
    clock_ui=(clock_ui+1)%360000;
    if(p&END) { leave=1; return; }
    if(p&K0) show_fps=!show_fps;
    if(mode==LOBBY) {
        if(p&STAR) leave=1;
        else if(p&HASH) mode=OPTIONS;
        else if(p&ACT) play();
        else {
            int old=chosen;
            if(p&LEFT) chosen=(chosen+GAMES-1)%GAMES;
            else if(p&RIGHT) chosen=(chosen+1)%GAMES;
            else if(p&(UP|DOWN)) chosen^=4;
            if(old!=chosen) sound(350+chosen*66,50);
        }
    } else if(mode==OPTIONS) {
        if(p&(STAR|HASH|ACT)) mode=LOBBY;
        else if(p&(LEFT|RIGHT)){
            volume=(volume+((p&RIGHT)?1:4))%5;
            sound(660,95);
        }
    } else if(p&STAR) {
        mode=LOBBY; silence();
    } else if(mode==SUMMARY) {
        if(p&ACT) play();
    } else if(p&HASH || (mode==PAUSED && (p&ACT))) {
        mode=mode==PAUSED?PLAY:PAUSED;
    } else if(mode==PLAY) {
        ticks++;
        games[chosen]->step(p&0x3feu,held&0x3feu);
    }
}

static void hint(int x,int y,const char *s,int key,int fg) {
    rect(x,y-3,12,13,key);
    label(x+3,y,s,1,fg);
}
static void hud_number(int y,const char *name,int val,int accent) {
    char buf[16];
    label(229,y,name,1,DIM);
    snprintf(buf,sizeof buf,"%d",val);
    label(229,y+11,buf,strlen(buf)>6?1:2,accent);
}
static void in_game(void) {
    const Game *g=games[chosen];
    const int c=g->color;
    rect(0,0,320,240,NIGHT);
    rect(8,6,3,14,c);
    label(17,6,g->name,2,WHITE);
    frame(6,26,212,188,GRID);
    rect(X,Y,W,H,INK);
    clip_game(1);
    g->draw();
    clip_game(0);
    rect(222,26,92,188,INK);
    rect(222,26,92,2,c);
    hud_number(35,"PUNKTE",score,WHITE);
    hud_number(69,"REKORD",best[chosen],GOLD);
    hud_number(103,stat_name,stat_value,c);
    rect(229,135,78,1,GRID);
    if(mode==SUMMARY) {
        center(268,146,won?"SIEG!":"ENDE",2,won?MINT:ORANGE);
        center(268,169,record?"NEUER REKORD":"RUNDE VORBEI",1,record?GOLD:DIM);
        rect(227,185,82,20,c);
        center(268,192,"5 NOCH MAL",1,NIGHT);
    } else {
        for(int i=0;i<3;i++) label(229,145+i*15,g->hints[i],1,WHITE);
        if(mode==PAUSED) {
            rect(X+34,Y+68,140,48,NIGHT);
            frame(X+34,Y+68,140,48,c);
            center(112,Y+77,"PAUSE",2,c);
            center(112,Y+99,"5 WEITER",1,WHITE);
        }
        char buf[24];
        int secs=ticks/HZ;
        snprintf(buf,sizeof buf,"%02d:%02d",secs/60,secs%60);
        label(229,198,buf,1,DIM);
    }
    hint(8,224,"*",PANEL,WHITE); label(25,224,"MENUE",1,DIM);
    if(mode!=SUMMARY) {
        hint(86,224,"#",PANEL,WHITE);
        label(103,224,mode==PAUSED?"WEITER":"PAUSE",1,DIM);
    }
    hint(170,224,"0",PANEL,WHITE); label(187,224,"FPS",1,DIM);
    if(storage_error) label(221,224,"SPEICHERFEHLER",1,RED);
}
static void options(void) {
    rect(0,0,320,240,NIGHT);
    frame(16,23,288,196,GRID);
    rect(18,25,284,192,INK);
    center(160,37,"EINSTELLUNGEN",2,WHITE);
    label(36,74,"4  6   LAUTSTAERKE",1,CYAN);
    for(int j=0;j<4;j++) rect(160+j*29,70,25,14,j<volume?MINT:GRID);
    if(!volume) label(268,74,"AUS",1,WHITE);
    label(36,101,"0      FPS ANZEIGE",1,CYAN);
    label(160,101,show_fps?"EIN":"AUS",1,WHITE);
    rect(36,125,244,1,GRID);
    label(36,137,"2 4 6 8   STEUERKREUZ",1,WHITE);
    label(36,151,"5 ODER OK SPIEL STARTEN",1,WHITE);
    label(36,165,"ROTER HOERER BEENDET ARCADE",1,DIM);
    center(160,194,storage_error?"SPEICHERFEHLER":"5   ZURUECK",1,storage_error?RED:GOLD);
}
void render(void) {
    if(mode==LOBBY) gallery(clock_ui);
    else if(mode==OPTIONS) options();
    else in_game();
    if(show_fps) {
        char buf[20];
        if(fps>0) snprintf(buf,sizeof buf,"%d FPS",fps);
        else snprintf(buf,sizeof buf,"-- FPS");
        // Keep clear of the phone's loading spinner in the upper right.
        int x=mode==LOBBY?233:196;
        rect(x-18,7,37,13,NIGHT);
        center(x,10,buf,1,MINT);
    }
}
