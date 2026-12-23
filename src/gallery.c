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
    case 7:
        for(int i=0;i<=12;i++) {
            rect(x-i,y+2*i-13,2*i+1,2,i<8?WHITE:c);
            if(i>=8) rect(x-i+3,y+2*i-13,2*i-5,2,NIGHT);
        }
        rect(x-3,y+2,7,10,c); rect(x-1,y-4,3,6,BLUE);
        rect(x-2,y+12,5,3+bob,ORANGE); rect(x,y+12,1,4+bob,GOLD);
        for(int i=-1;i<=1;i+=2) {
            rect(x+18*i,y-12+bob,2,9,PINK); rect(x+24*i,y-2+bob,2,6,BLUE);
        }
        break;
    case 8: // Mampfer (Pac-Man)
        disk(x-12,y,10,GOLD);
        for(int i=0;i<9;i++) rect(x-12+i,y-(i+bob)/2,3,i+bob+1,0x102544);
        disk(x+6,y,2,WHITE); disk(x+15,y,2,WHITE);
        disk(x+24,y-2+bob,6,RED); rect(x+18,y-2+bob,13,8,RED);
        pixel(x+21,y-3+bob,WHITE); pixel(x+26,y-3+bob,WHITE);
        break;
    case 9: // Fluss-Sprint (Frogger)
        rect(x-30,y-14,60,11,0x164270); rect(x-22+bob*2,y-12,24,7,ORANGE);
        rect(x-30,y+2,60,11,0x252d3c); rect(x+2-bob*2,y+4,16,7,RED);
        disk(x-10,y+13-bob,4,LIME); pixel(x-12,y+11-bob,WHITE); pixel(x-8,y+11-bob,WHITE);
        break;
    case 10: // Lagermeister (Sokoban)
        block(x-18,y-6,ORANGE); block(x-4+bob,y-6,GOLD);
        frame(x+14,y-6,10,10,MINT); disk(x+19,y-1,2,MINT);
        disk(x-25,y-1,4,CYAN);
        break;
    case 11: // Turbo-Spur (OutRun Racer)
        for(int i=0;i<16;i++) rect(x-6-i*2,y-10+i*2,12+i*4,2,i%2?0x2d3a4e:0x36455d);
        rect(x-1,y-8+bob,2,18,GOLD);
        rect(x-8+bob,y+5,16,8,RED); rect(x-5+bob,y+2,10,4,CYAN);
        break;
    case 12: // Raumfels (Asteroids)
        line(x-16,y-6,x-4,y,WHITE); line(x-4,y,x-16,y+6,WHITE); line(x-16,y-6,x-13,y,CYAN);
        disk(x+12,y-4+bob,9,DIM); disk(x+10,y-6+bob,3,INK);
        disk(x+22,y+8-bob,5,ORANGE);
        break;
    case 13: // Mini-Schach
        for(int i=0;i<4;i++) for(int j=0;j<3;j++)
            rect(x-24+i*12,y-14+j*10,12,10,(i+j)%2?0x263954:0x435d80);
        disk(x-12,y-8,4,WHITE); rect(x-16,y-4,9,10,WHITE);
        disk(x+12,y-6+bob,4,GOLD); rect(x+8,y-2+bob,9,10,GOLD);
        break;
    case 14: // Cable Chaos
        rect(x-22,y-2,44,4,CYAN); rect(x-2,y-14,4,28,MINT);
        disk(x,y,5+bob/2,GOLD);
        rect(x-26,y-6,8,12,BLUE); rect(x+18,y-6,8,12,MINT);
        break;
    case 15: // Packet Loss
        frame(x-26,y-13,52,26,GRID);
        rect(x-8,y-12,4,16,RED); rect(x+8,y-4,4,16,RED);
        rect(x-20+bob*3,y-3,8,6,CYAN); disk(x+20,y,4,MINT);
        break;
    case 16: // Helpdesk Panic
        for(int i=0;i<3;i++) {
            int col=(i==(int)((tick/14)%3))?RED:PANEL;
            rect(x-24+i*18,y-10,14,20,col);
            rect(x-21+i*18,y-7,8,3,WHITE);
            rect(x-21+i*18,y+2,8,2,MINT);
        }
        break;
    default: // Serverraum 3D (Raycaster)
        rect(x-30,y-16,60,16,0x182438); rect(x-30,y,60,16,0x252d3c);
        for(int i=0;i<6;i++) {
            int w=4, h=26-i*3;
            rect(x-28+i*4,y-h/2,w-1,h,i%2?BLUE:CYAN);
            rect(x+24-i*4,y-h/2,w-1,h,i%2?ORANGE:RED);
        }
        rect(x-5,y-6,10,12,MINT);
        break;
    }
}

// Numbering and focus follow the physical 3 x 3 keypad.
static void tile(int local,int slot,unsigned timer) {
    int x=9+local%3*103, y=30+local/3*60;
    if(slot>=TILES) {
        rect(x,y,96,53,0x0b1426);
        frame(x,y,96,53,0x1c2b42);
        return;
    }
    int id=tile_id(slot), selected=chosen==id;
    const Game *g=(id==FREEDOOM || is_gbc(id))?NULL:games[id];
    const GbcTitle *gt=is_gbc(id)?&gbc_titles[id-GBC_FIRST]:NULL;
    int accent=g?g->color:(gt?gt->color:ORANGE);
    const char *name=g?g->name:(gt?gt->name:"DOOM");
    unsigned t=selected?timer:0;
    int edge=selected?accent:0x344961;
    rect(x,y+3,96,53,0x040a18);
    rect(x,y,96,53,INK);
    if(selected){
        frame(x-2,y-2,100,57,accent);
        frame(x-1,y-1,98,55,accent);
    }
    if(id==FREEDOOM)skyline(x+1,y+1,t);
    else if(gt) {
        int gi=id-GBC_FIRST, bob=(int)(t/10%4); if(bob==3)bob=1;
        static const int gbg[GBC_COUNT]={0x0e2a45,0x3a1822,0x362a14,0x23173c,0x103032};
        rect(x+1,y+1,94,37,gbg[gi]);
        int cx=x+48, cy=y+19;
        if(gi==0) { // Pokemon: Pokeball + crystal sparkle
            disk(cx,cy,13,RED);
            rect(cx-13,cy,27,14,gbg[gi]);
            disk(cx,cy,13,WHITE);
            for(int dy=-13;dy<0;dy++) {
                int w=0; while(w*w+dy*dy<=169) w++;
                rect(cx-w+1,cy+dy,2*w-1,1,RED);
            }
            rect(cx-13,cy-1,27,3,NIGHT);
            disk(cx,cy,4,NIGHT); disk(cx,cy,2,WHITE);
            pixel(cx-24,cy-8+bob,CYAN); pixel(cx+24,cy+6-bob,GOLD);
        } else if(gi==1) { // Mario DX: Question block + red cap/mushroom
            rect(cx-24,cy-8-bob,16,16,GOLD); frame(cx-24,cy-8-bob,16,16,ORANGE);
            center(cx-16,cy-4-bob,"?",1,NIGHT);
            disk(cx+14,cy-3,10,RED); rect(cx+4,cy-1,21,11,gbg[gi]);
            rect(cx+9,cy-1,11,9,WHITE);
            disk(cx+10,cy-7,2,WHITE); disk(cx+18,cy-7,2,WHITE);
            pixel(cx+12,cy+2,NIGHT); pixel(cx+16,cy+2,NIGHT);
        } else if(gi==2) { // Mario Land 2: 6 Golden Coins
            for(int i=0;i<3;i++) {
                int mx=cx-20+i*20, my=cy+(i==1?-bob:bob/2);
                disk(mx,my,8,GOLD); disk(mx,my,6,ORANGE);
                rect(mx-1,my-4,3,8,GOLD);
            }
        } else if(gi==3) { // Pinball 3D: Table, bumpers, flippers, silver ball
            frame(cx-26,cy-14,52,28,LILAC);
            disk(cx-12,cy-6,5,PINK); disk(cx+12,cy-6,5,CYAN);
            disk(cx,cy-1+bob,4,GOLD);
            disk(cx-4+bob*3,cy+5-bob,3,WHITE);
            line(cx-18,cy+9,cx-4,cy+12,MINT);
            line(cx+18,cy+9,cx+4,cy+12,MINT);
        } else { // Tetris DX: Colorful falling tetrominoes
            // L-piece bottom left (orange)
            block(cx-26,cy+5,ORANGE); block(cx-16,cy+5,ORANGE); block(cx-6,cy+5,ORANGE); block(cx-26,cy-5,ORANGE);
            // I-bar bottom right (cyan)
            block(cx+6,cy+5,CYAN); block(cx+16,cy+5,CYAN);
            // Falling T-piece center (pink/lilac)
            block(cx-6,cy-15+bob,PINK); block(cx+4,cy-15+bob,PINK); block(cx+14,cy-15+bob,PINK); block(cx+4,cy-5+bob,PINK);
        }
    }
    else {
        static const int tones[GAMES]={
            0x0d3535,0x102e4c,0x382048,0x35263c,0x363049,0x22245a,0x312138,0x211c49,
            0x102544,0x10332b,0x36271d,0x2c1b30,0x141d35,0x252b3d,0x0f2f38,0x2b1b2b,0x342126,
            0x15253a
        };
        int bg=tones[id];
        rect(x+1,y+1,94,37,bg);
        for(int i=1;i<94;i+=5)
            for(int j=2;j<37;j+=5)pixel(x+i,y+j,0x334261);
        art(id,x+49,y+19,accent,t);
    }
    rect(x+1,y+38,94,14,selected?accent:INK);
    frame(x,y,96,53,edge);
    rect(x+3,y+3,13,13,NIGHT);
    char digit[2]={(char)('1'+local),0};
    label(x+7,y+6,digit,1,selected?WHITE:accent);
    center(x+48,y+42,name,1,selected?NIGHT:WHITE);
    if(selected){
        int left=x+6+(int)(timer/18%2);
        for(int i=0;i<4;i++)rect(left+i,y+42+i,1,7-2*i,NIGHT);
    }
}
void gallery(unsigned timer) {
    rect(0,0,320,240,NIGHT);
    // Handheld emblem
    rect(9,8,30,13,CYAN); rect(13,5,22,19,CYAN);
    rect(11,10,26,9,NIGHT); rect(15,7,18,14,NIGHT);
    rect(14,13,7,2,WHITE); rect(16,11,2,6,WHITE);
    disk(28,15,2,PINK); disk(33,12,2,GOLD);
    label(47,8,"CISCO",2,WHITE); label(115,8,"ARCADE",2,CYAN);
    for(int i=0;i<4;i++) rect(193+i*4,18-i*3,3,4+i*3,has_audio && volume>i?MINT:GRID);
    int page=slot_of(chosen)/9;
    for(int i=0;i<9;i++)tile(i,page*9+i,timer);
    char buf[32], pbuf[32];
    int c=chosen==FREEDOOM?ORANGE:(is_gbc(chosen)?gbc_titles[chosen-GBC_FIRST].color:games[chosen]->color);
    if(chosen==FREEDOOM)snprintf(buf,sizeof buf,"MAP%02d  %s",doom_map,fd_audio_text());
    else if(is_gbc(chosen))snprintf(buf,sizeof buf,"%s",gbc_titles[chosen-GBC_FIRST].subtitle);
    else snprintf(buf,sizeof buf,"REKORD  %u",best[chosen]);
    label(9,212,storage_error?"SPEICHERFEHLER":buf,1,storage_error?RED:c);
    snprintf(pbuf,sizeof pbuf,"< SEITE %d/%d >",page+1,PAGES);
    label(147,212,pbuf,1,WHITE);
    rect(245,209,66,13,c);
    center(278,212,"STARTEN",1,NIGHT);
    rect(9,224,302,1,GRID);
    label(9,229,"INFO/REK.",1,CYAN);
    label(98,229,"# OPTIONEN",1,DIM);
    label(188,229,"0 FPS",1,DIM);
    label(276,229,"* ENDE",1,DIM);
}
