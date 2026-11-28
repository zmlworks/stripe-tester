#include "../src/logic.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static int fails, n;
#define EQ(a, b) do { long long _a = (a), _b = (b); n++; if (_a != _b) { fails++; \
    printf("FAIL %s:%d %s = %lld, want %lld\n", __FILE__, __LINE__, #a, _a, _b); } } while (0)

static const int W[] = { 1, 2, 3, 5, 7, 8, 9, 40, 200 };
#define NW (int)(sizeof W / sizeof W[0])

static int mod(long long v, int m) { int r = (int)(v % m); return r < 0 ? r + m : r; }

/* what a pattern brush of tile t, placed with st_origin, puts on screen pixel (x, y) */
static int brush_pixel(const unsigned char *t, int T, int angle, int dir, long long off, int x, int y)
{
    int ox, oy;
    st_origin(angle, dir, off, T, &ox, &oy);
    return t[mod(y - oy, T) * T + mod(x - ox, T)];
}

static void tiles(void)
{
    static unsigned char t[800 * 800];
    static const long long offs[] = { 0, 1, 2, 7, 8, 9, 199, 400, 401, -1, -5, -399, 123456789LL, -987654321LL, 40000000000LL };
    int ia, ib, a, d, o, x, y;

    for (ia = 0; ia < NW; ia++) for (ib = 0; ib < NW; ib++) {
        int wa = W[ia], wb = W[ib], T = st_tile(wa, wb), P = wa + wb;
        EQ(T % P, 0);
        if (T < 8) EQ(T, 8);
        if (T >= 8 + P) EQ(T, -1);   /* smallest multiple of P that is >= 8 */
        for (a = 0; a < 4; a++) {
            for (y = 0; y < T; y++) for (x = 0; x < T; x++) t[y * T + x] = (unsigned char)st_is_a(a, x, y, wa, wb);
            /* the tile wraps: its edges continue the pattern (period P divides T) */
            for (y = 0; y < T; y++) for (x = 0; x < T; x++) {
                EQ(st_is_a(a, x + T, y, wa, wb), t[y * T + x]);
                EQ(st_is_a(a, x, y + T, wa, wb), t[y * T + x]);
            }
            for (d = -1; d <= 1; d += 2) for (o = 0; o < (int)(sizeof offs / sizeof offs[0]); o++) {
                int step = T > 100 ? 17 : 1;
                for (y = -3; y < T + 3; y += step) for (x = -3; x < T + 3; x += step)
                    EQ(brush_pixel(t, T, a, d, offs[o], x, y), st_ref(a, d, x, y, offs[o], wa, wb));
            }
        }
    }
}

static void rule(void)
{
    int ia, ib, a, d, x, y, k;
    for (ia = 0; ia < NW; ia++) for (ib = 0; ib < NW; ib++) {
        int wa = W[ia], wb = W[ib], P = wa + wb;
        /* stripe lines */
        for (y = -20; y < 20; y++) for (x = -20; x < 20; x++) {
            EQ(st_is_a(0, x, y, wa, wb), st_is_a(0, x, y + 3, wa, wb));      /* vertical */
            EQ(st_is_a(2, x, y, wa, wb), st_is_a(2, x + 3, y, wa, wb));      /* horizontal */
            EQ(st_is_a(1, x, y, wa, wb), st_is_a(1, x + 1, y + 1, wa, wb));  /* "\" */
            EQ(st_is_a(3, x, y, wa, wb), st_is_a(3, x + 1, y - 1, wa, wb));  /* "/" */
        }
        /* widths: along x (y for 90) one period has exactly wa pixels of A, wb of B */
        for (a = 0; a < 4; a++) for (y = 0; y < 5; y++) {
            int cnt = 0;
            for (k = 0; k < P; k++) cnt += (a == 2) ? st_is_a(a, y, k, wa, wb) : st_is_a(a, k, y, wa, wb);
            EQ(cnt, wa);
        }
        /* a run of A is wa long and a run of B is wb long (angle 0, row 0) */
        {
            int run = 0, ok = 1;
            for (x = 0; x < 3 * P; x++) {
                int v = st_is_a(0, x, 0, wa, wb);
                if (x % P < wa) ok &= v; else ok &= !v;
                run += v;
            }
            EQ(ok, 1);
            EQ(run, 3 * wa);
        }
        /* motion: one pixel of offset moves the pattern one pixel along the flow axis */
        for (a = 0; a < 4; a++) for (d = -1; d <= 1; d += 2) for (y = -8; y < 8; y++) for (x = -8; x < 8; x++) {
            /* axis shift for dir = +1: right, right, up, left */
            int sx = (a == 0 || a == 1) ? 1 : (a == 3 ? -1 : 0), sy = (a == 2) ? -1 : 0;
            EQ(st_ref(a, d, x, y, 5, wa, wb), st_ref(a, d, x - d * sx, y - d * sy, 4, wa, wb));
        }
    }
    /* explicit directions: with dir = +1, angle 0 moves right, 90 moves up, 135 moves left */
    EQ(st_ref(0, 1, 5, 0, 1, 3, 4), st_ref(0, 1, 4, 0, 0, 3, 4));
    EQ(st_ref(2, 1, 0, 5, 1, 3, 4), st_ref(2, 1, 0, 6, 0, 3, 4));
    EQ(st_ref(3, 1, 5, 2, 1, 3, 4), st_ref(3, 1, 6, 2, 0, 3, 4));
    EQ(st_ref(1, -1, 5, 2, 1, 3, 4), st_ref(1, -1, 6, 2, 0, 3, 4));
}

static void split(void)
{
    static unsigned char cov[3840 * 2160];
    static const int sizes[][2] = { { 1920, 1080 }, { 3840, 2160 }, { 800, 600 }, { 97, 53 }, { 17, 1 }, { 1, 1 }, { 1100, 2200 } };
    int si, cnt, seed, i, x, y, seen[4] = { 0 }, dirs[2] = { 0 };

    for (si = 0; si < (int)(sizeof sizes / sizeof sizes[0]); si++) {
        int w = sizes[si][0], h = sizes[si][1];
        for (cnt = 1; cnt <= MAX_REGIONS; cnt++) for (seed = 0; seed < 8; seed++) {
            Region r[MAX_REGIONS + 1], r2[MAX_REGIONS + 1];
            int k = st_split(r, cnt, w, h, (unsigned)seed * 7919u + 1), want = cnt;
            if ((long long)w * h < cnt) want = k;       /* tiny areas may not hold n regions */
            EQ(k, want);
            if (w >= 2 && h >= 2 && w * h >= 2 * cnt) EQ(k, cnt);
            memset(cov, 0, sizeof cov);
            for (i = 0; i < k; i++) {
                EQ(r[i].w >= 1 && r[i].h >= 1, 1);
                EQ(r[i].x >= 0 && r[i].y >= 0 && r[i].x + r[i].w <= w && r[i].y + r[i].h <= h, 1);
                EQ(r[i].angle >= 0 && r[i].angle < 4, 1);
                EQ(r[i].dir == 1 || r[i].dir == -1, 1);
                seen[r[i].angle]++;
                dirs[r[i].dir > 0]++;
                for (y = r[i].y; y < r[i].y + r[i].h; y++) for (x = r[i].x; x < r[i].x + r[i].w; x++) cov[y * w + x]++;
            }
            for (y = 0; y < h; y++) for (x = 0; x < w; x++) if (cov[y * w + x] != 1) { EQ(cov[y * w + x], 1); y = h; break; }
            /* same seed gives the same layout, and the same angles and directions at any size */
            EQ(st_split(r2, cnt, w, h, (unsigned)seed * 7919u + 1), k);
            EQ(memcmp(r, r2, sizeof(Region) * k), 0);
        }
    }
    for (i = 0; i < 4; i++) EQ(seen[i] > 1000, 1);
    EQ(dirs[0] > 1000 && dirs[1] > 1000, 1);
    {   /* different seeds differ */
        Region a[8], b[8];
        st_split(a, 6, 1920, 1080, 1);
        st_split(b, 6, 1920, 1080, 2);
        EQ(memcmp(a, b, sizeof a) != 0, 1);
    }
    {   /* regions of a split are not slivers: with 6 regions the smallest side is a fair fraction */
        Region a[8]; int k = st_split(a, 6, 1920, 1080, 12345), m = 1 << 30;
        for (i = 0; i < k; i++) { if (a[i].w < m) m = a[i].w; if (a[i].h < m) m = a[i].h; }
        EQ(m >= 100, 1);
    }
}

static void antialias(void)
{
    static unsigned char t[800 * 800];
    int ia, ib, e, pr, u, a, d, x, y, o;
    for (ia = 0; ia < NW; ia++) for (ib = 0; ib < NW; ib++) {
        int wa = W[ia], wb = W[ib], P = wa + wb, T = st_tile(wa, wb);
        for (e = 1; e <= 10; e++) for (pr = 0; pr < 2; pr++) {
            double sum = 0;
            for (u = -P; u < 2 * P; u++) {
                int g = st_gray(u, wa, wb, e, pr);
                EQ(g >= 0 && g <= 255, 1);
                EQ(g, st_gray(u + P, wa, wb, e, pr));            /* periodic */
                if (pr && ((u % P) + P) % P < wa) EQ(g, 255);    /* white priority: white stays 255 */
                if (u >= 0 && u < P) sum += g / 255.0;
            }
            /* the symmetric ramp keeps the white amount (up to rounding) */
            if (!pr && e <= 10) { double err = sum - wa; if (err < 0) err = -err; EQ(err <= P * 0.5 / 255 + 1e-9, 1); }
            if (pr) EQ(sum >= wa - 1e-9, 1);                      /* never less white than the hard stripes */
        }
        /* far from a boundary the levels are pure */
        if (wa >= 4 && wb >= 4) {
            EQ(st_gray(wa / 2, wa, wb, 10, 0), 255);
            EQ(st_gray(wa + wb / 2, wa, wb, 10, 0), 0);
            EQ(st_gray(wa + wb / 2, wa, wb, 10, 1), 0);
        }
        /* a tile of levels still wraps and moves exactly as the hard one does */
        for (a = 0; a < 4; a++) {
            for (y = 0; y < T; y++) for (x = 0; x < T; x++) t[y * T + x] = (unsigned char)st_level(a, x, y, wa, wb, 1, 10, 1);
            for (d = -1; d <= 1; d += 2) for (o = 0; o < 6; o++) {
                long long off = o * 13 - 20;
                for (y = 0; y < T; y += 7) for (x = 0; x < T; x += 5) {
                    long long up = st_ref_phase(a, d, x, y, off);
                    EQ(brush_pixel(t, T, a, d, off, x, y), st_gray((int)(up % (4 * P)), wa, wb, 10, 1));
                }
            }
        }
    }
    /* the hard case is unchanged */
    EQ(st_level(0, 3, 0, 5, 5, 0, 10, 0), 255);
    EQ(st_level(0, 7, 0, 5, 5, 0, 10, 0), 0);
    /* a boundary pixel is between: white 5 / black 5, edge 1.0, symmetric and white priority */
    EQ(st_gray(4, 5, 5, 10, 1), 255);
    EQ(st_gray(5, 5, 5, 10, 1), 128);          /* first black pixel: half a ramp */
    EQ(st_gray(9, 5, 5, 10, 1), 128);
    EQ(st_gray(6, 5, 5, 10, 1), 0);
    EQ(st_gray(4, 5, 5, 10, 0) < 255 && st_gray(4, 5, 5, 10, 0) > 128, 1);
    EQ(st_gray(5, 5, 5, 10, 0) > 0 && st_gray(5, 5, 5, 10, 0) < 128, 1);
}

static void fade(void)
{
    int b, d, prev;
    EQ(st_mix(1, 1), 188);                       /* #BCBCBC, as on Android */
    EQ(st_mix(9, 1) > st_mix(1, 1), 1);
    EQ(st_mix(1, 9) < st_mix(1, 1), 1);
    EQ(st_mix(200, 1) <= 255 && st_mix(1, 200) >= 0, 1);
    for (b = 1; b <= 256; b++) {
        prev = 256;
        EQ(st_fade_alpha(0, b) >= 128, 1);       /* nearly opaque at the edge */
        for (d = 0; d < b; d++) {
            int a = st_fade_alpha(d, b);
            EQ(a >= 0 && a <= 255 && a <= prev, 1);   /* never rises inward */
            prev = a;
        }
        EQ(st_fade_alpha(b, b), 0);
        EQ(st_fade_alpha(b - 1, b) <= 128, 1);
        EQ(st_fade_alpha(-1, b), 0);
    }
}

static double frand(unsigned *s) { *s = *s * 1664525u + 1013904223u; return (*s >> 8) / 16777216.0; }

static void rotate(void)
{
    static unsigned char tex[4][3000];
    unsigned seed = 7;
    int it, x, y, w = 160, h = 120;
    for (it = 0; it < 400; it++) {
        double t = frand(&seed) * 6.2831853 - 3.1415926, px = frand(&seed) * w, py = frand(&seed) * h;
        double flow = (frand(&seed) - 0.5) * 3000, comp = (frand(&seed) - 0.5) * 500;
        int wa = 1 + (int)(frand(&seed) * 20), wb = 1 + (int)(frand(&seed) * 20), P = wa + wb;
        int aa = it % 2, edge = 1 + it % 10, prio = (it / 2) % 2;
        double cx = cos(t), cy = -sin(t), k = st_rot_k(t, px, py, flow, comp), kk = fmod(k, P);
        int col = fabs(cy) > fabs(cx), j, kpad = (col ? w : h) + 2 * P + 4, len = (col ? h : w) + 2 * kpad;
        double cm = col ? cy : cx, co = col ? cx : cy;
        if (kk < 0) kk += P;
        EQ(len <= 3000, 1);
        /* u = cx*x + cy*y - k, the field written two ways */
        for (y = 0; y < h; y += 17) for (x = 0; x < w; x += 13)
            EQ(fabs(st_rot_u(t, px, py, flow, comp, x, y) - (cx * x + cy * y - k)) < 1e-6, 1);
        for (j = 0; j < 4; j++) st_rot_tex(tex[j], len, -kpad, cm, j, wa, wb, aa, edge, prio);
        for (y = 0; y < h; y++) for (x = 0; x < w; x++) {
            int m, jj, line = col ? x : y, pos = col ? y : x, idx, lvl;
            double u = cx * x + cy * y - kk, up;
            st_rot_line(cm, co, kk, line, &m, &jj);
            EQ(jj >= 0 && jj < 4, 1);
            idx = pos - m + kpad;
            EQ(idx >= 0 && idx < len, 1);
            lvl = tex[jj][idx];
            /* the copy is the field sampled at most an eighth of a pixel of cmain away */
            up = cm * ((pos - m) - jj / 4.0);
            EQ(fabs(up - u) <= 0.125 * fabs(cm) + 1e-9, 1);
            EQ(lvl, st_f(cm * ((pos - m) - jj / 4.0), wa, wb, aa, edge, prio));
        }
        /* moving the pivot with the compensation leaves the field where it was */
        {
            double px2 = px + 31.5, py2 = py - 12.25, c2 = comp + cx * 31.5 + cy * -12.25;
            for (y = 0; y < h; y += 29) for (x = 0; x < w; x += 31)
                EQ(fabs(st_rot_u(t, px2, py2, flow, c2, x, y) - st_rot_u(t, px, py, flow, comp, x, y)) < 1e-6, 1);
        }
    }
    /* st_f: hard stripes sample the centre; the angle 0 case equals the integer rule */
    for (x = -50; x < 50; x++) {
        EQ(st_f(x + 0.5, 3, 4, 0, 10, 0), st_is_a(0, x, 0, 3, 4) ? 255 : 0);
        EQ(st_f(x + 0.5, 5, 5, 1, 10, 1), st_gray(x, 5, 5, 10, 1));
        EQ(st_f(x + 0.5, 3, 4, 1, 4, 0), st_gray(x, 3, 4, 4, 0));
    }
    /* a quarter-pixel line table: rounding of the start and floor division of negatives */
    {
        int m, j;
        st_rot_line(1, 0, 3.0, 0, &m, &j); EQ(m, 3); EQ(j, 0);
        st_rot_line(1, 0, 3.26, 0, &m, &j); EQ(m, 3); EQ(j, 1);
        st_rot_line(1, 0, -0.3, 0, &m, &j); EQ(m, -1); EQ(j, 3);   /* -0.3 -> -0.25 */
        st_rot_line(1, 0, -3.0, 0, &m, &j); EQ(m, -3); EQ(j, 0);
        st_rot_line(-1, 0, 3.0, 0, &m, &j); EQ(m, -3); EQ(j, 0);
        st_rot_line(1, -1, 2.0, 3, &m, &j); EQ(m, 5); EQ(j, 0);
    }
}

static void slow(void)
{
    unsigned long long seeds[] = { 1, 2, 12345, 0xDEADBEEFCAFEULL };
    int si, i, neg = 0, pos = 0;
    for (si = 0; si < 4; si++) {
        double prevf = 0, prevr = 0, pp[2] = { 0, 0 }, mx = 0;
        for (i = 0; i < 20000; i++) {          /* 20 s... 10 minutes at 1/32 s */
            double t = i / 32.0, f = st_flow_speed(t, seeds[si]), r = st_rot_speed(t, seeds[si]), pv[2];
            st_pivot(t, 1920, 1080, seeds[si], pv);
            EQ(fabs(f) <= 20 + 1e-9 && fabs(r) <= 5 + 1e-9, 1);
            EQ(pv[0] >= 1920 * 0.08 - 1e-9 && pv[0] <= 1920 * 0.92 + 1e-9, 1);
            EQ(pv[1] >= 1080 * 0.08 - 1e-9 && pv[1] <= 1080 * 0.92 + 1e-9, 1);
            if (i) {                            /* smooth: no jumps from step to step */
                EQ(fabs(f - prevf) < 0.6 && fabs(r - prevr) < 0.15, 1);
                EQ(hypot(pv[0] - pp[0], pv[1] - pp[1]) < 12, 1);
                if (hypot(pv[0] - pp[0], pv[1] - pp[1]) > mx) mx = hypot(pv[0] - pp[0], pv[1] - pp[1]);
            }
            prevf = f; prevr = r; pp[0] = pv[0]; pp[1] = pv[1];
            if (f < 0) neg++; else pos++;
        }
        EQ(st_flow_speed(10.5, seeds[si]), st_flow_speed(10.5, seeds[si]));   /* deterministic */
    }
    EQ(neg > 20000 && pos > 20000, 1);          /* it reverses: both signs occur */
    EQ(st_flow_speed(5, 1) != st_flow_speed(5, 2), 1);
    {   /* the map is odd and reaches the ends of the range */
        double big = 0;
        for (i = 0; i < 20000; i++) { double f = fabs(st_flow_speed(i / 32.0, 3)); if (f > big) big = f; }
        EQ(big > 10, 1);
    }
}

int main(void)
{
    rotate();
    slow();
    antialias();
    fade();
    tiles();
    rule();
    split();
    printf("%d checks, %d failed\n", n, fails);
    return fails != 0;
}
