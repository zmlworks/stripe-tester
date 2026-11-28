/*
 * StripeTester - moving stripe test pattern (two colours, any widths, any angle, random split).
 * Vertical and horizontal stripes use a pattern brush whose origin moves every frame; any other angle
 * copies one row (or column) at a time from a short line of levels.
 * MIT License, Copyright (c) 2026 zmlworks
 */
#define _WIN32_WINNT 0x0A00
#define _WIN32_IE 0x0600
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <dwmapi.h>
#include <math.h>
#include "logic.h"

#define MAIN_CLASS L"zmlworks.StripeTester"
#define SET_CLASS  L"zmlworks.StripeTester.Settings"
#define SEC        L"Stripe"

#define W_MAX      200
#define SPEED_MAX  5000
#define FADE_MAX   256
#define TIMER_ID   1

enum {
    ID_BW = 100, ID_TWO, ID_COLA, ID_COLB, ID_WA, ID_WB, ID_SPEED, ID_ANGLE, ID_DIR,
    ID_SPLIT, ID_COUNT, ID_AUTO, ID_RESHUFFLE, ID_PAUSE, ID_GOWIN, ID_GOFULL,
    ID_AA, ID_AAEDGE, ID_AAVAL, ID_AAWHITE, ID_FADE, ID_FADEW,
    ID_FPS, ID_CAP, ID_ROT, ID_ROTBAR, ID_ROTVAL, ID_ROTDIR, ID_MASTER,
    ID_SPIN = 200,
    ID_RON = 500, ID_RRNG = 510, ID_RRNGV = 520, ID_RSPD = 530, ID_RSPDV = 540   /* + 0..3 */
};

typedef struct {
    int mode;                 /* 0 white/black, 1 two colours */
    int ca, cb;               /* COLORREF of the two-colour mode */
    int wa, wb, speed;
    int angle, dirmode;       /* dirmode 0 first, 1 opposite, 2 random */
    int split, count, autosec;
    int aa, aaedge, aawhite;  /* white/black only: anti-alias, ramp width in 0.1 px, keep white 255 */
    int fade, fadew;          /* white/black only: edge fade on/off and width in px */
    int rot, rotspd, rotcw;   /* rotation, speed in 0.01 deg/s, clockwise */
    int ron[4], rng[4], rsp[4];   /* random change of flow, rotation, pivot, widths: on, range, change speed in 0.01 */
    int fps, cap;             /* show the frame rate; frame rate cap, index into kCap */
    int wx, wy, ww, wh;       /* window placement when not full screen */
} Cfg;

static Cfg gc = { 0, RGB(255, 160, 0), RGB(0, 40, 140), 5, 5, 10, 0, 0, 0, 6, 0,
                  0, 10, 0, 0, 64, 0, 50, 1, { 0 }, { 20, 500, 100, 3 }, { 100, 100, 100, 100 }, 0, 0,
                  CW_USEDEFAULT, CW_USEDEFAULT, 1280, 720 };

static const int     kCap[4] = { 0, 60, 30, 20 };
static const wchar_t *kRname[4] = { L"流れの速さ", L"回転の速さ", L"回転の軸の移動", L"幅" };
static const wchar_t *kRon[4] = { L"RandomFlow", L"RandomRotation", L"RandomPivot", L"RandomWidth" };
static const wchar_t *kRrng[4] = { L"FlowRange", L"RotationRange", L"PivotRange", L"WidthRange" };
static const wchar_t *kRspd[4] = { L"FlowChange", L"RotationChange", L"PivotChange", L"WidthChange" };
static const int     kRlo[4] = { 1, 10, 10, 1 }, kRhi[4] = { 500, 9000, 100, 50 };

static HINSTANCE gInst;
static HWND      gMain, gSet;
static int       gWA, gWB;                     /* the widths in use: the settings plus the random change */
static HFONT     gFont;
static HBRUSH    gBrush[4];
static HBITMAP   gFadeBmp[4];                  /* top, bottom, left, right bands */
static RECT      gFadeRc[4];
static int       gFadeW, gFadeH, gFadeBlur, gFadeMix = -1;
static HDC       gMem;
static HDC       gRotDc;                       /* source lines of the rotating pattern */
static HBITMAP   gRotBmp;
static DWORD    *gRotBits;
static int       gRotCol, gRotLen, gRotOn, gCW, gCH;
static unsigned char gRotKey[48];
static double    gTheta, gPx, gPy, gComp, gTr[4], gCx, gCy, gK, gDTheta, gDK;
static unsigned long long gWseed = 1;
static int       gFrames, gDraws;
static LONGLONG  gFpsT0;
static wchar_t   gFpsTxt[48] = L"FPS";
static HFONT     gFpsFont;
static int       gTile[4], gDpi = 96, gSync, gPaused, gFull;
static int       gDir = 1;                     /* resolved direction of the single pattern */
static unsigned  gSeed;
static Region    gReg[MAX_REGIONS];
static int       gNreg;
static double    gPos, gSince;
static long long gOff, gOffD;                    /* offset along x, and for diagonal regions */
static LONGLONG  gLast, gFreq;
static RECT      gWin;                         /* windowed rectangle */
static COLORREF  gCust[16];
static wchar_t   gIni[MAX_PATH];

static const wchar_t *kAngle[4] = {
    L"0° 縦縞（左右に流れる）", L"45° 斜め縞 ＼（右上と左下へ流れる）",
    L"90° 横縞（上下に流れる）", L"135° 斜め縞 ／（左上と右下へ流れる）"
};
static const wchar_t *kDir[4][2] = {
    { L"→ 右へ", L"← 左へ" }, { L"↗ 右上へ", L"↙ 左下へ" },
    { L"↑ 上へ", L"↓ 下へ" }, { L"↖ 左上へ", L"↘ 右下へ" }
};

static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static int S(int n) { return MulDiv(n, gDpi, 96); }

static unsigned newseed(void)
{
    LARGE_INTEGER q;
    QueryPerformanceCounter(&q);
    return (unsigned)q.LowPart * 2654435761u ^ GetTickCount();
}

/* ---- ini ---- */

static int geti(const wchar_t *k, int d, int lo, int hi)
{
    return clampi((int)GetPrivateProfileIntW(SEC, k, d, gIni), lo, hi);
}

static void puti(const wchar_t *k, int v)
{
    wchar_t b[16];
    wsprintfW(b, L"%d", v);
    WritePrivateProfileStringW(SEC, k, b, gIni);
}

static void load(void)
{
    int i;
    int n = GetModuleFileNameW(NULL, gIni, MAX_PATH);
    while (n > 0 && gIni[n - 1] != L'.') n--;
    lstrcpyW(gIni + n, L"ini");
    gc.mode = geti(L"Mode", 0, 0, 1);
    gc.ca = geti(L"ColorA", gc.ca, 0, 0xFFFFFF);
    gc.cb = geti(L"ColorB", gc.cb, 0, 0xFFFFFF);
    gc.wa = geti(L"WidthA", 5, 1, W_MAX);
    gc.wb = geti(L"WidthB", 5, 1, W_MAX);
    gc.speed = geti(L"Speed", 10, 1, SPEED_MAX);
    gc.angle = geti(L"Angle", 0, 0, 3);
    gc.dirmode = geti(L"Direction", 0, 0, 2);
    gc.split = geti(L"Split", 0, 0, 1);
    gc.count = geti(L"Count", 6, 2, MAX_REGIONS);
    gc.autosec = geti(L"AutoSeconds", 0, 0, 600);
    gc.aa = geti(L"AntiAlias", 0, 0, 1);
    gc.aaedge = geti(L"EdgeTenths", 10, 1, 10);
    gc.aawhite = geti(L"WhitePriority", 0, 0, 1);
    gc.fps = geti(L"ShowFps", 0, 0, 1);
    gc.cap = geti(L"FpsCap", 0, 0, 3);
    gc.rot = geti(L"Rotate", 0, 0, 1);
    gc.rotspd = geti(L"RotateSpeed", 50, 0, 9000);
    gc.rotcw = geti(L"RotateClockwise", 1, 0, 1);
    for (i = 0; i < 4; i++) {
        gc.ron[i] = geti(kRon[i], 0, 0, 1);
        gc.rng[i] = geti(kRrng[i], gc.rng[i], kRlo[i], kRhi[i]);
        gc.rsp[i] = geti(kRspd[i], 100, 10, 500);
    }
    gc.fade = geti(L"EdgeFade", 0, 0, 1);
    gc.fadew = geti(L"EdgeFadeWidth", 64, 0, FADE_MAX);
    gc.ww = geti(L"WindowW", 1280, 200, 20000);
    gc.wh = geti(L"WindowH", 720, 150, 20000);
    gc.wx = (int)GetPrivateProfileIntW(SEC, L"WindowX", CW_USEDEFAULT, gIni);
    gc.wy = (int)GetPrivateProfileIntW(SEC, L"WindowY", CW_USEDEFAULT, gIni);
    if (gc.wx != CW_USEDEFAULT) {
        RECT r = { gc.wx, gc.wy, gc.wx + gc.ww, gc.wy + gc.wh };
        if (!MonitorFromRect(&r, MONITOR_DEFAULTTONULL)) gc.wx = gc.wy = CW_USEDEFAULT;
    }
}

static void save(void)
{
    int i;
    puti(L"Mode", gc.mode); puti(L"ColorA", gc.ca); puti(L"ColorB", gc.cb);
    puti(L"WidthA", gc.wa); puti(L"WidthB", gc.wb); puti(L"Speed", gc.speed);
    puti(L"Angle", gc.angle); puti(L"Direction", gc.dirmode);
    puti(L"Split", gc.split); puti(L"Count", gc.count); puti(L"AutoSeconds", gc.autosec);
    puti(L"AntiAlias", gc.aa); puti(L"EdgeTenths", gc.aaedge); puti(L"WhitePriority", gc.aawhite);
    puti(L"ShowFps", gc.fps); puti(L"FpsCap", gc.cap);
    puti(L"Rotate", gc.rot); puti(L"RotateSpeed", gc.rotspd); puti(L"RotateClockwise", gc.rotcw);
    for (i = 0; i < 4; i++) {
        puti(kRon[i], gc.ron[i]); puti(kRrng[i], gc.rng[i]); puti(kRspd[i], gc.rsp[i]);
    }
    puti(L"EdgeFade", gc.fade); puti(L"EdgeFadeWidth", gc.fadew);
    puti(L"WindowX", gWin.left); puti(L"WindowY", gWin.top);
    puti(L"WindowW", gWin.right - gWin.left); puti(L"WindowH", gWin.bottom - gWin.top);
}

/* ---- pattern ---- */

static void colors(COLORREF *a, COLORREF *b)
{
    *a = gc.mode ? (COLORREF)gc.ca : RGB(255, 255, 255);
    *b = gc.mode ? (COLORREF)gc.cb : RGB(0, 0, 0);
}

/* widths of a brush tile: a diagonal stripe of perpendicular width w is w * sqrt(2) wide along x */
static int along(int angle, int w) { return angle & 1 ? (int)(w * 1.41421356 + 0.5) : w; }

static void rebuild(void)
{
    COLORREF ca, cb;
    int i, x, y;
    BITMAPINFO bi = { { sizeof(BITMAPINFOHEADER), 0, 0, 1, 32, BI_RGB } };

    colors(&ca, &cb);
    for (i = 0; i < 4; i++) {
        DWORD *bits;
        HBITMAP bmp;
        int wa = clampi(along(i, gWA), 1, 400), wb = clampi(along(i, gWB), 1, 400), t = st_tile(wa, wb);
        gTile[i] = t;
        bi.bmiHeader.biWidth = t;
        bi.bmiHeader.biHeight = -t;
        bmp = CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, (void **)&bits, NULL, 0);
        if (!bmp) continue;
        for (y = 0; y < t; y++)
            for (x = 0; x < t; x++) {
                COLORREF c = ca;
                if (!gc.mode) {
                    int g = st_level(i, x, y, wa, wb, gc.aa, gc.aaedge, gc.aawhite);
                    c = RGB(g, g, g);
                } else if (!st_is_a(i, x, y, wa, wb)) {
                    c = cb;
                }
                bits[y * t + x] = (GetRValue(c) << 16) | (GetGValue(c) << 8) | GetBValue(c);
            }
        if (gBrush[i]) DeleteObject(gBrush[i]);
        gBrush[i] = CreatePatternBrush(bmp);
        DeleteObject(bmp);
    }
}

/* the widths in use: the settings, plus the random change when it is on; returns whether they moved */
static int widths(void)
{
    int a = gc.wa, b = gc.wb;
    if (gc.ron[3]) {
        a = clampi(a + (int)floor(gc.rng[3] * st_flow_speed(gTr[3], gWseed ^ 1) / 20 + 0.5), 1, W_MAX);
        b = clampi(b + (int)floor(gc.rng[3] * st_flow_speed(gTr[3], gWseed ^ 2) / 20 + 0.5), 1, W_MAX);
    }
    if (a == gWA && b == gWB) return 0;
    gWA = a;
    gWB = b;
    return 1;
}

static void fade_free(void)
{
    int i;
    for (i = 0; i < 4; i++) {
        if (gFadeBmp[i]) DeleteObject(gFadeBmp[i]);
        gFadeBmp[i] = NULL;
    }
    gFadeBlur = 0;
}

/* four premultiplied ARGB bands; the top and bottom ones include the corners */
static HBITMAP fade_band(int w, int h, int top, int left, int right, int bottom, int blur, int grey)
{
    BITMAPINFO bi = { { sizeof(BITMAPINFOHEADER), 0, 0, 1, 32, BI_RGB } };
    DWORD *bits;
    HBITMAP bmp;
    int x, y;
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bmp = CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, (void **)&bits, NULL, 0);
    if (!bmp) return NULL;
    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++) {
            int d = 1 << 20, a, g;
            if (top) d = y < d ? y : d;
            if (bottom) d = h - 1 - y < d ? h - 1 - y : d;
            if (left) d = x < d ? x : d;
            if (right) d = w - 1 - x < d ? w - 1 - x : d;
            a = st_fade_alpha(d, blur);
            g = (grey * a + 127) / 255;
            bits[y * w + x] = ((DWORD)a << 24) | (g << 16) | (g << 8) | g;
        }
    return bmp;
}

static void fade_update(void)
{
    RECT rc;
    int w, h, blur, mix, on = !gc.mode && gc.fade && gc.fadew > 0;

    GetClientRect(gMain, &rc);
    w = rc.right;
    h = rc.bottom;
    blur = on ? clampi(gc.fadew, 1, (w < h ? w : h) / 2) : 0;
    mix = st_mix(gWA, gWB);
    if (blur == gFadeBlur && (!blur || (w == gFadeW && h == gFadeH && mix == gFadeMix))) return;
    fade_free();
    if (blur < 1) return;
    gFadeW = w; gFadeH = h; gFadeBlur = blur; gFadeMix = mix;
    SetRect(&gFadeRc[0], 0, 0, w, blur);
    SetRect(&gFadeRc[1], 0, h - blur, w, h);
    SetRect(&gFadeRc[2], 0, blur, blur, h - blur);
    SetRect(&gFadeRc[3], w - blur, blur, w, h - blur);
    gFadeBmp[0] = fade_band(w, blur, 1, 1, 1, 0, blur, mix);
    gFadeBmp[1] = fade_band(w, blur, 0, 1, 1, 1, blur, mix);
    gFadeBmp[2] = fade_band(blur, h - 2 * blur, 0, 1, 0, 0, blur, mix);
    gFadeBmp[3] = fade_band(blur, h - 2 * blur, 0, 0, 1, 0, blur, mix);
}

static void fade_draw(HDC dc)
{
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    int i;
    for (i = 0; i < 4; i++) {
        const RECT *r = &gFadeRc[i];
        if (!gFadeBmp[i] || r->bottom <= r->top) continue;
        SelectObject(gMem, gFadeBmp[i]);
        AlphaBlend(dc, r->left, r->top, r->right - r->left, r->bottom - r->top,
                   gMem, 0, 0, r->right - r->left, r->bottom - r->top, bf);
    }
}

/* ---- any angle: rows (or columns) copied from one long line of levels ---- */

static void rot_update(void)
{
    gCx = cos(gTheta);
    gCy = -sin(gTheta);
    gK = st_rot_k(gTheta, gPx, gPy, gDir * gPos, gComp);
}

static void rot_reset(void)
{
    gTheta = gc.angle * 3.14159265358979 / 4;
    gPx = gCW / 2.0;
    gPy = gCH / 2.0;
    gComp = 0;
    gDTheta = 1e9;
    rot_update();
}

static void rot_tex(int col, double cm)
{
    int wa = gWA, wb = gWB, kpad = (col ? gCW : gCH) + 2 * (wa + wb) + 4;
    int len = (col ? gCH : gCW) + 2 * kpad, i, j;
    COLORREF ca, cb;
    unsigned char *lv;
    struct { double cm; int len, wa, wb, mode, aa, edge, prio; COLORREF ca, cb; } k;

    colors(&ca, &cb);
    memset(&k, 0, sizeof k);
    k.cm = cm; k.len = len; k.wa = wa; k.wb = wb; k.mode = gc.mode;
    k.aa = gc.aa; k.edge = gc.aaedge; k.prio = gc.aawhite; k.ca = ca; k.cb = cb;
    if (!gRotBmp || gRotCol != col || gRotLen != len) {
        BITMAPINFO bi = { { sizeof(BITMAPINFOHEADER), 0, 0, 1, 32, BI_RGB } };
        HBITMAP old = gRotBmp;
        bi.bmiHeader.biWidth = col ? 4 : len;
        bi.bmiHeader.biHeight = col ? -len : -4;
        gRotBmp = CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, (void **)&gRotBits, NULL, 0);
        SelectObject(gRotDc, gRotBmp);
        if (old) DeleteObject(old);
        gRotCol = col;
        gRotLen = len;
        memset(gRotKey, 0, sizeof gRotKey);
    }
    if (!memcmp(gRotKey, &k, sizeof k)) return;
    memcpy(gRotKey, &k, sizeof k);
    lv = HeapAlloc(GetProcessHeap(), 0, len);
    if (!lv) return;
    for (j = 0; j < 4; j++) {
        st_rot_tex(lv, len, -kpad, cm, j, wa, wb, !gc.mode && gc.aa, gc.aaedge, gc.aawhite);
        for (i = 0; i < len; i++) {
            COLORREF c = gc.mode ? (lv[i] == 255 ? ca : cb) : RGB(lv[i], lv[i], lv[i]);
            gRotBits[col ? i * 4 + j : j * len + i] = (GetRValue(c) << 16) | (GetGValue(c) << 8) | GetBValue(c);
        }
    }
    HeapFree(GetProcessHeap(), 0, lv);
}

static void draw_rot(HDC dc)
{
    int col = fabs(gCy) > fabs(gCx), kpad, m, j, n;
    double cm = col ? gCy : gCx, co = col ? gCx : gCy, p = gWA + gWB, k = fmod(gK, p);

    if (k < 0) k += p;
    rot_tex(col, cm);
    kpad = (col ? gCW : gCH) + 2 * (int)p + 4;
    for (n = 0; n < (col ? gCW : gCH); n++) {
        st_rot_line(cm, co, k, n, &m, &j);
        if (col) BitBlt(dc, n, 0, 1, gCH, gRotDc, j, kpad - m, SRCCOPY);
        else     BitBlt(dc, 0, n, gCW, 1, gRotDc, kpad - m, j, SRCCOPY);
    }
    gDTheta = gTheta;
    gDK = gK;
}

static void draw_fps(HDC dc)
{
    RECT r = { S(6), S(6), S(6) + S(190), S(6) + S(24) };
    HFONT old = (HFONT)SelectObject(dc, gFpsFont);
    SetBkColor(dc, RGB(0, 0, 0));
    SetTextColor(dc, RGB(255, 255, 255));
    ExtTextOutW(dc, r.left + S(4), r.top + S(2), ETO_OPAQUE, &r, gFpsTxt, lstrlenW(gFpsTxt), NULL);
    SelectObject(dc, old);
}

static void relayout(void)
{
    RECT rc;
    GetClientRect(gMain, &rc);
    fade_update();
    gCW = rc.right;
    gCH = rc.bottom;
    gRotOn = !gc.split && (gc.rot || gc.ron[1] || (gc.angle & 1));
    if (gRotOn) rot_update();
    if (gc.split) {
        gNreg = st_split(gReg, gc.count, rc.right, rc.bottom, gSeed);
    } else {
        Region r = { 0, 0, rc.right, rc.bottom, gc.angle, gDir };
        gReg[0] = r;
        gNreg = 1;
    }
}

static void draw(HDC dc)
{
    int i, ox, oy;
    gDraws++;
    if (gRotOn) draw_rot(dc);
    for (i = 0; i < gNreg && !gRotOn; i++) {
        const Region *r = &gReg[i];
        SelectObject(dc, gBrush[r->angle]);
        st_origin(r->angle, r->dir, r->angle & 1 ? gOffD : gOff, gTile[r->angle], &ox, &oy);
        SetBrushOrgEx(dc, ox, oy, NULL);
        PatBlt(dc, r->x, r->y, r->w, r->h, PATCOPY);
    }
    if (gFadeBlur) fade_draw(dc);
    if (gc.fps) draw_fps(dc);
}

static void redraw(void) { InvalidateRect(gMain, NULL, FALSE); }

static void pick_dir(void)
{
    gDir = gc.dirmode == 0 ? 1 : gc.dirmode == 1 ? -1 : ((newseed() >> 7) & 1 ? 1 : -1);
}

static void reshuffle(void)
{
    gSeed = newseed();
    gWseed = ((unsigned long long)newseed() << 32) | newseed();
    pick_dir();
    gSince = 0;
    relayout();
    redraw();
}

/* ---- settings window ---- */

static HWND ctl(const wchar_t *cls, const wchar_t *txt, DWORD style, DWORD ex,
                int x, int y, int w, int h, int id)
{
    HWND c = CreateWindowExW(ex, cls, txt, WS_CHILD | WS_VISIBLE | style, S(x), S(y), S(w), S(h),
                             gSet, (HMENU)(INT_PTR)id, gInst, NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)gFont, TRUE);
    return c;
}

static void number(const wchar_t *label, int y, int id, int lo, int hi, int val, int lx, int ex)
{
    HWND e, u;
    ctl(L"STATIC", label, SS_CENTERIMAGE, 0, lx, y, ex - lx - 6, 24, -1);
    e = ctl(L"EDIT", L"", WS_TABSTOP | ES_NUMBER | ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, ex, y, 62, 24, id);
    u = ctl(UPDOWN_CLASSW, NULL, UDS_SETBUDDYINT | UDS_ALIGNRIGHT | UDS_ARROWKEYS | UDS_NOTHOUSANDS,
            0, 0, 0, 0, 0, ID_SPIN + id);
    SendMessageW(u, UDM_SETBUDDY, (WPARAM)e, 0);
    SendMessageW(u, UDM_SETRANGE32, lo, hi);
    SendMessageW(u, UDM_SETPOS32, 0, val);
}

static void fill_dir(void)
{
    HWND c = GetDlgItem(gSet, ID_DIR);
    SendMessageW(c, CB_RESETCONTENT, 0, 0);
    SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)kDir[gc.angle][0]);
    SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)kDir[gc.angle][1]);
    SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"ランダム");
    SendMessageW(c, CB_SETCURSEL, gc.dirmode, 0);
}

/* trackbar position <-> value: logarithmic between lo and hi */
static int lv(int i, double lo, double hi) { return (int)(lo * pow(hi / lo, i / 100.0) + 0.5); }
static int li(int v, double lo, double hi) { return (int)(100 * log(v / lo) / log(hi / lo) + 0.5); }
static int rot_idx(int v) { return v <= 0 ? 0 : clampi((int)(1 + 99 * log(v / 10.0) / log(900.0) + 0.5), 1, 100); }
static int rot_val(int i) { return i <= 0 ? 0 : (int)(10 * pow(900.0, (i - 1) / 99.0) + 0.5); }

static void check(int id, int on) { CheckDlgButton(gSet, id, on ? BST_CHECKED : BST_UNCHECKED); }
static void enable(int id, int on) { EnableWindow(GetDlgItem(gSet, id), on); }

static void sync_ui(void)
{
    int i, all = 1, sp = gc.split;
    wchar_t b[32];
    if (!gSet) return;
    gSync = 1;
    CheckRadioButton(gSet, ID_BW, ID_TWO, gc.mode ? ID_TWO : ID_BW);
    enable(ID_COLA, gc.mode);
    enable(ID_COLB, gc.mode);
    InvalidateRect(GetDlgItem(gSet, ID_COLA), NULL, FALSE);
    InvalidateRect(GetDlgItem(gSet, ID_COLB), NULL, FALSE);
    SetDlgItemInt(gSet, ID_WA, gc.wa, FALSE);
    SetDlgItemInt(gSet, ID_WB, gc.wb, FALSE);
    SetDlgItemInt(gSet, ID_SPEED, gc.speed, FALSE);
    SetDlgItemInt(gSet, ID_COUNT, gc.count, FALSE);
    SetDlgItemInt(gSet, ID_AUTO, gc.autosec, FALSE);
    SendDlgItemMessageW(gSet, ID_ANGLE, CB_SETCURSEL, gc.angle, 0);
    SendDlgItemMessageW(gSet, ID_CAP, CB_SETCURSEL, gc.cap, 0);
    fill_dir();
    enable(ID_ANGLE, !sp);
    enable(ID_DIR, !sp);
    check(ID_FPS, gc.fps);
    check(ID_ROT, gc.rot);
    SendDlgItemMessageW(gSet, ID_ROTBAR, TBM_SETPOS, TRUE, rot_idx(gc.rotspd));
    SendDlgItemMessageW(gSet, ID_ROTDIR, CB_SETCURSEL, !gc.rotcw, 0);
    if (gc.rotspd < 100) wsprintfW(b, L"%d °/分", gc.rotspd * 3 / 5);
    else                 wsprintfW(b, L"%d.%d °/秒", gc.rotspd / 100, gc.rotspd % 100 / 10);
    SetDlgItemTextW(gSet, ID_ROTVAL, b);
    enable(ID_ROT, !sp);
    enable(ID_ROTBAR, !sp && gc.rot);
    enable(ID_ROTVAL, !sp && gc.rot);
    enable(ID_ROTDIR, !sp && gc.rot);
    for (i = 0; i < 4; i++) {
        int v = gc.rng[i], off = sp && (i == 1 || i == 2), on = gc.ron[i] && !off;   /* split has no rotation */
        all &= gc.ron[i];
        check(ID_RON + i, gc.ron[i]);
        enable(ID_RON + i, !off);
        SendDlgItemMessageW(gSet, ID_RRNG + i, TBM_SETPOS, TRUE, i < 2 ? li(v, kRlo[i], kRhi[i]) : v);
        SendDlgItemMessageW(gSet, ID_RSPD + i, TBM_SETPOS, TRUE, li(gc.rsp[i], 10, 500));
        if (i == 0)      wsprintfW(b, L"±%d px/秒", v);
        else if (i == 1) wsprintfW(b, L"±%d.%d °/秒", v / 100, v % 100 / 10);
        else if (i == 2) { wsprintfW(b, L"%d", v); lstrcatW(b, L" %"); }
        else             wsprintfW(b, L"±%d px", v);
        SetDlgItemTextW(gSet, ID_RRNGV + i, b);
        wsprintfW(b, L"×%d.%d", gc.rsp[i] / 100, gc.rsp[i] % 100 / 10);
        SetDlgItemTextW(gSet, ID_RSPDV + i, b);
        enable(ID_RRNG + i, on);
        enable(ID_RRNGV + i, on);
        enable(ID_RSPD + i, on);
        enable(ID_RSPDV + i, on);
    }
    check(ID_MASTER, all);
    check(ID_AA, gc.aa);
    check(ID_AAWHITE, gc.aawhite);
    check(ID_FADE, gc.fade);
    SendDlgItemMessageW(gSet, ID_AAEDGE, TBM_SETPOS, TRUE, gc.aaedge);
    wsprintfW(b, L"%d.%d px", gc.aaedge / 10, gc.aaedge % 10);
    SetDlgItemTextW(gSet, ID_AAVAL, b);
    SetDlgItemInt(gSet, ID_FADEW, gc.fadew, FALSE);
    enable(ID_AA, !gc.mode);
    enable(ID_AAEDGE, !gc.mode && gc.aa);
    enable(ID_AAVAL, !gc.mode && gc.aa);
    enable(ID_AAWHITE, !gc.mode && gc.aa);
    enable(ID_FADE, !gc.mode);
    enable(ID_FADEW, !gc.mode && gc.fade);
    enable(ID_COUNT, sp);
    enable(ID_AUTO, sp);
    check(ID_SPLIT, sp);
    check(ID_PAUSE, gPaused);
    gSync = 0;
}

static void set_pattern(void)
{
    rebuild();
    fade_update();
    redraw();
    sync_ui();
}

static void pick_color(int id)
{
    CHOOSECOLORW cc = { sizeof cc };
    int *p = id == ID_COLA ? &gc.ca : &gc.cb;
    cc.hwndOwner = gSet;
    cc.rgbResult = (COLORREF)*p;
    cc.lpCustColors = gCust;
    cc.Flags = CC_RGBINIT | CC_FULLOPEN;
    SetTimer(gMain, TIMER_ID, 16, NULL);
    if (ChooseColorW(&cc)) {
        *p = (int)cc.rgbResult;
        set_pattern();
    }
    KillTimer(gMain, TIMER_ID);
}

static void draw_swatch(const DRAWITEMSTRUCT *d)
{
    COLORREF a, b, c;
    HBRUSH br;
    int dark;
    colors(&a, &b);
    c = d->CtlID == ID_COLA ? a : b;
    br = CreateSolidBrush(c);
    FillRect(d->hDC, &d->rcItem, br);
    DeleteObject(br);
    DrawEdge(d->hDC, (RECT *)&d->rcItem, (d->itemState & ODS_SELECTED) ? EDGE_SUNKEN : EDGE_RAISED, BF_RECT);
    dark = GetRValue(c) * 3 + GetGValue(c) * 6 + GetBValue(c) < 1280;
    SetBkMode(d->hDC, TRANSPARENT);
    SetTextColor(d->hDC, (d->itemState & ODS_DISABLED) ? RGB(128, 128, 128) : dark ? RGB(255, 255, 255) : 0);
    DrawTextW(d->hDC, d->CtlID == ID_COLA ? L"色A" : L"色B", -1, (RECT *)&d->rcItem,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    if (d->itemState & ODS_FOCUS) {
        RECT r = d->rcItem;
        InflateRect(&r, -3, -3);
        DrawFocusRect(d->hDC, &r);
    }
}

static void set_num(int id, int v)
{
    switch (id) {
    case ID_WA:    gc.wa = v; widths(); rebuild(); fade_update(); redraw(); break;
    case ID_WB:    gc.wb = v; widths(); rebuild(); fade_update(); redraw(); break;
    case ID_FADEW: gc.fadew = v; fade_update(); redraw(); break;
    case ID_SPEED: gc.speed = v; break;
    case ID_COUNT: gc.count = v; relayout(); redraw(); break;
    case ID_AUTO:  gc.autosec = v; break;
    }
}

static void numeric(int id, int code)
{
    static const int lo[] = { 1, 1, 1, 2, 0, 0 }, hi[] = { W_MAX, W_MAX, SPEED_MAX, MAX_REGIONS, 600, FADE_MAX };
    int k = id == ID_WA ? 0 : id == ID_WB ? 1 : id == ID_SPEED ? 2 : id == ID_COUNT ? 3 : id == ID_AUTO ? 4 : 5, v;
    BOOL ok;
    if (gSync) return;
    v = (int)GetDlgItemInt(gSet, id, &ok, FALSE);
    if (code == EN_CHANGE && ok && v >= lo[k] && v <= hi[k]) set_num(id, v);
    if (code == EN_KILLFOCUS) {
        SetDlgItemInt(gSet, id, clampi(ok ? v : lo[k], lo[k], hi[k]), FALSE);
    }
}

static void set_paused(int p)
{
    gPaused = p;
    gLast = 0;
    if (p) {
        lstrcpyW(gFpsTxt, L"一時停止");
        if (gc.fps) redraw();
    }
    sync_ui();
}

/* open the stripe window, in a window (the settings stay beside it) or full screen (nothing else shows) */
static void show_stripes(int full)
{
    MONITORINFO mi = { sizeof mi };
    int vis = IsWindowVisible(gMain);
    if (vis && full == gFull) { SetForegroundWindow(gMain); return; }
    if (full) {
        if (vis && !gFull) GetWindowRect(gMain, &gWin);
        GetMonitorInfoW(MonitorFromWindow(vis ? gMain : gSet, MONITOR_DEFAULTTONEAREST), &mi);
        ShowWindow(gSet, SW_HIDE);
        SetWindowLongPtrW(gMain, GWL_STYLE, WS_POPUP | WS_VISIBLE);
        SetWindowPos(gMain, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top,
                     mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top,
                     SWP_FRAMECHANGED | SWP_SHOWWINDOW);
        SetForegroundWindow(gMain);
    } else {
        SetWindowLongPtrW(gMain, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
        SetWindowPos(gMain, HWND_NOTOPMOST, gWin.left, gWin.top, gWin.right - gWin.left,
                     gWin.bottom - gWin.top, SWP_FRAMECHANGED | SWP_SHOWWINDOW);
        ShowWindow(gSet, SW_SHOWNOACTIVATE);
        SetForegroundWindow(gMain);          /* the keys work in the stripe window; the settings stay on top of it */
        SetWindowPos(gSet, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
    gFull = full;
    gLast = 0;
}

/* a click, Esc or closing the stripe window: back to the settings alone */
static void hide_stripes(void)
{
    if (!gFull) GetWindowRect(gMain, &gWin);
    gFull = 0;
    ShowWindow(gMain, SW_HIDE);
    ShowWindow(gSet, SW_SHOW);
    SetForegroundWindow(gSet);
}

/* a random switch changed: widths, tiles and the rotation start over from the settings */
static void random_changed(void)
{
    widths();
    rebuild();
    fade_update();
    rot_reset();
    relayout();
    redraw();
    sync_ui();
}

static LRESULT CALLBACK set_proc(HWND w, UINT m, WPARAM wp, LPARAM lp)
{
    int id = LOWORD(wp), code = HIWORD(wp);
    switch (m) {
    case WM_COMMAND:
        switch (id) {
        case ID_BW: case ID_TWO:
            gc.mode = id == ID_TWO;
            set_pattern();
            break;
        case ID_COLA: case ID_COLB: pick_color(id); break;
        case ID_WA: case ID_WB: case ID_SPEED: case ID_COUNT: case ID_AUTO: case ID_FADEW: numeric(id, code); break;
        case ID_ANGLE:
            if (code == CBN_SELCHANGE) {
                gc.angle = (int)SendMessageW((HWND)lp, CB_GETCURSEL, 0, 0);
                rot_reset(); relayout(); redraw(); sync_ui();
            }
            break;
        case ID_DIR:
            if (code == CBN_SELCHANGE) {
                gc.dirmode = (int)SendMessageW((HWND)lp, CB_GETCURSEL, 0, 0);
                pick_dir(); relayout(); redraw(); sync_ui();
            }
            break;
        case ID_SPLIT:
            gc.split = IsDlgButtonChecked(w, ID_SPLIT) == BST_CHECKED;
            gSeed = newseed();
            relayout(); redraw(); sync_ui();
            break;
        case ID_AA: case ID_AAWHITE:
            gc.aa = IsDlgButtonChecked(w, ID_AA) == BST_CHECKED;
            gc.aawhite = IsDlgButtonChecked(w, ID_AAWHITE) == BST_CHECKED;
            set_pattern();
            break;
        case ID_FADE:
            gc.fade = IsDlgButtonChecked(w, ID_FADE) == BST_CHECKED;
            fade_update(); redraw(); sync_ui();
            break;
        case ID_FPS:
            gc.fps = IsDlgButtonChecked(w, ID_FPS) == BST_CHECKED;
            redraw();
            break;
        case ID_CAP:
            if (code == CBN_SELCHANGE) gc.cap = (int)SendMessageW((HWND)lp, CB_GETCURSEL, 0, 0);
            break;
        case ID_ROT:
            gc.rot = IsDlgButtonChecked(w, ID_ROT) == BST_CHECKED;
            rot_reset(); relayout(); redraw(); sync_ui();
            break;
        case ID_MASTER: {
            int i, on = IsDlgButtonChecked(w, ID_MASTER) == BST_CHECKED;
            for (i = 0; i < 4; i++) gc.ron[i] = on;
            random_changed();
            break;
        }
        case ID_GOWIN:  show_stripes(0); break;
        case ID_GOFULL: show_stripes(1); break;
        case ID_RESHUFFLE: reshuffle(); break;
        case ID_PAUSE: set_paused(IsDlgButtonChecked(w, ID_PAUSE) == BST_CHECKED); break;
        default:
            if (id >= ID_RON && id < ID_RON + 4) {
                gc.ron[id - ID_RON] = IsDlgButtonChecked(w, id) == BST_CHECKED;
                random_changed();
            }
        }
        return 0;
    case WM_HSCROLL: {
        int pos = (int)SendMessageW((HWND)lp, TBM_GETPOS, 0, 0), id2 = GetDlgCtrlID((HWND)lp), i = id2 % 10;
        if (id2 >= ID_RRNG && id2 < ID_RRNG + 4) gc.rng[i] = i < 2 ? lv(pos, kRlo[i], kRhi[i]) : pos;
        else if (id2 >= ID_RSPD && id2 < ID_RSPD + 4) gc.rsp[i] = lv(pos, 10, 500);
        else if (id2 == ID_ROTBAR) gc.rotspd = rot_val(pos);
        else { gc.aaedge = pos; set_pattern(); return 0; }
        sync_ui();
        return 0;
    }
    case WM_DRAWITEM:
        draw_swatch((const DRAWITEMSTRUCT *)lp);
        return TRUE;
    case WM_CLOSE:                   /* closing the settings ends the program */
        if (!gFull && IsWindowVisible(gMain)) GetWindowRect(gMain, &gWin);
        save();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

static void make_settings(void)
{
    static const int ex_style = WS_EX_CONTROLPARENT;
    RECT rc = { 0, 0, 0, 0 }, wa;
    int i;
    HWND c;
    DWORD st = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;

    gFont = CreateFontW(-MulDiv(9, gDpi, 72), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                        CLEARTYPE_QUALITY, 0, L"Yu Gothic UI");
    rc.right = S(440);
    rc.bottom = S(654);
    AdjustWindowRectExForDpi(&rc, st, FALSE, ex_style, gDpi);
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    gSet = CreateWindowExW(ex_style, SET_CLASS, L"縞試験機 設定", st, wa.left + S(24), wa.top + S(24),
                           rc.right - rc.left, rc.bottom - rc.top, NULL, NULL, gInst, NULL);

    ctl(L"BUTTON", L"ウィンドウで開始", BS_PUSHBUTTON | WS_TABSTOP, 0, 12, 8, 206, 30, ID_GOWIN);
    ctl(L"BUTTON", L"全画面で開始", BS_PUSHBUTTON | WS_TABSTOP, 0, 222, 8, 206, 30, ID_GOFULL);
    ctl(L"BUTTON", L"白黒", BS_AUTORADIOBUTTON | WS_GROUP | WS_TABSTOP, 0, 12, 44, 62, 24, ID_BW);
    ctl(L"BUTTON", L"二色", BS_AUTORADIOBUTTON, 0, 78, 44, 62, 24, ID_TWO);
    ctl(L"BUTTON", L"", BS_OWNERDRAW | WS_TABSTOP, 0, 156, 44, 86, 24, ID_COLA);
    ctl(L"BUTTON", L"", BS_OWNERDRAW | WS_TABSTOP, 0, 254, 44, 86, 24, ID_COLB);
    number(L"A の幅 (px)", 72, ID_WA, 1, W_MAX, gc.wa, 12, 100);
    number(L"B の幅 (px)", 72, ID_WB, 1, W_MAX, gc.wb, 190, 278);
    number(L"速さ (px/秒)", 100, ID_SPEED, 1, SPEED_MAX, gc.speed, 12, 100);
    ctl(L"BUTTON", L"FPS表示", BS_AUTOCHECKBOX | WS_TABSTOP, 0, 190, 100, 90, 24, ID_FPS);
    ctl(L"STATIC", L"上限", SS_CENTERIMAGE, 0, 284, 100, 36, 24, -1);
    c = ctl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, 0, 322, 100, 106, 200, ID_CAP);
    SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"上限なし");
    SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"60");
    SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"30");
    SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"20");
    ctl(L"STATIC", L"角度", SS_CENTERIMAGE, 0, 12, 128, 80, 24, -1);
    c = ctl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, 0, 100, 128, 328, 200, ID_ANGLE);
    for (i = 0; i < 4; i++) SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)kAngle[i]);
    ctl(L"STATIC", L"向き", SS_CENTERIMAGE, 0, 12, 156, 80, 24, -1);
    ctl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, 0, 100, 156, 328, 200, ID_DIR);
    ctl(L"BUTTON", L"アンチエイリアス", BS_AUTOCHECKBOX | WS_TABSTOP, 0, 12, 190, 140, 24, ID_AA);
    ctl(L"STATIC", L"境目の幅", SS_CENTERIMAGE, 0, 156, 190, 54, 24, -1);
    c = ctl(TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_NOTICKS | WS_TABSTOP, 0, 212, 190, 130, 24, ID_AAEDGE);
    SendMessageW(c, TBM_SETRANGE, TRUE, MAKELPARAM(1, 10));
    ctl(L"STATIC", L"", SS_CENTERIMAGE, 0, 346, 190, 60, 24, ID_AAVAL);
    ctl(L"BUTTON", L"白を優先", BS_AUTOCHECKBOX | WS_TABSTOP, 0, 28, 214, 120, 24, ID_AAWHITE);
    ctl(L"BUTTON", L"端をぼかす", BS_AUTOCHECKBOX | WS_TABSTOP, 0, 12, 242, 140, 24, ID_FADE);
    number(L"幅 (px)", 242, ID_FADEW, 0, FADE_MAX, gc.fadew, 190, 278);
    ctl(L"BUTTON", L"回転", BS_AUTOCHECKBOX | WS_TABSTOP, 0, 12, 276, 80, 24, ID_ROT);
    ctl(L"STATIC", L"向き", SS_CENTERIMAGE, 0, 100, 276, 40, 24, -1);
    c = ctl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, 0, 144, 276, 110, 100, ID_ROTDIR);
    SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"時計回り");
    SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"反時計回り");
    ctl(L"STATIC", L"回転の速さ", SS_CENTERIMAGE, 0, 28, 302, 80, 24, -1);
    c = ctl(TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_NOTICKS | WS_TABSTOP, 0, 108, 302, 230, 24, ID_ROTBAR);
    SendMessageW(c, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
    ctl(L"STATIC", L"", SS_CENTERIMAGE, 0, 342, 302, 86, 24, ID_ROTVAL);
    ctl(L"BUTTON", L"ゆっくりランダムに変化", BS_AUTOCHECKBOX | WS_TABSTOP, 0, 12, 336, 300, 24, ID_MASTER);
    ctl(L"STATIC", L"範囲", SS_CENTERIMAGE, 0, 150, 360, 90, 18, -1);
    ctl(L"STATIC", L"変化の速さ", SS_CENTERIMAGE, 0, 306, 360, 100, 18, -1);
    for (i = 0; i < 4; i++) {
        int y = 380 + 26 * i;
        ctl(L"BUTTON", kRname[i], BS_AUTOCHECKBOX | WS_TABSTOP, 0, 28, y, 122, 24, ID_RON + i);
        c = ctl(TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_NOTICKS | WS_TABSTOP, 0, 150, y, 90, 24, ID_RRNG + i);
        SendMessageW(c, TBM_SETRANGE, TRUE, i < 2 ? MAKELPARAM(0, 100) : MAKELPARAM(kRlo[i], kRhi[i]));
        ctl(L"STATIC", L"", SS_CENTERIMAGE, 0, 242, y, 62, 24, ID_RRNGV + i);
        c = ctl(TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_NOTICKS | WS_TABSTOP, 0, 306, y, 70, 24, ID_RSPD + i);
        SendMessageW(c, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
        ctl(L"STATIC", L"", SS_CENTERIMAGE, 0, 378, y, 52, 24, ID_RSPDV + i);
    }
    ctl(L"BUTTON", L"領域を分割する", BS_AUTOCHECKBOX | WS_TABSTOP, 0, 12, 492, 150, 24, ID_SPLIT);
    number(L"分割数", 492, ID_COUNT, 2, MAX_REGIONS, gc.count, 190, 278);
    number(L"自動更新 (秒)", 520, ID_AUTO, 0, 600, gc.autosec, 12, 130);
    ctl(L"STATIC", L"0 で自動なし", SS_CENTERIMAGE, 0, 204, 520, 140, 24, -1);
    ctl(L"BUTTON", L"更新 (R)", BS_PUSHBUTTON | WS_TABSTOP, 0, 12, 556, 120, 28, ID_RESHUFFLE);
    ctl(L"BUTTON", L"一時停止 (Space)", BS_AUTOCHECKBOX | WS_TABSTOP, 0, 140, 556, 140, 28, ID_PAUSE);
    ctl(L"STATIC", L"縞の上のクリックか Esc で縞を閉じて、ここへ戻ります\n"
        L"F11 全画面と窓の切り替え　Space 一時停止　↑↓ 速さ　1〜4 角度　R 更新\n"
        L"幅と速さは px 単位で、縞に垂直に測ります", 0, 0, 12, 592, 416, 54, -1);
    sync_ui();
}

/* ---- main window ---- */

static void tick(void)
{
    LARGE_INTEGER q;
    double dt, ts[4], v;
    int need = 0, i;

    if (gPaused || !IsWindowVisible(gMain) || IsIconic(gMain)) return;
    QueryPerformanceCounter(&q);
    if (!gLast) { gLast = q.QuadPart; gFpsT0 = gLast; gFrames = gDraws = 0; return; }
    dt = (double)(q.QuadPart - gLast) / (double)gFreq;
    gLast = q.QuadPart;
    gFrames++;
    if (dt > 0.25) dt = 0.25;
    for (i = 0; i < 4; i++) {                    /* each random change runs on its own clock */
        gTr[i] += dt * gc.rsp[i] / 100.0;
        ts[i] = gTr[i] - dt * gc.rsp[i] / 200.0;
    }
    v = gc.speed + (gc.ron[0] ? st_flow_speed(ts[0], gWseed) / 20 * gc.rng[0] : 0);
    gPos += v * dt;
    gSince += dt;
    if (gc.split && gc.autosec && gSince >= gc.autosec) reshuffle();
    if (gc.ron[3]) {
        double p = gWA + gWB;
        if (widths()) {                          /* keep the phase at the pivot while the period changes */
            p = (gWA + gWB) / p;
            gPos *= p;
            gComp *= p;
            rebuild();
            fade_update();
            need = 1;
        }
    }
    if (gRotOn) {
        double pv[2], p = gWA + gWB, dk, w = 0;
        if (gc.rot) w = (gc.rotcw ? -1 : 1) * gc.rotspd / 100.0;
        if (gc.ron[1]) w -= st_rot_speed(ts[1], gWseed) / 5 * gc.rng[1] / 100.0;
        gTheta += w * 0.01745329252 * dt;
        pv[0] = gCW / 2.0;
        pv[1] = gCH / 2.0;
        if (gc.ron[2]) {
            double c[2];
            st_pivot(ts[2], gCW, gCH, gWseed, c);
            pv[0] += (c[0] - pv[0]) * gc.rng[2] / 100.0;
            pv[1] += (c[1] - pv[1]) * gc.rng[2] / 100.0;
        }
        gComp += cos(gTheta) * (pv[0] - gPx) - sin(gTheta) * (pv[1] - gPy);
        gPx = pv[0];
        gPy = pv[1];
        rot_update();
        dk = fabs(fmod(gK - gDK, p));
        if (dk > p / 2) dk = p - dk;
        /* redraw when the stripes at the centre or at the farthest corner have moved half a pixel */
        need |= dk > 0.5 || fabs(gTheta - gDTheta) * 0.5 * _hypot(gCW, gCH) > 0.5;
    } else {
        long long o = (long long)gPos, od = (long long)(gPos * 1.41421356);
        need |= o != gOff || (gc.split && od != gOffD);
        gOff = o;
        gOffD = od;
    }
    if (q.QuadPart - gFpsT0 >= gFreq) {
        double secs = (double)(q.QuadPart - gFpsT0) / (double)gFreq;
        int f = (int)(gFrames / secs + 0.5), d = (int)(gDraws / secs + 0.5);
        if (d + 1 < f) wsprintfW(gFpsTxt, L"FPS %d  描画 %d/秒", f, d);
        else           wsprintfW(gFpsTxt, L"FPS %d", f);
        gFpsT0 = q.QuadPart;
        gFrames = gDraws = 0;
        if (gc.fps && !need) {
            HDC dc = GetDC(gMain);
            draw_fps(dc);
            ReleaseDC(gMain, dc);
        }
    }
    if (need) {
        HDC dc = GetDC(gMain);
        draw(dc);
        ReleaseDC(gMain, dc);
    }
}

static void change_speed(int up)
{
    int s = up ? gc.speed * 5 / 4 : gc.speed * 4 / 5;
    if (s == gc.speed) s += up ? 1 : -1;
    gc.speed = clampi(s, 1, SPEED_MAX);
    sync_ui();
}

static void key(WPARAM k)
{
    switch (k) {
    case VK_SPACE:  set_paused(!gPaused); break;
    case VK_F11:    show_stripes(!gFull); break;
    case VK_ESCAPE: hide_stripes(); break;
    case VK_UP:     change_speed(1); break;
    case VK_DOWN:   change_speed(0); break;
    case 'R':       reshuffle(); break;
    case '1': case '2': case '3': case '4':
        gc.angle = (int)k - '1';
        rot_reset(); relayout(); redraw(); sync_ui();
        break;
    }
}

static LRESULT CALLBACK main_proc(HWND w, UINT m, WPARAM wp, LPARAM lp)
{
    switch (m) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(w, &ps);
        draw(dc);
        EndPaint(w, &ps);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_SIZE:
        if (wp != SIZE_MINIMIZED) { relayout(); redraw(); }
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT) { SetCursor(gFull ? NULL : LoadCursorW(NULL, IDC_ARROW)); return TRUE; }
        break;
    case WM_DPICHANGED: {
        const RECT *r = (const RECT *)lp;
        gDpi = HIWORD(wp);
        DeleteObject(gFpsFont);
        gFpsFont = CreateFontW(-MulDiv(10, gDpi, 72), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                               CLEARTYPE_QUALITY, 0, L"Yu Gothic UI");
        if (!gFull)
            SetWindowPos(w, NULL, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER);
        return 0;
    }
    case WM_KEYDOWN:
        key(wp);
        return 0;
    case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: case WM_CLOSE:
        hide_stripes();
        return 0;
    case WM_ENTERSIZEMOVE:
        SetTimer(w, TIMER_ID, 16, NULL);
        return 0;
    case WM_EXITSIZEMOVE:
        KillTimer(w, TIMER_ID);
        return 0;
    case WM_TIMER:
        tick();
        return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, PWSTR cmd, int show)
{
    WNDCLASSEXW wc = { sizeof wc };
    INITCOMMONCONTROLSEX icc = { sizeof icc, ICC_STANDARD_CLASSES | ICC_UPDOWN_CLASS | ICC_BAR_CLASSES };
    LARGE_INTEGER f;
    MSG msg;
    (void)prev; (void)show;

    gInst = inst;
    InitCommonControlsEx(&icc);
    QueryPerformanceFrequency(&f);
    gFreq = f.QuadPart;
    gMem = CreateCompatibleDC(NULL);
    gRotDc = CreateCompatibleDC(NULL);
    gWseed = ((unsigned long long)newseed() << 32) | newseed();
    load();
    gSeed = newseed();
    pick_dir();

    wc.style = 0;
    wc.lpfnWndProc = main_proc;
    wc.hInstance = inst;
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
    wc.hIconSm = wc.hIcon;
    wc.lpszClassName = MAIN_CLASS;
    RegisterClassExW(&wc);
    wc.style = 0;
    wc.lpfnWndProc = set_proc;
    wc.hIcon = NULL;
    wc.hIconSm = NULL;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = SET_CLASS;
    RegisterClassExW(&wc);

    gMain = CreateWindowExW(0, MAIN_CLASS, L"縞試験機", WS_OVERLAPPEDWINDOW, 0, 0, gc.ww, gc.wh,
                            NULL, NULL, inst, NULL);
    if (!gMain) return 1;
    gDpi = (int)GetDpiForWindow(gMain);
    gFpsFont = CreateFontW(-MulDiv(10, gDpi, 72), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                           CLEARTYPE_QUALITY, 0, L"Yu Gothic UI");
    widths();
    rebuild();
    relayout();
    rot_reset();
    make_settings();
    if (gc.wx != CW_USEDEFAULT) {
        SetRect(&gWin, gc.wx, gc.wy, gc.wx + gc.ww, gc.wy + gc.wh);
    } else {                                     /* beside the settings */
        RECT r;
        GetWindowRect(gSet, &r);
        SetRect(&gWin, r.right + S(12), r.top, r.right + S(12) + gc.ww, r.top + gc.wh);
    }
    ShowWindow(gSet, SW_SHOW);
    SetForegroundWindow(gSet);
    if (wcsstr(cmd, L"/full")) show_stripes(1);          /* shortcuts: open the stripes at once */
    else if (wcsstr(cmd, L"/window")) show_stripes(0);

    for (;;) {
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) return (int)msg.wParam;
            if (gSet && IsDialogMessageW(gSet, &msg)) continue;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (gPaused || !IsWindowVisible(gMain) || IsIconic(gMain)) {
            gLast = 0;
            WaitMessage();
        } else {
            LARGE_INTEGER a, b;
            QueryPerformanceCounter(&a);
            DwmFlush();
            QueryPerformanceCounter(&b);
            if ((b.QuadPart - a.QuadPart) * 1000 < gFreq) Sleep(7);   /* no compositor: pace ourselves */
            QueryPerformanceCounter(&b);
            /* the frame rate cap skips whole vsyncs: the work is done only once per 1/cap seconds */
            if (!kCap[gc.cap] || !gLast || (b.QuadPart - gLast) * 1000 >= (1000 / kCap[gc.cap] - 2) * gFreq) tick();
        }
    }
}
