/* CP-9971 framebuffer. See video.patch for the indexed path and input hook. */
#ifndef PHONE_VIDEO_H
#define PHONE_VIDEO_H
#include <time.h>
_Static_assert(FB_WIDTH==640 && FB_HEIGHT==480 && DOOM_Y==40 && DOOMGENERIC_RESY==400,
               "CP-9971 requires a 640 x 400 image with 40-line margins");

enum { BLACK_ARGB = 0xff000000u, HUD_X = 8, HUD_END = 138 };
static struct {
    uint32_t sample_at, borders_at, frames;
    unsigned value;
    int started, hidden, key_down, dirty, measured;
} fps;

static void vol_key(uint16_t code)
{
    unsigned char pkt[16] = { 'D', '9', 1, 5, 0 };
    pkt[4] = (code == 0x021e) ? 1 : ((code == 0x021f) ? 2 : 3);
    ssize_t r = write(9, pkt, sizeof(pkt));
    (void)r;
}

static void fps_key(int down)
{
    if (down && !fps.key_down) {
        fps.hidden = !fps.hidden;
        fps.dirty = 1;
    }
    fps.key_down = down;
}

static void fps_glyph(unsigned x, unsigned y, unsigned scale, unsigned glyph, uint32_t ink)
{
    /* 5x7 digits, F P S and dash. */
    static const uint8_t rows[][7]={
        {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14}, {14,17,1,2,4,8,31},
        {30,1,1,14,1,1,30}, {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
        {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8}, {14,17,17,14,17,17,14},
        {14,17,17,15,1,1,14}, {31,16,16,30,16,16,16}, {30,17,17,30,16,16,16},
        {15,16,16,14,1,1,30}, {0,0,0,14,0,0,0}
    };
    for (unsigned r=0; r<7; ++r)
        for (unsigned c=0; c<5; ++c)
            if (rows[glyph][r] & (16u>>c))
                for (unsigned i=0; i<scale; ++i) {
                    uint32_t *p=FrameBuffer+(y+r*scale+i)*FB_WIDTH+x+c*scale;
                    for (unsigned j=0; j<scale; ++j) p[j]=ink;
                }
}

static void fps_paint(void)
{
    for (unsigned y=8; y<32; ++y)
        for (unsigned x=HUD_X; x<HUD_END; ++x)
            FrameBuffer[y*FB_WIDTH+x]=BLACK_ARGB;
    if (fps.hidden) return;
    for (unsigned y=10; y<30; ++y)
        for (unsigned x=HUD_X+4; x<HUD_X+8; ++x)
            FrameBuffer[y*FB_WIDTH+x]=0xffffb633u;
    for (unsigned j=0; j<3; ++j)
        fps_glyph(HUD_X+18+13*j,13,2,10+j,0xffbbcad6u);
    unsigned n=fps.value;
    for (unsigned j=0; j<3; ++j) {
        if (fps.measured && j && !n) break;
        if (!fps.measured && j==2) break;
        fps_glyph(HUD_X+110-j*19,9,3,fps.measured ? n%10 : 13,0xfff8fbffu);
        n/=10;
    }
}

static void fps_presented(void)
{
    struct timespec ts;
    int have_time=clock_gettime(CLOCK_MONOTONIC,&ts)==0;
    uint32_t now=have_time ? (uint32_t)ts.tv_sec*1000u+(uint32_t)ts.tv_nsec/1000000u : 0;
    /* Restore margins occasionally in case the phone repainted its own UI. */
    if (!fps.started || (have_time && now-fps.borders_at>=2000u)) {
        for (unsigned i=0; i<DOOM_Y*FB_WIDTH; ++i) {
            FrameBuffer[i]=BLACK_ARGB;
            FrameBuffer[(FB_HEIGHT-DOOM_Y)*FB_WIDTH+i]=BLACK_ARGB;
        }
        fps.borders_at=now;
        fps.dirty=!fps.hidden;
    }
    if (!fps.started) {
        fps.sample_at=now;
        fps.started=1;
    } else {
        ++fps.frames;
        uint32_t elapsed=now-fps.sample_at;
        if (have_time && elapsed>=1000u) {
            unsigned next=(fps.frames*1000u+elapsed/2u)/elapsed;
            if (next>999) next=999;
            if (!fps.hidden && (!fps.measured || next!=fps.value)) fps.dirty=1;
            fps.measured=1;
            fps.value=next;
            fps.frames=0;
            fps.sample_at=now;
        }
    }
    if (fps.dirty) {
        fps_paint();
        fps.dirty=0;
    }
}

void DG_DrawIndexed(const uint8_t *pixels, const uint32_t *palette)
{
    uint32_t *dst=FrameBuffer+DOOM_Y*FB_WIDTH;
    for (unsigned y=0; y<200; ++y) {
        uint32_t *other=dst+FB_WIDTH;
        for (unsigned x=0; x<320; ++x) {
            uint32_t color=palette[*pixels++];
            dst[2*x]=color;
            dst[2*x+1]=color;
            other[2*x]=color;
            other[2*x+1]=color;
        }
        dst+=FB_WIDTH*2;
    }
    fps_presented();
    handleKeyInput();
}
#endif
