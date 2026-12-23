#include "shell.h"

const Game *const games[GAMES] = {
    &snake,&rally,&blocks,&mines,&merge,&tones,&bricks,&orbit,
    &pacman,&frogger,&sokoban,&racer,&asteroids,&chess,&cables,&pktloss,&helpdesk,
    &ray3d
};
const GbcTitle gbc_titles[GBC_COUNT] = {
    { "POKEMON",      "pokemon.gbc.xz",  "pokemon",  "KRISTALL / GBC + .SAV", CYAN },
    { "MARIO DX",     "mario_dx.gbc.xz", "mario_dx", "DELUXE / GBC + .SAV",   RED },
    { "MARIO LAND 2", "mario_2.gb.xz",   "mario_2",  "6 COINS / GB + .SAV",   GOLD },
    { "PINBALL 3D",   "pinball.gbc.xz",  "pinball",  "THRILLRIDE / GBC",      LILAC },
    { "TETRIS DX",    "tetris.gbc.xz",   "tetris",   "TETRIS DX / GBC + .SAV",MINT },
};
enum Mode mode;
int chosen, won, leave, fps, show_fps, volume=2, storage_error;
int score, ticks, fd_audio, has_audio, gbc_result;
enum FdResult fd_result;
const char *fd_audio_text(void) {
    static const char *const names[]={"MUSIK + FX","NUR EFFEKTE","OHNE TON"};
    return names[fd_sound()];
}
uint32_t best[GAMES];
static int stat_value, clock_ui, record, saved_vol=2, vol_hud;
static char stat_name[14];
static uint32_t seed;
static unsigned start_key;
void gallery(unsigned timer);

int rnd(int n) {
    seed ^= seed<<13; seed ^= seed>>17; seed ^= seed<<5;
    return n>1 ? (int)(seed%(unsigned)n) : 0;
}
void init_arcade(unsigned s) {
    seed=s?s:13;
    mode=LOBBY; chosen=FREEDOOM; leave=clock_ui=score=ticks=record=0;
    fd_result=FD_DONE;
    start_key=0;
}
void statline(const char *caption,int n) {
    snprintf(stat_name,sizeof stat_name,"%.12s",caption);
    stat_value=n;
}
void finish(int success) {
    won=success; mode=SUMMARY;
    record=chosen<GAMES && (unsigned)score>best[chosen];
    if(record) best[chosen]=score;
    sound(success?990:160,230);
}
static void play(void) {
    silence();
    if(chosen==FREEDOOM) { mode=LOAD_FD; return; }
    if(is_gbc(chosen)) { mode=LOAD_GBC; return; }
    mode=PLAY; ticks=score=record=won=0;
    statline("STUFE",1);
    games[chosen]->start();
}
void update(unsigned p,unsigned held) {
    clock_ui=(clock_ui+1)%360000;
    // Holding the shortcut must not also move a piece in the new game.
    start_key &= held & ~p;
    if(p&END) { leave=1; return; }
    if(p&K0) show_fps=!show_fps;
    if(vol_hud>0) vol_hud--;
    if(p&VOL_UP) {
        if(volume<4) volume++;
        saved_vol=volume;
        vol_hud=HZ*2;
        sound(620+volume*45,55);
    } else if(p&VOL_DN) {
        if(volume>0) volume--;
        if(volume>0) { saved_vol=volume; sound(540+volume*40,55); }
        else silence();
        vol_hud=HZ*2;
    } else if(p&MUTE) {
        if(volume>0) { saved_vol=volume; volume=0; silence(); }
        else { volume=saved_vol>0?saved_vol:2; sound(660,65); }
        vol_hud=HZ*2;
    }
    if(mode==LOBBY) {
        if(p&STAR) leave=1;
        else if(p&HASH) mode=OPTIONS;
        else if(p&DIGIT) {
            int page=slot_of(chosen)/9;
            for(int i=0;i<9;i++) {
                if(p&(2u<<i)) {
                    int target=page*9+i;
                    if(target<TILES) {
                        chosen=tile_id(target);
                        start_key=p&0x3feu;
                        play();
                    }
                    break;
                }
            }
        } else if(p&ACT) { start_key=ACT; play(); }
        else {
            int pos=slot_of(chosen), page=pos/9, local=pos%9, col=local%3, row=local/3;
            int next=pos;
            if(p&LEFT) {
                if(col>0) next=pos-1;
                else {
                    int np=(page+PAGES-1)%PAGES;
                    next=np*9+row*3+2;
                    if(next>=TILES) next=TILES-1;
                }
            } else if(p&RIGHT) {
                if(col<2 && pos+1<TILES) next=pos+1;
                else {
                    int np=(page+1)%PAGES;
                    next=np*9+row*3;
                    if(next>=TILES) next=np*9;
                }
            } else if(p&UP) {
                int count=TILES-page*9; if(count>9) count=9;
                int rows=(count+2)/3;
                int nr=(row+rows-1)%rows;
                next=page*9+nr*3+col;
                if(next>=page*9+count) next=page*9+count-1;
            } else if(p&DOWN) {
                int count=TILES-page*9; if(count>9) count=9;
                int rows=(count+2)/3;
                int nr=(row+1)%rows;
                next=page*9+nr*3+col;
                if(next>=page*9+count) next=page*9+count-1;
            }
            if(pos!=next) sound(350+(next%9)*66,50);
            chosen=tile_id(next);
        }
    } else if(mode==FD_ERROR || mode==LOAD_FD || mode==GBC_ERROR || mode==LOAD_GBC) {
        if(p&(STAR|ACT)) mode=LOBBY;
    } else if(mode==OPTIONS) {
        if(p&(STAR|HASH|ACT)) mode=LOBBY;
        else if((p&(UP|DOWN)) && has_audio && volume) {
            fd_audio=(fd_audio+(p&DOWN?1:2))%3;
            sound(560,70);
        } else if(p&(LEFT|RIGHT)){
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
        games[chosen]->step(p&0x3feu,held&0x3feu&~start_key);
    }
}

void touch_tap(int tx,int ty) {
    if(tx<0 || tx>=320 || ty<0 || ty>=240) return;
    if(mode==LOBBY) {
        int page=slot_of(chosen)/9;
        for(int i=0;i<9;i++) {
            int x=9+(i%3)*103, y=30+(i/3)*60;
            if(tx>=x && tx<x+96 && ty>=y && ty<y+53) {
                int slot=page*9+i;
                if(slot<TILES) {
                    chosen=tile_id(slot);
                    start_key=0;
                    play();
                }
                return;
            }
        }
        if(ty>=205 && ty<=223) {
            if(tx>=136 && tx<188) {
                int np=(page+PAGES-1)%PAGES;
                chosen=tile_id(np*9);
                sound(420,45);
            } else if(tx>=188 && tx<242) {
                int np=(page+1)%PAGES;
                chosen=tile_id(np*9);
                sound(520,45);
            } else if(tx>=242 && tx<=315) {
                start_key=0;
                play();
            }
            return;
        }
        if(ty>=224) {
            if(tx>=90 && tx<180) { mode=OPTIONS; sound(500,45); }
            else if(tx>=180 && tx<258) { show_fps=!show_fps; sound(480,40); }
            else if(tx>=258) { leave=1; }
        }
    } else if(mode==OPTIONS) {
        if(ty>=64 && ty<=89) {
            if(tx>=156 && tx<272) {
                int v=(tx-156)/29+1;
                if(v<1) v=1;
                if(v>4) v=4;
                volume=(v==volume && v==1)?0:v;
            } else if(tx>=272 || tx<156) {
                volume=0;
            }
            sound(660,80);
        } else if(ty>=90 && ty<=111) {
            if(has_audio && volume) { fd_audio=(fd_audio+1)%3; sound(560,70); }
        } else if(ty>=112 && ty<=134) {
            show_fps=!show_fps; sound(520,50);
        } else if(ty>=175) {
            mode=LOBBY; sound(440,50);
        }
    } else if(mode==FD_ERROR || mode==GBC_ERROR) {
        mode=LOBBY; sound(440,45);
    } else if(mode==PAUSED) {
        if(ty>=216 && tx<80) { mode=LOBBY; silence(); }
        else if((tx>=42 && tx<=182 && ty>=96 && ty<=144) || (ty>=216 && tx>=80 && tx<164)) {
            mode=PLAY; sound(520,40);
        }
    } else if(mode==SUMMARY) {
        if(ty>=216 && tx<80) { mode=LOBBY; silence(); }
        else if(tx>=222 && ty>=176 && ty<=214) { play(); }
    } else if(mode==PLAY) {
        if(ty>=216) {
            if(tx<80) { mode=LOBBY; silence(); }
            else if(tx<164) { mode=PAUSED; }
            else if(tx<224) { show_fps=!show_fps; }
        }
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
    label(36,96,"2  8   DOOM",1,CYAN);
    label(160,96,fd_audio_text(),1,has_audio && volume ? WHITE : DIM);
    label(36,117,"0      FPS ANZEIGE",1,CYAN);
    label(160,117,show_fps?"EIN":"AUS",1,WHITE);
    rect(36,137,244,1,GRID);
    label(36,148,"1-9 DIREKTSTART / PFEILE + OK",1,WHITE);
    label(36,164,has_audio?"ROTER HOERER BEENDET ARCADE":"START OHNE TON / AUDIO INAKTIV",1,DIM);
    center(160,194,storage_error?"SPEICHERFEHLER":"5   ZURUECK",1,storage_error?RED:GOLD);
}
static void external(void) {
    rect(0,0,320,240,NIGHT);
    rect(31,40,258,160,INK);
    if(mode==LOAD_GBC || mode==GBC_ERROR) {
        const GbcTitle *gt = is_gbc(chosen) ? &gbc_titles[chosen - GBC_FIRST] : &gbc_titles[0];
        frame(31,40,258,160,mode==LOAD_GBC?gt->color:RED);
        center(160,64,gt->name,2,gt->color);
        if(mode==LOAD_GBC) {
            center(160,114,"WIRD GELADEN...",1,GOLD);
            center(160,142,"5=A  7=B  9=START  3=TURBO",1,WHITE);
            center(160,168,"* ODER ROT SPEICHERT + ZURUECK",1,DIM);
        } else {
            const char *why=gbc_result==10?"ROM NICHT GEFUNDEN":
                            gbc_result==127?"EMULATOR NICHT INSTALLIERT":"START FEHLGESCHLAGEN";
            center(160,118,why,1,ORANGE);
            center(160,164,"OK  ZUR SPIELEAUSWAHL",1,WHITE);
        }
        return;
    }
    frame(31,40,258,160,mode==LOAD_FD?ORANGE:RED);
    skyline(113,54,clock_ui);
    center(160,101,"DOOM",2,WHITE);
    if(mode==LOAD_FD) {
        center(160,133,fd_audio_text(),1,GOLD);
        center(160,152,"WIRD GELADEN / CA. 25 SEK.",1,WHITE);
        center(160,178,"ROTER HOERER ZUR SPIELEAUSWAHL",1,DIM);
    } else {
        const char *why=fd_result==FD_MISSING?"STARTER NICHT VERFUEGBAR":
                        fd_result==FD_BUSY?"SPIEL LAEUFT BEREITS":"START FEHLGESCHLAGEN";
        center(160,133,why,1,ORANGE);
        center(160,169,"OK  ZUR SPIELEAUSWAHL",1,WHITE);
    }
}
void render(void) {
    if(mode==LOBBY) gallery(clock_ui);
    else if(mode==OPTIONS) options();
    else if(mode==LOAD_FD || mode==FD_ERROR || mode==LOAD_GBC || mode==GBC_ERROR) external();
    else in_game();
    if(show_fps && mode!=LOAD_FD && mode!=LOAD_GBC) {
        char buf[20];
        if(fps>0) snprintf(buf,sizeof buf,"%d FPS",fps);
        else snprintf(buf,sizeof buf,"-- FPS");
        // Keep clear of the phone's loading spinner in the upper right.
        int x=mode==LOBBY?233:196;
        rect(x-18,7,37,13,NIGHT);
        center(x,10,buf,1,MINT);
    }
    if(vol_hud>0 && mode!=LOAD_FD && mode!=LOAD_GBC) {
        rect(116,5,88,16,NIGHT);
        frame(116,5,88,16,volume?MINT:RED);
        if(!volume) {
            center(160,10,"MUTE",1,RED);
        } else {
            label(122,10,"VOL",1,WHITE);
            for(int j=0;j<4;j++) rect(145+j*14,9,11,8,j<volume?MINT:GRID);
        }
    }
}
