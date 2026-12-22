#include "shell.h"
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

// One small record per installation. Write only on change at a menu boundary.
typedef struct {
    uint32_t version,level,show,high[GAMES],check;
} State;
static State last;
static uint32_t checksum(const State *s){
    uint32_t h=1;
    const unsigned char *p=(const unsigned char *)s;
    for(size_t i=0;i<offsetof(State,check);i++)h=h*31+p[i];
    return h;
}
static State snapshot(void) {
    // CA01 records use only bit 0 of show. CA02 keeps the original eight
    // scores at the same offsets and uses bits 1..2 for Freedoom audio.
    State r={.version=fd_audio?0x43413032:0x43413031,.level=volume,
             .show=show_fps|(fd_audio<<1)};
    memcpy(r.high,best,sizeof best);
    r.check=checksum(&r);
    return r;
}
void load_state(void){
    State s;
    storage_error=0;
    int fd=open("arcade.sav",O_RDONLY|O_NOFOLLOW);
    if(fd>=0) {
        char extra;
        int ok=read(fd,&s,sizeof s)==sizeof s && read(fd,&extra,1)==0;
        close(fd);
        if(ok && s.check==checksum(&s) && s.level<=4 &&
           ((s.version==0x43413031 && s.show<=1) || (s.version==0x43413032 && s.show<=5))) {
            volume=s.level; show_fps=s.show&1; fd_audio=s.show>>1;
            memcpy(best,s.high,sizeof best);
        } else storage_error=1;
    } else if(errno!=ENOENT) storage_error=1;
    last=snapshot();
}
void save_state(void) {
    State s=snapshot();
    if(!memcmp(&s,&last,sizeof s)) return;
    char path[]=".arcade-XXXXXX";
    int fd=mkstemp(path);
    if(fd<0) { storage_error=1; return; }
    int ok=write(fd,&s,sizeof s)==sizeof s && fsync(fd)==0;
    if(close(fd)!=0)ok=0;
    if(!ok || rename(path,"arcade.sav")!=0) {
        unlink(path); storage_error=1;
    } else { last=s; storage_error=0; }
}
