#include "runtime.h"
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/file.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#ifdef LAB
#define FB "lab.fb"
#define KEYS "lab.keys"
#else
#define FB "/dev/fb1"
#define KEYS "/dev/input/keypad0"
#endif

static uint32_t original[480][640],previous[240][320];
static volatile sig_atomic_t stopped,child;
static void stop(int n){
    (void)n;
    int saved=errno;
    stopped=1;
    if(child>0)kill(child,SIGTERM);
    errno=saved;
}
static uint32_t millis(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return (uint32_t)t.tv_sec*1000u+(uint32_t)t.tv_nsec/1000000;
}
static void present(uint32_t *target,int refresh){
    // Only copy changed spans. Refresh periodically if the phone UI repaints.
    for(int y=0;y<240;y++){
        int left=0, right=320;
        if(!refresh) {
            while(left<320 && canvas[y][left]==previous[y][left])left++;
            if(left==320)continue;
            while(right>left && canvas[y][right-1]==previous[y][right-1])right--;
        }
        uint32_t *dst=target+y*1280;
        for(int x=left;x<right;x++) {
            uint32_t c=canvas[y][x];
            dst[x*2]=dst[x*2+1]=dst[640+x*2]=dst[641+x*2]=c;
            previous[y][x]=c;
        }
    }
}

static int input(int fd,Input *in,unsigned *pressed,unsigned *held) {
    Key keys[16];
    ssize_t n=read(fd,keys,sizeof keys);
    if(n<0 && errno!=EAGAIN && errno!=EINTR)return -1;
    if(n>0 && n%sizeof(Key))return -1;
    take_input(in,keys,n>0?(int)(n/sizeof(Key)):0,pressed,held);
    return 0;
}
static int run(uint32_t *target,int keys,int audio) {
    Input in={0};
    uint32_t next=millis(),sample=next;
    unsigned count=0,tick=0;
    init_arcade(next^(uint32_t)time(NULL));
    load_state();
    if(audio)speaker_start();
    int rc=0;
    while(!stopped && !leave){
        uint32_t now=millis();
        int remaining=(int32_t)(next-now);
        if(remaining>0){
            struct timespec pause={.tv_nsec=remaining*1000000L};
            nanosleep(&pause,NULL);
            continue;
        }
        if(remaining < -80) next=now;
        next+=1000/HZ;
        unsigned p,h;
        if(input(keys,&in,&p,&h)<0){rc=6;break;}
        enum Mode before=mode;
        update(p,h);
        if(mode!=before && (mode==SUMMARY || mode==LOBBY))save_state();
        speaker_tick();
        if(!(tick%2) || before!=mode || p) {
            render();
            present(target,tick%(HZ*2)==0);
            count++;
        }
        tick++;
        if(now-sample>=1000) {
            fps=(count*1000+(now-sample)/2)/(now-sample);
            count=0; sample=now;
        }
    }
    speaker_close();
    save_state();
    return rc;
}
static int geometry(int fd) {
#ifdef LAB
    return lseek(fd,0,SEEK_END)==(off_t)sizeof original;
#else
    // Variable and fixed fbdev structures on the 32-bit ARM ABI.
    uint32_t v[48]={0},f[32]={0};
    return ioctl(fd,0x4600,v)==0 && v[0]==640 && v[1]==480 &&
           v[4]==0 && v[5]==0 && v[6]==32 &&
           ioctl(fd,0x4602,f)==0 && f[11]==640*4 && f[5]>=sizeof original;
#endif
}
static int grab(int fd,int on) {
#ifdef LAB
    return flock(fd,on?LOCK_EX|LOCK_NB:LOCK_UN);
#else
    return ioctl(fd,0x40044590,(void *)(uintptr_t)on);
#endif
}
int main(int argc,char **argv){
    signal(SIGPIPE,SIG_IGN);
    int audio=0;
    if(argc==2 && !strcmp(argv[1],"--xml")){
        int rc=phone_request();
        if(rc<=0)return rc?2:0;
        audio=(rc==2);
    } else if(argc==2 && !strcmp(argv[1],"--sound"))audio=1;
    else if(argc!=1)return 2;
    struct sigaction action={0};
    action.sa_handler=stop;
    sigemptyset(&action.sa_mask);
    sigaction(SIGTERM,&action,NULL);sigaction(SIGINT,&action,NULL);sigaction(SIGHUP,&action,NULL);
    int fd=open(FB,O_RDWR);
    if(fd<0 || !geometry(fd))return 3;
    uint32_t *target=mmap(NULL,sizeof original,PROT_READ|PROT_WRITE,MAP_SHARED,fd,0);
    close(fd);
    if(target==MAP_FAILED)return 3;
    int keys=open(KEYS,O_RDONLY|O_NONBLOCK);
    if(keys<0 || grab(keys,1)<0)return 4;
    // A small parent guards the display even if a game crashes.
    memcpy(original,target,sizeof original);
    pid_t pid=fork();
    if(pid==0)_exit(run(target,keys,audio));
    int status=0,rc=5;
    if(pid>0) {
        child=pid;
        for(;;) {
            if(stopped)kill(pid,SIGTERM);
            pid_t done=waitpid(pid,&status,0);
            if(done==pid) { if(WIFEXITED(status))rc=WEXITSTATUS(status); break; }
            if(done<0 && errno!=EINTR)break;
        }
    }
    child=0;
    memcpy(target,original,sizeof original);
    munmap(target,sizeof original);
    grab(keys,0);
    close(keys);
    return rc;
}
