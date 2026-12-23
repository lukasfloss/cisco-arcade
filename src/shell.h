#ifndef SHELL_H
#define SHELL_H
#include "arcade.h"
enum Mode { LOBBY, PLAY, PAUSED, SUMMARY, OPTIONS, LOAD_FD, FD_ERROR, LOAD_GBC, GBC_ERROR };
// Native IDs (including the high score slots) stay stable. Freedoom occupies
// slot 0 and GBC occupies the last tile; neither indexes games[] or best[].
enum { FREEDOOM=GAMES, GBC=GAMES+1, TILES=GAMES+2, PAGES=(TILES+8)/9, DIGIT=1<<13 };
enum FdAudio { FD_MUSIC, FD_EFFECTS, FD_SILENT };
enum FdResult { FD_DONE, FD_MISSING, FD_BUSY, FD_FAILED };
extern int fd_audio, has_audio, volume, gbc_result;
extern enum FdResult fd_result;
static inline int tile_id(int slot){ return slot==0 ? FREEDOOM : (slot==GAMES+1 ? GBC : slot-1); }
static inline int slot_of(int id){ return id==FREEDOOM ? 0 : (id==GBC ? GAMES+1 : id+1); }
static inline int fd_sound(void){ return has_audio && volume ? fd_audio : FD_SILENT; }
const char *fd_audio_text(void);
void skyline(int x,int y,unsigned timer);
extern enum Mode mode;
extern int chosen, won, leave, fps, show_fps, storage_error;
extern uint32_t best[GAMES];
void clip_game(int enabled);
void init_arcade(unsigned seed);
void update(unsigned pressed,unsigned held);
void render(void);
void load_state(void);
void save_state(void);
void synth(int16_t *samples,int n);
void silence(void);
unsigned keymask(unsigned code);
#endif
