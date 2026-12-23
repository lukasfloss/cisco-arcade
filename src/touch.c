#include "runtime.h"
#include <errno.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>

#ifdef LAB
#define TOUCH_DEV "lab.touch"
#else
#define TOUCH_DEV "/dev/input/touchscreen0"
#endif

// Linux 2.6.18 input_absinfo has 5 int32 fields (20 bytes -> 0x80144540 + axis).
// Modern Linux >= 2.6.31 has 6 int32 fields (24 bytes -> 0x80184540 + axis).
static int read_abs_bounds(int fd, int axis, int *lo, int *hi) {
    int32_t info6[6] = {0};
    unsigned long cmd26 = 0x80144540UL + (unsigned long)axis;
    unsigned long cmd31 = 0x80184540UL + (unsigned long)axis;
    if (ioctl(fd, cmd26, info6) == 0 || ioctl(fd, cmd31, info6) == 0) {
        if (info6[2] > info6[1]) {
            *lo = info6[1];
            *hi = info6[2];
            return 1;
        }
    }
    return 0;
}

static int load_pointercal(int cal[7]) {
    static const char *const paths[] = {
        "/etc/pointercal", "/usr/local/etc/pointercal", "/mnt/flash2/pointercal", NULL
    };
    for (int i = 0; paths[i]; i++) {
        FILE *f = fopen(paths[i], "r");
        if (!f) continue;
        int ok = fscanf(f, "%d %d %d %d %d %d %d",
                        &cal[0], &cal[1], &cal[2], &cal[3], &cal[4], &cal[5], &cal[6]) == 7;
        fclose(f);
        if (ok && cal[6] != 0) return 1;
    }
    return 0;
}

void touch_init(Touch *t) {
    memset(t, 0, sizeof *t);
    t->fd = -1;
    t->min_x = 0; t->max_x = 639;
    t->min_y = 0; t->max_y = 479;
}

void touch_open(Touch *t) {
    touch_init(t);
    int fd = open(TOUCH_DEV, O_RDONLY | O_NONBLOCK);
    if (fd < 0) return;
    t->fd = fd;
#ifndef LAB
    if (ioctl(fd, 0x40044590UL, (void *)1) == 0) t->grabbed = 1;
    t->use_cal = load_pointercal(t->cal);
    read_abs_bounds(fd, 0, &t->min_x, &t->max_x);
    read_abs_bounds(fd, 1, &t->min_y, &t->max_y);
#endif
}

void touch_close(Touch *t) {
    if (t->fd >= 0) {
#ifndef LAB
        if (t->grabbed) ioctl(t->fd, 0x40044590UL, (void *)0);
#endif
        close(t->fd);
        t->fd = -1;
        t->grabbed = 0;
    }
}

void touch_map(const Touch *t, int rx, int ry, int *lx, int *ly) {
    int px, py;
    if (t->use_cal) {
        long long s = t->cal[6];
        px = (int)(((long long)t->cal[0] * rx + (long long)t->cal[1] * ry + t->cal[2]) / s);
        py = (int)(((long long)t->cal[3] * rx + (long long)t->cal[4] * ry + t->cal[5]) / s);
        px /= 2;
        py /= 2;
    } else {
        int span_x = t->max_x - t->min_x;
        int span_y = t->max_y - t->min_y;
        px = span_x > 0 ? ((rx - t->min_x) * 320) / (span_x + 1) : rx / 2;
        py = span_y > 0 ? ((ry - t->min_y) * 240) / (span_y + 1) : ry / 2;
    }
    if (px < 0) px = 0;
    if (px > 319) px = 319;
    if (py < 0) py = 0;
    if (py > 239) py = 239;
    *lx = px;
    *ly = py;
}

int touch_parse(Touch *t, const Key *ev, int count, uint32_t now_ms, int *tx, int *ty) {
    int tapped = 0;
    for (int i = 0; i < count; i++) {
        uint16_t type = ev[i].type, code = ev[i].code;
        int32_t val = ev[i].value;
        if (type == 3) { // EV_ABS
            if (code == 0) { t->raw_x = val; t->has_x = 1; }
            else if (code == 1) { t->raw_y = val; t->has_y = 1; }
            else if (code == 24) { // ABS_PRESSURE
                if (val > 0) {
                    t->down = 1;
                } else if (t->down) {
                    t->down = 0;
                    if (t->has_x && t->has_y && (uint32_t)(now_ms - t->last_tap_ms) >= 140u) {
                        touch_map(t, t->raw_x, t->raw_y, tx, ty);
                        t->last_tap_ms = now_ms;
                        tapped = 1;
                    }
                    t->has_x = t->has_y = 0;
                }
            }
        } else if (type == 1 && code == 330) { // EV_KEY BTN_TOUCH
            if (val > 0) {
                t->down = 1;
            } else if (t->down) {
                t->down = 0;
                if (t->has_x && t->has_y && (uint32_t)(now_ms - t->last_tap_ms) >= 140u) {
                    touch_map(t, t->raw_x, t->raw_y, tx, ty);
                    t->last_tap_ms = now_ms;
                    tapped = 1;
                }
                t->has_x = t->has_y = 0;
            }
        }
    }
    return tapped;
}

int touch_poll(Touch *t, uint32_t now_ms, int *tx, int *ty) {
    if (t->fd < 0) return 0;
    Key ev[32];
    ssize_t n = read(t->fd, ev, sizeof ev);
    if (n <= 0 || (n % (ssize_t)sizeof(Key)) != 0) return 0;
    return touch_parse(t, ev, (int)(n / (ssize_t)sizeof(Key)), now_ms, tx, ty);
}

int touch_probe(void) {
    int fd = open("/dev/input/touchscreen0", O_RDONLY | O_NONBLOCK);
    if (fd < 0) { printf("TOUCH_OPEN_ERR=%d\n", errno); return 1; }
    int lx = 0, hx = 0, ly = 0, hy = 0, lp = 0, hp = 0;
    int ox = read_abs_bounds(fd, 0, &lx, &hx);
    int oy = read_abs_bounds(fd, 1, &ly, &hy);
    int op = read_abs_bounds(fd, 24, &lp, &hp);
    close(fd);
    int cal[7] = {0};
    int hc = load_pointercal(cal);
    printf("ABS_X=%d(%d..%d) ABS_Y=%d(%d..%d) ABS_P=%d(%d..%d) POINTERCAL=%d",
           ox, lx, hx, oy, ly, hy, op, lp, hp, hc);
    if (hc) printf("(%d %d %d %d %d %d %d)", cal[0], cal[1], cal[2], cal[3], cal[4], cal[5], cal[6]);
    putchar('\n');
    return 0;
}
