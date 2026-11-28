#include "logic.h"
#include <math.h>

static long long mod(long long v, long long m)
{
    long long r = v % m;
    return r < 0 ? r + m : r;
}

int st_phase(int angle, int x, int y)
{
    switch (angle) {
    case 0:  return x;
    case 1:  return x - y;
    case 2:  return y;
    default: return x + y;
    }
}

/* how the pattern moves for dir = +1 and off = 1 (pixels) */
static void shift(int angle, int *sx, int *sy)
{
    *sx = 0; *sy = 0;
    if (angle == 0 || angle == 1) *sx = 1;
    else if (angle == 2)          *sy = -1;
    else                          *sx = -1;
}

int st_tile(int wa, int wb)
{
    int p = wa + wb;
    return p * ((8 + p - 1) / p);
}

int st_is_a(int angle, int x, int y, int wa, int wb)
{
    return mod(st_phase(angle, x, y), wa + wb) < wa;
}

void st_origin(int angle, int dir, long long off, int tile, int *ox, int *oy)
{
    int sx, sy;
    shift(angle, &sx, &sy);
    *ox = (int)mod(dir * off * sx, tile);
    *oy = (int)mod(dir * off * sy, tile);
}

long long st_ref_phase(int angle, int dir, int x, int y, long long off)
{
    int sx, sy;
    shift(angle, &sx, &sy);
    return st_phase(angle, x, y) - (long long)dir * off * st_phase(angle, sx, sy);
}

int st_ref(int angle, int dir, int x, int y, long long off, int wa, int wb)
{
    return mod(st_ref_phase(angle, dir, x, y, off), wa + wb) < wa;
}

/* white coverage at phase w in [0, P): white is [0, wa), black [wa, P) */
static double coverage(double w, int wa, int wb, double edge, int prio)
{
    double p = wa + wb, d, half, u;
    int white = w < wa;
    if (prio) {
        if (white) return 1.0;
        d = w - wa;
        if (p - w < d) d = p - w;
        return d >= edge ? 0.0 : 1.0 - d / edge;
    }
    half = 0.5 * edge;
    if (half > 0.5 * (wa < wb ? wa : wb)) half = 0.5 * (wa < wb ? wa : wb);
    d = white ? (w < wa - w ? w : wa - w) : (w - wa < p - w ? w - wa : p - w);
    if (d >= half) return white ? 1.0 : 0.0;
    u = d / half;
    return white ? 0.5 * (1.0 + u) : 0.5 * (1.0 - u);
}

int st_gray(int u, int wa, int wb, int edge, int prio)
{
    double acc = 0;
    int i, base = (int)mod(u, wa + wb);
    for (i = 0; i < 8; i++) {
        acc += coverage(base + (i + 0.5) / 8, wa, wb, edge / 10.0, prio);
    }
    return (int)(acc / 8 * 255 + 0.5);
}

int st_level(int angle, int x, int y, int wa, int wb, int aa, int edge, int prio)
{
    if (!aa) return st_is_a(angle, x, y, wa, wb) ? 255 : 0;
    return st_gray(st_phase(angle, x, y), wa, wb, edge, prio);
}

int st_fade_alpha(int d, int blur)
{
    double u;
    if (d < 0 || d >= blur) return 0;
    u = (d + 0.5) / blur;
    return (int)((1.0 - u * u * (3.0 - 2.0 * u)) * 255 + 0.5);
}

int st_mix(int wa, int wb)
{
    double l = (double)wa / (wa + wb);
    double s = l <= 0.0031308 ? l * 12.92 : 1.055 * pow(l, 1 / 2.4) - 0.055;
    return (int)(s * 255 + 0.5);
}

static unsigned rnd(unsigned *s)
{
    *s ^= *s << 13;
    *s ^= *s >> 17;
    *s ^= *s << 5;
    return *s >> 8;
}

int st_split(Region *r, int n, int w, int h, unsigned seed)
{
    unsigned s = seed * 2654435761u + 0x9E3779B9u;
    int cnt = 1, i;

    if (!s) s = 1;
    for (i = 0; i < 4; i++) rnd(&s);
    if (n < 1) n = 1;
    if (n > MAX_REGIONS) n = MAX_REGIONS;
    r[0].x = 0; r[0].y = 0; r[0].w = w; r[0].h = h;
    while (cnt < n) {
        int best = -1, len, cut;
        long long area, besta = 0;
        for (i = 0; i < cnt; i++) {
            area = (long long)r[i].w * r[i].h;
            if ((r[i].w >= 2 || r[i].h >= 2) && area > besta) { besta = area; best = i; }
        }
        if (best < 0) break;
        if (r[best].w >= r[best].h) {
            len = r[best].w;
            cut = len * (35 + (int)(rnd(&s) % 31)) / 100;
            if (cut < 1) cut = 1;
            if (cut > len - 1) cut = len - 1;
            r[cnt] = r[best];
            r[cnt].x += cut; r[cnt].w = len - cut;
            r[best].w = cut;
        } else {
            len = r[best].h;
            cut = len * (35 + (int)(rnd(&s) % 31)) / 100;
            if (cut < 1) cut = 1;
            if (cut > len - 1) cut = len - 1;
            r[cnt] = r[best];
            r[cnt].y += cut; r[cnt].h = len - cut;
            r[best].h = cut;
        }
        cnt++;
    }
    for (i = 0; i < cnt; i++) {
        r[i].angle = (int)(rnd(&s) % 4);
        r[i].dir = (rnd(&s) & 1) ? 1 : -1;
    }
    return cnt;
}
