#ifndef SHELL_H
#define SHELL_H
#include "arcade.h"
enum Mode { LOBBY, PLAY, PAUSED, SUMMARY, OPTIONS };
extern enum Mode mode;
extern int chosen, won, leave, fps, show_fps, volume, storage_error;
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
