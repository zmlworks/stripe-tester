#include "logic.h"

static long long mod(long long v, long long m)
{
    long long r = v % m;
    return r < 0 ? r + m : r;
}

static int phase(int angle, int x, int y)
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
    return mod(phase(angle, x, y), wa + wb) < wa;
}

void st_origin(int angle, int dir, long long off, int tile, int *ox, int *oy)
{
    int sx, sy;
    shift(angle, &sx, &sy);
    *ox = (int)mod(dir * off * sx, tile);
    *oy = (int)mod(dir * off * sy, tile);
}

int st_ref(int angle, int dir, int x, int y, long long off, int wa, int wb)
{
    int sx, sy;
    long long u;
    shift(angle, &sx, &sy);
    u = phase(angle, x, y) - (long long)dir * off * phase(angle, sx, sy);
    return mod(u, wa + wb) < wa;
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
