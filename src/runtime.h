#ifndef RUNTIME_H
#define RUNTIME_H
#include "shell.h"
typedef struct { uint32_t sec,usec; uint16_t type,code; int32_t value; } Key;
_Static_assert(sizeof(Key)==16,"Raven keypad event size");
typedef struct {
    unsigned queue[32], held[32], read, write;
    unsigned char down[44];
} Input;
void take_input(Input *,const Key *,int,unsigned *,unsigned *);
// The phone's existing XML launcher may pass a request through a local socket.
int phone_request(void);
void speaker_start(void);
void speaker_tick(void);
void speaker_close(void);
void packet(unsigned char *out,const int16_t *pcm,uint16_t seq,uint32_t stamp,uint32_t source);
#endif
