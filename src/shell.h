#ifndef SHELL_H
#define SHELL_H
#include "arcade.h"
enum Mode { LOBBY, PLAY, PAUSED, SUMMARY, OPTIONS, SYSINFO, LOAD_FD, FD_ERROR, LOAD_GBC, GBC_ERROR };
// Native IDs (including the high score slots) stay stable. Freedoom occupies
// slot 0 and GBC ROMs occupy the trailing slots; neither indexes games[] or best[].
enum { GBC_COUNT=5, FREEDOOM=GAMES, GBC_FIRST=GAMES+1, TILES=GAMES+1+GBC_COUNT,
       PAGES=(TILES+8)/9, DIGIT=1<<13 };
typedef struct {
    const char *name;
    const char *file;
    const char *save;
    const char *subtitle;
    int color;
} GbcTitle;
extern const GbcTitle gbc_titles[GBC_COUNT];
enum FdAudio { FD_MUSIC, FD_EFFECTS, FD_SILENT };
enum FdResult { FD_DONE, FD_MISSING, FD_BUSY, FD_FAILED };
extern int fd_audio, has_audio, volume, gbc_result;
extern int doom_map, doom_skill, mine_flag_mode, hook_paused;
extern uint32_t sys_flash_kb, sys_ram_kb, sys_uptime_s;
extern enum FdResult fd_result;
static inline int is_gbc(int id){ return id>=GBC_FIRST && id<GBC_FIRST+GBC_COUNT; }
static inline int tile_id(int slot){
    if(slot==0) return FREEDOOM;
    if(slot<=GBC_COUNT) return GBC_FIRST+(slot-1);
    return slot-(1+GBC_COUNT);
}
static inline int slot_of(int id){
    if(id==FREEDOOM) return 0;
    if(is_gbc(id)) return 1+(id-GBC_FIRST);
    return id+1+GBC_COUNT;
}
static inline int fd_sound(void){ return has_audio && volume ? fd_audio : FD_SILENT; }
const char *fd_audio_text(void);
void skyline(int x,int y,unsigned timer);
extern enum Mode mode;
extern int chosen, won, leave, fps, show_fps, storage_error;
extern uint32_t best[GAMES];
void clip_game(int enabled);
void init_arcade(unsigned seed);
void update(unsigned pressed,unsigned held);
void touch_tap(int tx,int ty);
void render(void);
void load_state(void);
void save_state(void);
void synth(int16_t *samples,int n);
void silence(void);
unsigned keymask(unsigned code);
#endif
