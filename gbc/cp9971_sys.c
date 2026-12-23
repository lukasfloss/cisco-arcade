#define _GNU_SOURCE
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#include "defs.h"
#include "emu.h"
#include "exports.h"
#include "fb.h"
#include "hw.h"
#include "input.h"
#include "loader.h"
#include "mem.h"
#include "pcm.h"
#include "rc.h"
#include "rckeys.h"
#include "rtc.h"
#include "sound.h"
#include "sys.h"

void rtc_save(void);

struct fb fb;
struct pcm pcm;

rcvar_t vid_exports[] = { RCV_END };
rcvar_t joy_exports[] = { RCV_END };
rcvar_t pcm_exports[] = { RCV_END };
rcvar_t menu_exports[] = { RCV_END };

// 160x144 32-bit render buffer populated by gnuboy
static uint32_t gb_buf[144][160];
static uint32_t *fb_map = NULL;
static int fb_fd = -1;
static int key_fd = -1;
static int key_grabbed = 0;

static int vol_level = 2;
static int saved_vol = 2;
static int vol_banner = 0;
static int mute_flush = 0;
static int show_fps = 1;
static int turbo_held = 0;
static int saved_banner = 0;
static int quit_req = 0;
static int max_frames = 0;
static int rendered_frames = 0;
static int cur_fps = 0;
static uint32_t last_sram_hash = 0;
static int frame_tick = 0;

// G.711 RTP audio state (8 kHz mono, 160 samples = 20 ms)
static byte pcm_buf[160];
static int rtp_fd = -1;
static uint16_t rtp_seq = 0;
static uint32_t rtp_ts = 0, rtp_ssrc = 0;

static volatile sig_atomic_t sig_stop = 0;
static void on_sig(int s) { (void)s; sig_stop = 1; }

// Compact 5x7 font for HUD (FPS, SAVED, controls bar)
static const uint8_t hud_glyph[128][5] = {
    ['A']={126,9,9,9,126},['B']={127,73,73,73,54},['C']={62,65,65,65,34},
    ['D']={127,65,65,34,28},['E']={127,73,73,73,65},['F']={127,9,9,9,1},
    ['G']={62,65,73,73,122},['H']={127,8,8,8,127},['I']={65,65,127,65,65},
    ['K']={127,8,20,34,65},['L']={127,64,64,64,64},['M']={127,2,12,2,127},
    ['N']={127,4,8,16,127},['O']={62,65,65,65,62},['P']={127,9,9,9,6},
    ['R']={127,9,25,41,70},['S']={70,73,73,73,49},['T']={1,1,127,1,1},
    ['U']={63,64,64,64,63},['V']={31,32,64,32,31},['W']={127,32,24,32,127},
    ['0']={62,81,73,69,62},['1']={0,66,127,64,0},['2']={98,81,73,73,70},
    ['3']={34,65,73,73,54},['4']={24,20,18,127,16},['5']={39,69,69,69,57},
    ['6']={62,73,73,73,50},['7']={1,113,9,5,3},['8']={54,73,73,73,54},
    ['9']={38,73,73,73,62},['=']={20,20,20,20,20},['#']={20,127,20,127,20},
    ['*']={20,8,62,8,20},['-']={8,8,8,8,8},[' ' ]={0,0,0,0,0},
};

static void draw_rect(int x, int y, int w, int h, uint32_t col) {
    if (!fb_map) return;
    uint32_t c = 0xff000000u | col;
    int x2 = x + w, y2 = y + h;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x2 > 640) x2 = 640;
    if (y2 > 480) y2 = 480;
    for (int py = y; py < y2; py++) {
        uint32_t *row = fb_map + py * 640;
        for (int px = x; px < x2; px++) row[px] = c;
    }
}

static void draw_text(int x, int y, const char *s, int scale, uint32_t col) {
    if (!fb_map) return;
    uint32_t c = 0xff000000u | col;
    for (; *s; s++, x += 6 * scale) {
        unsigned char ch = (unsigned char)*s;
        if (ch >= 128) continue;
        for (int gx = 0; gx < 5; gx++) {
            uint8_t bits = hud_glyph[ch][gx];
            for (int gy = 0; gy < 7; gy++) {
                if (bits & (1u << gy)) {
                    int bx = x + gx * scale, by = y + gy * scale;
                    for (int dy = 0; dy < scale; dy++) {
                        int py = by + dy;
                        if (py < 0 || py >= 480) continue;
                        uint32_t *row = fb_map + py * 640;
                        for (int dx = 0; dx < scale; dx++) {
                            int px = bx + dx;
                            if (px >= 0 && px < 640) row[px] = c;
                        }
                    }
                }
            }
        }
    }
}

static uint32_t hash_sram(void) {
    if (!ram.sbank || !mbc.ramsize) return 0;
    uint32_t h = 2166136261u;
    const uint8_t *p = (const uint8_t *)ram.sbank;
    size_t n = (size_t)mbc.ramsize * 8192u;
    for (size_t i = 0; i < n; i++) h = (h ^ p[i]) * 16777619u;
    return h;
}

static void persist_saves(int force) {
    if (!mbc.batt || !ram.loaded) return;
    uint32_t h = hash_sram();
    if (!force && h == last_sram_hash) return;
    if (sram_save() == 0) {
        rtc_save();
        last_sram_hash = h;
        saved_banner = 90;
    }
}

// ---- Timing / system helpers ----
static uint64_t mono_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000ULL + (uint64_t)ts.tv_nsec / 1000ULL;
}

void *sys_timer(void) {
    struct timeval *tv = malloc(sizeof(struct timeval));
    uint64_t u = mono_us();
    tv->tv_sec = (time_t)(u / 1000000ULL);
    tv->tv_usec = (suseconds_t)(u % 1000000ULL);
    return tv;
}

int sys_elapsed(struct timeval *prev) {
    uint64_t now = mono_us();
    uint64_t old = (uint64_t)prev->tv_sec * 1000000ULL + (uint64_t)prev->tv_usec;
    prev->tv_sec = (time_t)(now / 1000000ULL);
    prev->tv_usec = (suseconds_t)(now % 1000000ULL);
    return (int)(now - old);
}

void sys_sleep(int us) {
    if (turbo_held || us <= 0) return;
    if (us > 50000) us = 50000;
    struct timespec req = { .tv_sec = 0, .tv_nsec = (long)us * 1000L };
    nanosleep(&req, NULL);
}

void sys_checkdir(char *path, int wr) {
    (void)wr;
    if (!path || !*path) return;
    mkdir(path, 0755);
}

void sys_initpath(char *exe) { (void)exe; }
void sys_sanitize(char *s) { (void)s; }

void die(char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    persist_saves(0);
    vid_close();
    pcm_close();
    exit(1);
}

// ---- Video (3x centered on 640x480 /dev/fb1) ----
static int check_fb_geom(int fd, int is_file) {
    if (is_file) {
        return lseek(fd, 0, SEEK_END) == (off_t)(640 * 480 * 4);
    }
    uint32_t v[48] = {0}, f[32] = {0};
    return ioctl(fd, 0x4600, v) == 0 && v[0] == 640 && v[1] == 480 &&
           v[4] == 0 && v[5] == 0 && v[6] == 32 &&
           ioctl(fd, 0x4602, f) == 0 && f[11] == 640 * 4 && f[5] >= 640 * 480 * 4;
}

void vid_preinit(void) {}
void vid_setpal(int i, int r, int g, int b) { (void)i; (void)r; (void)g; (void)b; }
void vid_settitle(char *title) { (void)title; }

void vid_init(void) {
    const char *env_fb = getenv("GBC_FB");
    const char *path = (env_fb && *env_fb) ? env_fb : "/dev/fb1";
    int is_file = (env_fb && *env_fb);
    fb_fd = open(path, O_RDWR);
    if (fb_fd < 0 || !check_fb_geom(fb_fd, is_file)) {
        fprintf(stderr, "cannot open/verify framebuffer %s\n", path);
        exit(3);
    }
    fb_map = mmap(NULL, 640 * 480 * 4, PROT_READ | PROT_WRITE, MAP_SHARED, fb_fd, 0);
    if (fb_map == MAP_FAILED) {
        fb_map = NULL;
        exit(3);
    }
    memset(&fb, 0, sizeof fb);
    fb.w = 160;
    fb.h = 144;
    fb.pelsize = 4;
    fb.pitch = 160 * 4;
    fb.ptr = (byte *)gb_buf;
    fb.indexed = 0;
    fb.cc[0].r = 0; fb.cc[0].l = 16; // R
    fb.cc[1].r = 0; fb.cc[1].l = 8;  // G
    fb.cc[2].r = 0; fb.cc[2].l = 0;  // B
    fb.enabled = 1;
    fb.dirty = 0;
}

void vid_begin(void) {}

static uint64_t fps_sample_t = 0;
static int fps_sample_n = 0;

void vid_end(void) {
    if (!fb_map) return;
    frame_tick++;
    rendered_frames++;

    // Full border repaint prevents Cisco UI bleed-through
    draw_rect(0, 0, 640, 24, 0x080f20);
    draw_rect(0, 456, 640, 24, 0x080f20);
    draw_rect(0, 24, 80, 432, 0x080f20);
    draw_rect(560, 24, 80, 432, 0x080f20);

    // Subtle 2px frame around 480x432 GBC viewport
    draw_rect(78, 22, 484, 2, 0x263954);
    draw_rect(78, 456, 484, 2, 0x263954);
    draw_rect(78, 24, 2, 432, 0x263954);
    draw_rect(560, 24, 2, 432, 0x263954);

    // 3x scale: 160x144 -> 480x432 at (80, 24)
    for (int y = 0; y < 144; y++) {
        const uint32_t *src = gb_buf[y];
        uint32_t *r0 = fb_map + (24 + y * 3) * 640 + 80;
        uint32_t *r1 = r0 + 640;
        uint32_t *r2 = r1 + 640;
        for (int x = 0; x < 160; x++) {
            uint32_t c = 0xff000000u | src[x];
            int dx = x * 3;
            r0[dx] = r0[dx+1] = r0[dx+2] = c;
            r1[dx] = r1[dx+1] = r1[dx+2] = c;
            r2[dx] = r2[dx+1] = r2[dx+2] = c;
        }
    }

    // Bottom key legend
    draw_text(86, 463, "5=A  7=B  9=START  1=SEL  3=TURBO  #=SAVE  *=MENUE", 1, 0x94afc8);

    // FPS top-left (away from Cisco loading spinner on top-right)
    uint64_t now = mono_us();
    fps_sample_n++;
    if (fps_sample_t == 0) fps_sample_t = now;
    else if (now - fps_sample_t >= 1000000ULL) {
        cur_fps = (int)((uint64_t)fps_sample_n * 1000000ULL / (now - fps_sample_t));
        fps_sample_n = 0;
        fps_sample_t = now;
    }
    if (show_fps) {
        char fbuf[20];
        if (cur_fps > 0) snprintf(fbuf, sizeof fbuf, "%d FPS", cur_fps);
        else snprintf(fbuf, sizeof fbuf, "-- FPS");
        draw_text(10, 5, fbuf, 2, 0x51f9bb);
    }
    if (turbo_held) {
        draw_text(270, 5, "TURBO", 2, 0xffd66b);
    }
    if (vol_banner > 0) {
        vol_banner--;
        if (vol_level <= 0) {
            draw_text(165, 5, "MUTE", 2, 0xff586c);
        } else {
            char vbuf[16];
            snprintf(vbuf, sizeof vbuf, "VOL %d", vol_level);
            draw_text(165, 5, vbuf, 2, 0x51f9bb);
        }
    }
    if (saved_banner > 0) {
        saved_banner--;
        draw_text(440, 5, "SAVED", 2, 0x51f9bb);
    }

    // Periodic autosave check every ~30s (only writes if SRAM changed)
    if (frame_tick % 1800 == 0) persist_saves(0);

    if (max_frames > 0 && rendered_frames >= max_frames) {
        quit_req = 1;
        emu_pause(1);
    }
}

void vid_close(void) {
    if (fb_map) {
        munmap(fb_map, 640 * 480 * 4);
        fb_map = NULL;
    }
    if (fb_fd >= 0) {
        close(fb_fd);
        fb_fd = -1;
    }
    if (key_fd >= 0) {
        if (key_grabbed) ioctl(key_fd, 0x40044590, (void *)0);
        close(key_fd);
        key_fd = -1;
        key_grabbed = 0;
    }
}

// ---- Keypad input (/dev/input/keypad0) ----
typedef struct { uint32_t s, us; uint16_t type, code; int32_t value; } EvKey;

void kb_init(void) {
    const char *env_k = getenv("GBC_KEYS");
    const char *path = (env_k && *env_k) ? env_k : "/dev/input/keypad0";
    key_fd = open(path, O_RDONLY | O_NONBLOCK);
    if (key_fd < 0) return;
    if (!(env_k && *env_k)) {
        if (ioctl(key_fd, 0x40044590, (void *)1) == 0) key_grabbed = 1;
    }
}
void kb_poll(void) {}
void kb_close(void) {}
void joy_init(void) {}
void joy_poll(void) {}
void joy_close(void) {}

static void ensure_rtp(void);

void ev_poll(int wait) {
    (void)wait;
    if (sig_stop || quit_req) {
        emu_pause(1);
        return;
    }
    if (key_fd < 0) return;
    EvKey ev[16];
    ssize_t n = read(key_fd, ev, sizeof ev);
    if (n <= 0) return;
    int cnt = (int)(n / (ssize_t)sizeof(EvKey));
    for (int i = 0; i < cnt; i++) {
        if (ev[i].type != 1) continue;
        int down = (ev[i].value != 0);
        int edge = (ev[i].value == 1);
        switch (ev[i].code) {
        case 0x220: case 0x203: pad_set(PAD_UP, down); break;
        case 0x222: case 0x209: pad_set(PAD_DOWN, down); break;
        case 0x223: case 0x205: pad_set(PAD_LEFT, down); break;
        case 0x224: case 0x207: pad_set(PAD_RIGHT, down); break;
        case 0x221: case 0x206: pad_set(PAD_A, down); break;
        case 0x208:             pad_set(PAD_B, down); break;
        case 0x20a:             pad_set(PAD_START, down); break;
        case 0x202:             pad_set(PAD_SELECT, down); break;
        case 0x204:             turbo_held = down; break;
        case 0x201: if (edge) show_fps = !show_fps; break;
        case 0x21e: // Volume +
            if (edge) {
                if (vol_level < 4) vol_level++;
                saved_vol = vol_level;
                ensure_rtp();
                vol_banner = 120;
            }
            break;
        case 0x21f: // Volume -
            if (edge) {
                if (vol_level > 0) vol_level--;
                if (vol_level > 0) saved_vol = vol_level;
                else mute_flush = 2;
                vol_banner = 120;
            }
            break;
        case 0x22a: // Mute (Microphone key)
            if (edge) {
                if (vol_level > 0) {
                    saved_vol = vol_level;
                    vol_level = 0;
                    mute_flush = 2;
                } else {
                    vol_level = saved_vol > 0 ? saved_vol : 2;
                    ensure_rtp();
                }
                vol_banner = 120;
            }
            break;
        case 0x20c: if (edge) persist_saves(1); break;
        case 0x20b: case 0x20d: case 0x22b:
            if (edge) {
                quit_req = 1;
                emu_pause(1);
                return;
            }
            break;
        default: break;
        }
    }
}

void doevents(void) {
    ev_poll(0);
}

// ---- Audio (8 kHz G.711 u-Law over loopback UDP 20480) ----
static uint8_t ulaw_enc(int v) {
    int sign = v < 0 ? 0x80 : 0;
    if (v < 0) v = -v;
    if (v > 32635) v = 32635;
    v += 132;
    int e = 7;
    while (e > 0 && !(v & (1 << (e + 7)))) e--;
    return (uint8_t)~(sign | (e << 4) | ((v >> (e + 3)) & 15));
}

static void ensure_rtp(void) {
    if (rtp_fd >= 0) return;
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) return;
    struct sockaddr_in sink = {
        .sin_family = AF_INET,
        .sin_port = htons(20480),
        .sin_addr = { .s_addr = htonl(INADDR_LOOPBACK) }
    };
    if (connect(fd, (struct sockaddr *)&sink, sizeof sink) != 0) {
        close(fd);
        return;
    }
    rtp_ssrc = (uint32_t)time(NULL) ^ ((uint32_t)getpid() << 16);
    rtp_fd = fd;
}

void pcm_init(void) {
    memset(&pcm, 0, sizeof pcm);
    pcm.hz = 8000;
    pcm.stereo = 0;
    pcm.buf = pcm_buf;
    pcm.len = (int)sizeof pcm_buf;
    pcm.pos = 0;
    if (vol_level > 0) {
        saved_vol = vol_level;
        ensure_rtp();
    }
}

int pcm_submit(void) {
    if (rtp_fd >= 0 && (vol_level > 0 || mute_flush > 0) && pcm.pos > 0) {
        uint8_t pkt[172];
        pkt[0] = 0x80; pkt[1] = 0;
        pkt[2] = (uint8_t)(rtp_seq >> 8); pkt[3] = (uint8_t)(rtp_seq & 0xff);
        pkt[4] = (uint8_t)(rtp_ts >> 24); pkt[5] = (uint8_t)(rtp_ts >> 16);
        pkt[6] = (uint8_t)(rtp_ts >> 8);  pkt[7] = (uint8_t)(rtp_ts & 0xff);
        pkt[8] = (uint8_t)(rtp_ssrc >> 24); pkt[9] = (uint8_t)(rtp_ssrc >> 16);
        pkt[10] = (uint8_t)(rtp_ssrc >> 8); pkt[11] = (uint8_t)(rtp_ssrc & 0xff);
        if (vol_level > 0) {
            int gain = vol_level * 48; // 48..192
            for (int i = 0; i < 160; i++) {
                int s = (i < pcm.pos) ? ((int)pcm_buf[i] - 128) * gain : 0;
                pkt[12 + i] = ulaw_enc(s);
            }
        } else {
            memset(pkt + 12, 0xff, 160); // u-Law silence flush on mute
            mute_flush--;
        }
        rtp_seq++;
        rtp_ts += 160;
        (void)send(rtp_fd, pkt, sizeof pkt, MSG_DONTWAIT);
    }
    pcm.pos = 0;
    return 0;
}

void pcm_close(void) {
    if (rtp_fd >= 0) { close(rtp_fd); rtp_fd = -1; }
    memset(&pcm, 0, sizeof pcm);
}

void pcm_pause(int dopause) { (void)dopause; }

int load_rom_and_rc(char *rom_path) {
    return loader_init(rom_path);
}

static const char *find_rom(const char *dir) {
    static char full[256];
    static const char *const names[] = {
        "rom.gbc.xz", "rom.gbc.gz", "rom.gbc",
        "rom.gb.xz",  "rom.gb.gz",  "rom.gb",
        NULL
    };
    for (int i = 0; names[i]; i++) {
        snprintf(full, sizeof full, "%s/%s", dir, names[i]);
        if (access(full, R_OK) == 0) return full;
    }
    return NULL;
}

int main(int argc, char **argv) {
    const char *rom_arg = NULL;
    const char *save_name = NULL;
    for (int i = 1; i < argc; i++) {
        if (strncmp(argv[i], "--vol=", 6) == 0) vol_level = atoi(argv[i] + 6);
        else if (strncmp(argv[i], "--frames=", 9) == 0) max_frames = atoi(argv[i] + 9);
        else if (strncmp(argv[i], "--save=", 7) == 0) save_name = argv[i] + 7;
        else if (strcmp(argv[i], "--nofps") == 0) show_fps = 0;
        else if (argv[i][0] != '-') rom_arg = argv[i];
    }
    if (vol_level < 0) vol_level = 0;
    if (vol_level > 4) vol_level = 4;

    signal(SIGPIPE, SIG_IGN);
    signal(SIGTERM, on_sig);
    signal(SIGINT, on_sig);
    signal(SIGHUP, on_sig);

    const char *env_dir = getenv("GBC_SAVEDIR");
    const char *save_dir = (env_dir && *env_dir) ? env_dir : "/mnt/flash2/gb";
    if (!rom_arg) rom_arg = find_rom(save_dir);
    if (!rom_arg) {
        fprintf(stderr, "No ROM found in %s\n", save_dir);
        return 10;
    }

    static char derived[64];
    if (!save_name || !*save_name) {
        const char *bn = strrchr(rom_arg, '/');
        bn = bn ? bn + 1 : rom_arg;
        size_t len = 0;
        while (bn[len] && bn[len] != '.' && len < sizeof(derived) - 1) {
            derived[len] = bn[len];
            len++;
        }
        derived[len] = '\0';
        save_name = len ? derived : "rom";
    }

    init_exports();
    char *sdir = (char *)save_dir;
    char *sname = (char *)save_name;
    char *zero = "0";
    rc_setvar("savedir", 1, &sdir);
    rc_setvar("savename", 1, &sname);
    rc_setvar("syncrtc", 1, &zero);

    vid_init();
    kb_init();
    pcm_init();

    if (loader_init((char *)rom_arg) != 0) {
        vid_close();
        pcm_close();
        return 11;
    }
    last_sram_hash = hash_sram();
    emu_reset();
    emu_run();

    persist_saves(1);
    vid_close();
    pcm_close();
    return 0;
}
