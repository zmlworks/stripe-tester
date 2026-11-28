/*
 * StripeTester - moving stripe test pattern (two colours, any widths, 4 angles, random split).
 * One small tile per angle is made as a pattern brush; every frame only moves the brush origin.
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
    ID_SPLIT, ID_COUNT, ID_AUTO, ID_RESHUFFLE, ID_PAUSE, ID_FULL,
    ID_AA, ID_AAEDGE, ID_AAVAL, ID_AAWHITE, ID_FADE, ID_FADEW,
    ID_FPS, ID_RND, ID_DISTBAR, ID_DISTVAL, ID_ROT, ID_ROTBAR, ID_ROTVAL, ID_ROTDIR, ID_WANDER,
    ID_SPIN = 200
};

typedef struct {
    int mode;                 /* 0 white/black, 1 two colours */
    int ca, cb;               /* COLORREF of the two-colour mode */
    int wa, wb, speed;
    int angle, dirmode;       /* dirmode 0 first, 1 opposite, 2 random */
    int split, count, autosec;
    int aa, aaedge, aawhite;  /* white/black only: anti-alias, ramp width in 0.1 px, keep white 255 */
    int fade, fadew;          /* white/black only: edge fade on/off and width in px */
    int rnd, awa, awb, dist;  /* slow random change; its own widths; size of the change in 0.01 */
    int rot, rotspd, rotcw, wander;   /* rotation, speed in 0.01 deg/s, clockwise, moving pivot */
    int fps;                  /* show the frame rate */
    int full, wx, wy, ww, wh; /* window placement when not full screen */
} Cfg;

static Cfg gc = { 0, RGB(255, 160, 0), RGB(0, 40, 140), 5, 5, 10, 0, 0, 0, 6, 0,
                  0, 10, 0, 0, 64, 0, 8, 8, 100, 0, 50, 1, 0, 0, 0, CW_USEDEFAULT, CW_USEDEFAULT, 1280, 720 };

#define WA (gc.rnd ? gc.awa : gc.wa)           /* the widths in use */
#define WB (gc.rnd ? gc.awb : gc.wb)

static HINSTANCE gInst;
static HWND      gMain, gSet;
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
static double    gTheta, gPx, gPy, gComp, gT, gCx, gCy, gK, gDTheta, gDK;
static unsigned long long gWseed = 1;
static int       gFrames, gDraws;
static LONGLONG  gFpsT0;
static wchar_t   gFpsTxt[48] = L"FPS";
static HFONT     gFpsFont;
static int       gTile, gDpi = 96, gSync, gPaused, gFull;
static int       gDir = 1;                     /* resolved direction of the single pattern */
static unsigned  gSeed;
static Region    gReg[MAX_REGIONS];
static int       gNreg;
static double    gPos, gSince;
static long long gOff;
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
    gc.rnd = geti(L"RandomChange", 0, 0, 1);
    gc.awa = geti(L"RandomWidthA", 8, 1, W_MAX);
    gc.awb = geti(L"RandomWidthB", 8, 1, W_MAX);
    gc.dist = geti(L"ChangeSize", 100, 10, 500);
    gc.rot = geti(L"Rotate", 0, 0, 1);
    gc.rotspd = geti(L"RotateSpeed", 50, 0, 9000);
    gc.rotcw = geti(L"RotateClockwise", 1, 0, 1);
    gc.wander = geti(L"MovePivot", 0, 0, 1);
    gc.fade = geti(L"EdgeFade", 0, 0, 1);
    gc.fadew = geti(L"EdgeFadeWidth", 64, 0, FADE_MAX);
    gc.full = geti(L"FullScreen", 0, 0, 1);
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
    puti(L"Mode", gc.mode); puti(L"ColorA", gc.ca); puti(L"ColorB", gc.cb);
    puti(L"WidthA", gc.wa); puti(L"WidthB", gc.wb); puti(L"Speed", gc.speed);
    puti(L"Angle", gc.angle); puti(L"Direction", gc.dirmode);
    puti(L"Split", gc.split); puti(L"Count", gc.count); puti(L"AutoSeconds", gc.autosec);
    puti(L"AntiAlias", gc.aa); puti(L"EdgeTenths", gc.aaedge); puti(L"WhitePriority", gc.aawhite);
    puti(L"ShowFps", gc.fps); puti(L"RandomChange", gc.rnd);
    puti(L"RandomWidthA", gc.awa); puti(L"RandomWidthB", gc.awb); puti(L"ChangeSize", gc.dist);
    puti(L"Rotate", gc.rot); puti(L"RotateSpeed", gc.rotspd); puti(L"RotateClockwise", gc.rotcw);
    puti(L"MovePivot", gc.wander);
    puti(L"EdgeFade", gc.fade); puti(L"EdgeFadeWidth", gc.fadew);
    puti(L"FullScreen", gFull);
    puti(L"WindowX", gWin.left); puti(L"WindowY", gWin.top);
    puti(L"WindowW", gWin.right - gWin.left); puti(L"WindowH", gWin.bottom - gWin.top);
}

/* ---- pattern ---- */

static void colors(COLORREF *a, COLORREF *b)
{
    *a = gc.mode ? (COLORREF)gc.ca : RGB(255, 255, 255);
    *b = gc.mode ? (COLORREF)gc.cb : RGB(0, 0, 0);
}

static void rebuild(void)
{
    COLORREF ca, cb;
    int i, x, y;
    BITMAPINFO bi = { { sizeof(BITMAPINFOHEADER), 0, 0, 1, 32, BI_RGB } };

    colors(&ca, &cb);
    gTile = st_tile(WA, WB);
    bi.bmiHeader.biWidth = gTile;
    bi.bmiHeader.biHeight = -gTile;
    for (i = 0; i < 4; i++) {
        DWORD *bits;
        HBITMAP bmp = CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, (void **)&bits, NULL, 0);
        if (!bmp) continue;
        for (y = 0; y < gTile; y++)
            for (x = 0; x < gTile; x++) {
                COLORREF c = ca;
                if (!gc.mode) {
                    int g = st_level(i, x, y, WA, WB, gc.aa, gc.aaedge, gc.aawhite);
                    c = RGB(g, g, g);
                } else if (!st_is_a(i, x, y, WA, WB)) {
                    c = cb;
                }
                bits[y * gTile + x] = (GetRValue(c) << 16) | (GetGValue(c) << 8) | GetBValue(c);
            }
        if (gBrush[i]) DeleteObject(gBrush[i]);
        gBrush[i] = CreatePatternBrush(bmp);
        DeleteObject(bmp);
    }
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
    mix = st_mix(WA, WB);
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
    gK = st_rot_k(gTheta, gPx, gPy, (gc.rnd ? 1 : gDir) * gPos, gComp);
}

static void rot_reset(void)
{
    gTheta = gc.angle * 3.14159265358979 / 4;
    gPx = gCW / 2.0;
    gPy = gCH / 2.0;
    gComp = 0;
    gT = 0;
    gDTheta = 1e9;
    rot_update();
}

static void rot_tex(int col, double cm)
{
    int wa = WA, wb = WB, kpad = (col ? gCW : gCH) + 2 * (wa + wb) + 4;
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
    double cm = col ? gCy : gCx, co = col ? gCx : gCy, p = WA + WB, k = fmod(gK, p);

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
    gRotOn = !gc.split && (gc.rnd || gc.rot);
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
        st_origin(r->angle, r->dir, gOff, gTile, &ox, &oy);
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

/* trackbar position <-> value: both are logarithmic */
static int dist_idx(int v) { return (int)(100 * log(v / 10.0) / log(50.0) + 0.5); }
static int dist_val(int i) { return (int)(10 * pow(50.0, i / 100.0) + 0.5); }
static int rot_idx(int v) { return v <= 0 ? 0 : clampi((int)(1 + 99 * log(v / 10.0) / log(900.0) + 0.5), 1, 100); }
static int rot_val(int i) { return i <= 0 ? 0 : (int)(10 * pow(900.0, (i - 1) / 99.0) + 0.5); }

static void sync_ui(void)
{
    if (!gSet) return;
    gSync = 1;
    CheckRadioButton(gSet, ID_BW, ID_TWO, gc.mode ? ID_TWO : ID_BW);
    EnableWindow(GetDlgItem(gSet, ID_COLA), gc.mode);
    EnableWindow(GetDlgItem(gSet, ID_COLB), gc.mode);
    InvalidateRect(GetDlgItem(gSet, ID_COLA), NULL, FALSE);
    InvalidateRect(GetDlgItem(gSet, ID_COLB), NULL, FALSE);
    SetDlgItemInt(gSet, ID_WA, WA, FALSE);
    SetDlgItemInt(gSet, ID_WB, WB, FALSE);
    SetDlgItemInt(gSet, ID_SPEED, gc.speed, FALSE);
    SetDlgItemInt(gSet, ID_COUNT, gc.count, FALSE);
    SetDlgItemInt(gSet, ID_AUTO, gc.autosec, FALSE);
    SendDlgItemMessageW(gSet, ID_ANGLE, CB_SETCURSEL, gc.angle, 0);
    fill_dir();
    EnableWindow(GetDlgItem(gSet, ID_ANGLE), !gc.split);
    EnableWindow(GetDlgItem(gSet, ID_DIR), !gc.split && !gc.rnd);
    EnableWindow(GetDlgItem(gSet, ID_SPEED), !gc.rnd);
    CheckDlgButton(gSet, ID_FPS, gc.fps ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(gSet, ID_RND, gc.rnd ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(gSet, ID_ROT, gc.rnd || gc.rot ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(gSet, ID_WANDER, gc.rnd || gc.wander ? BST_CHECKED : BST_UNCHECKED);
    SendDlgItemMessageW(gSet, ID_DISTBAR, TBM_SETPOS, TRUE, dist_idx(gc.dist));
    SendDlgItemMessageW(gSet, ID_ROTBAR, TBM_SETPOS, TRUE, rot_idx(gc.rotspd));
    SendDlgItemMessageW(gSet, ID_ROTDIR, CB_SETCURSEL, !gc.rotcw, 0);
    {
        wchar_t b[24];
        int r = gc.rotspd;
        wsprintfW(b, L"×%d.%d 倍", gc.dist / 100, gc.dist % 100 / 10);
        SetDlgItemTextW(gSet, ID_DISTVAL, b);
        if (r < 100) wsprintfW(b, L"%d °/分", r * 3 / 5);
        else         wsprintfW(b, L"%d.%d °/秒", r / 100, r % 100 / 10);
        SetDlgItemTextW(gSet, ID_ROTVAL, b);
    }
    EnableWindow(GetDlgItem(gSet, ID_DISTBAR), gc.rnd);
    EnableWindow(GetDlgItem(gSet, ID_DISTVAL), gc.rnd);
    EnableWindow(GetDlgItem(gSet, ID_ROT), !gc.rnd && !gc.split);
    EnableWindow(GetDlgItem(gSet, ID_ROTBAR), !gc.rnd && !gc.split && gc.rot);
    EnableWindow(GetDlgItem(gSet, ID_ROTVAL), !gc.rnd && !gc.split && gc.rot);
    EnableWindow(GetDlgItem(gSet, ID_ROTDIR), !gc.rnd && !gc.split && gc.rot);
    EnableWindow(GetDlgItem(gSet, ID_WANDER), !gc.rnd && !gc.split && gc.rot);
    CheckDlgButton(gSet, ID_AA, gc.aa ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(gSet, ID_AAWHITE, gc.aawhite ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(gSet, ID_FADE, gc.fade ? BST_CHECKED : BST_UNCHECKED);
    SendDlgItemMessageW(gSet, ID_AAEDGE, TBM_SETPOS, TRUE, gc.aaedge);
    {
        wchar_t b[16];
        wsprintfW(b, L"%d.%d px", gc.aaedge / 10, gc.aaedge % 10);
        SetDlgItemTextW(gSet, ID_AAVAL, b);
    }
    SetDlgItemInt(gSet, ID_FADEW, gc.fadew, FALSE);
    EnableWindow(GetDlgItem(gSet, ID_AA), !gc.mode);
    EnableWindow(GetDlgItem(gSet, ID_AAEDGE), !gc.mode && gc.aa);
    EnableWindow(GetDlgItem(gSet, ID_AAVAL), !gc.mode && gc.aa);
    EnableWindow(GetDlgItem(gSet, ID_AAWHITE), !gc.mode && gc.aa);
    EnableWindow(GetDlgItem(gSet, ID_FADE), !gc.mode);
    EnableWindow(GetDlgItem(gSet, ID_FADEW), !gc.mode && gc.fade);
    EnableWindow(GetDlgItem(gSet, ID_COUNT), gc.split);
    EnableWindow(GetDlgItem(gSet, ID_AUTO), gc.split);
    EnableWindow(GetDlgItem(gSet, ID_RESHUFFLE), gc.split || gc.dirmode == 2);
    CheckDlgButton(gSet, ID_SPLIT, gc.split ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(gSet, ID_PAUSE, gPaused ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(gSet, ID_FULL, gFull ? BST_CHECKED : BST_UNCHECKED);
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
    case ID_WA:    if (gc.rnd) gc.awa = v; else gc.wa = v; rebuild(); fade_update(); redraw(); break;
    case ID_WB:    if (gc.rnd) gc.awb = v; else gc.wb = v; rebuild(); fade_update(); redraw(); break;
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

static void make_settings(void);

static void set_full(int on)
{
    HMONITOR mon;
    MONITORINFO mi = { sizeof mi };
    if (on == gFull) return;
    if (on) {
        if (gSet) ShowWindow(gSet, SW_HIDE);
        GetWindowRect(gMain, &gWin);
        mon = MonitorFromWindow(gMain, MONITOR_DEFAULTTONEAREST);
        GetMonitorInfoW(mon, &mi);
        SetWindowLongPtrW(gMain, GWL_STYLE, WS_POPUP | WS_VISIBLE);
        SetWindowPos(gMain, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top,
                     mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top,
                     SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    } else {
        SetWindowLongPtrW(gMain, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
        SetWindowPos(gMain, HWND_NOTOPMOST, gWin.left, gWin.top, gWin.right - gWin.left,
                     gWin.bottom - gWin.top, SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    }
    gFull = on;
    sync_ui();
    if (!on) {                       /* back from full screen: the settings come back too */
        if (!gSet) make_settings();
        ShowWindow(gSet, SW_SHOWNOACTIVATE);      /* the keys keep working in the stripe window */
        SetForegroundWindow(gMain);
    }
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
        case ID_RND:
            gc.rnd = IsDlgButtonChecked(w, ID_RND) == BST_CHECKED;
            gWseed = ((unsigned long long)newseed() << 32) | newseed();
            rot_reset(); rebuild(); relayout(); redraw(); sync_ui();
            break;
        case ID_ROT: case ID_WANDER:
            gc.rot = IsDlgButtonChecked(w, ID_ROT) == BST_CHECKED;
            gc.wander = IsDlgButtonChecked(w, ID_WANDER) == BST_CHECKED;
            rot_reset(); relayout(); redraw(); sync_ui();
            break;
        case ID_ROTDIR:
            if (code == CBN_SELCHANGE) {
                gc.rotcw = SendMessageW((HWND)lp, CB_GETCURSEL, 0, 0) == 0;
                sync_ui();
            }
            break;
        case ID_RESHUFFLE: reshuffle(); break;
        case ID_PAUSE: set_paused(IsDlgButtonChecked(w, ID_PAUSE) == BST_CHECKED); break;
        case ID_FULL:  set_full(IsDlgButtonChecked(w, ID_FULL) == BST_CHECKED); break;
        case IDCANCEL: ShowWindow(w, SW_HIDE); break;
        }
        return 0;
    case WM_HSCROLL: {
        int pos = (int)SendMessageW((HWND)lp, TBM_GETPOS, 0, 0);
        switch (GetDlgCtrlID((HWND)lp)) {
        case ID_DISTBAR: gc.dist = dist_val(pos); sync_ui(); break;
        case ID_ROTBAR:  gc.rotspd = rot_val(pos); sync_ui(); break;
        default:         gc.aaedge = pos; set_pattern(); break;
        }
        return 0;
    }
    case WM_DRAWITEM:
        draw_swatch((const DRAWITEMSTRUCT *)lp);
        return TRUE;
    case WM_CLOSE:
        ShowWindow(w, SW_HIDE);
        return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

static void make_settings(void)
{
    static const int ex_style = WS_EX_TOOLWINDOW | WS_EX_CONTROLPARENT;
    RECT rc = { 0, 0, 0, 0 };
    int i;
    HWND c;
    DWORD st = WS_POPUP | WS_CAPTION | WS_SYSMENU;

    gDpi = (int)GetDpiForWindow(gMain);
    gFont = CreateFontW(-MulDiv(9, gDpi, 72), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                        CLEARTYPE_QUALITY, 0, L"Yu Gothic UI");
    rc.right = S(352);
    rc.bottom = S(648);
    AdjustWindowRectExForDpi(&rc, st, FALSE, ex_style, gDpi);
    gSet = CreateWindowExW(ex_style, SET_CLASS, L"縞試験機 設定", st, 0, 0,
                           rc.right - rc.left, rc.bottom - rc.top, gMain, NULL, gInst, NULL);

    ctl(L"BUTTON", L"白黒", BS_AUTORADIOBUTTON | WS_GROUP | WS_TABSTOP, 0, 12, 12, 62, 24, ID_BW);
    ctl(L"BUTTON", L"二色", BS_AUTORADIOBUTTON, 0, 78, 12, 62, 24, ID_TWO);
    ctl(L"BUTTON", L"", BS_OWNERDRAW | WS_TABSTOP, 0, 156, 12, 86, 24, ID_COLA);
    ctl(L"BUTTON", L"", BS_OWNERDRAW | WS_TABSTOP, 0, 254, 12, 86, 24, ID_COLB);
    number(L"A の幅 (px)", 50, ID_WA, 1, W_MAX, WA, 12, 100);
    number(L"B の幅 (px)", 50, ID_WB, 1, W_MAX, WB, 190, 278);
    number(L"速さ (px/秒)", 84, ID_SPEED, 1, SPEED_MAX, gc.speed, 12, 100);
    ctl(L"BUTTON", L"FPS表示", BS_AUTOCHECKBOX | WS_TABSTOP, 0, 190, 84, 150, 24, ID_FPS);
    ctl(L"STATIC", L"角度", SS_CENTERIMAGE, 0, 12, 118, 80, 24, -1);
    c = ctl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, 0, 100, 118, 240, 200, ID_ANGLE);
    for (i = 0; i < 4; i++) SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)kAngle[i]);
    ctl(L"STATIC", L"向き", SS_CENTERIMAGE, 0, 12, 152, 80, 24, -1);
    ctl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, 0, 100, 152, 240, 200, ID_DIR);
    ctl(L"BUTTON", L"アンチエイリアス", BS_AUTOCHECKBOX | WS_TABSTOP, 0, 12, 194, 140, 24, ID_AA);
    ctl(L"STATIC", L"境目の幅", SS_CENTERIMAGE, 0, 156, 194, 54, 24, -1);
    c = ctl(TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_NOTICKS | WS_TABSTOP, 0, 212, 194, 88, 24, ID_AAEDGE);
    SendMessageW(c, TBM_SETRANGE, TRUE, MAKELPARAM(1, 10));
    ctl(L"STATIC", L"", SS_CENTERIMAGE, 0, 302, 194, 44, 24, ID_AAVAL);
    ctl(L"BUTTON", L"白を優先", BS_AUTOCHECKBOX | WS_TABSTOP, 0, 28, 220, 120, 24, ID_AAWHITE);
    ctl(L"BUTTON", L"端をぼかす", BS_AUTOCHECKBOX | WS_TABSTOP, 0, 12, 252, 140, 24, ID_FADE);
    number(L"幅 (px)", 252, ID_FADEW, 0, FADE_MAX, gc.fadew, 190, 278);
    ctl(L"BUTTON", L"ゆっくりランダムに変化", BS_AUTOCHECKBOX | WS_TABSTOP, 0, 12, 294, 220, 24, ID_RND);
    ctl(L"STATIC", L"変化の大きさ", SS_CENTERIMAGE, 0, 28, 320, 80, 24, -1);
    c = ctl(TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_NOTICKS | WS_TABSTOP, 0, 108, 320, 176, 24, ID_DISTBAR);
    SendMessageW(c, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
    ctl(L"STATIC", L"", SS_CENTERIMAGE, 0, 288, 320, 60, 24, ID_DISTVAL);
    ctl(L"BUTTON", L"回転", BS_AUTOCHECKBOX | WS_TABSTOP, 0, 12, 352, 140, 24, ID_ROT);
    ctl(L"STATIC", L"回転の速さ", SS_CENTERIMAGE, 0, 28, 378, 80, 24, -1);
    c = ctl(TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_NOTICKS | WS_TABSTOP, 0, 108, 378, 176, 24, ID_ROTBAR);
    SendMessageW(c, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
    ctl(L"STATIC", L"", SS_CENTERIMAGE, 0, 288, 378, 60, 24, ID_ROTVAL);
    ctl(L"STATIC", L"回転の向き", SS_CENTERIMAGE, 0, 28, 408, 80, 24, -1);
    c = ctl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, 0, 108, 408, 100, 100, ID_ROTDIR);
    SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"時計回り");
    SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)L"反時計回り");
    ctl(L"BUTTON", L"回転の軸を動かす", BS_AUTOCHECKBOX | WS_TABSTOP, 0, 216, 408, 130, 24, ID_WANDER);
    ctl(L"BUTTON", L"領域を分割する", BS_AUTOCHECKBOX | WS_TABSTOP, 0, 12, 452, 150, 24, ID_SPLIT);
    number(L"分割数", 452, ID_COUNT, 2, MAX_REGIONS, gc.count, 190, 278);
    number(L"自動再配置 (秒)", 486, ID_AUTO, 0, 600, gc.autosec, 12, 130);
    ctl(L"STATIC", L"0 で自動なし", SS_CENTERIMAGE, 0, 204, 486, 140, 24, -1);
    ctl(L"BUTTON", L"再配置 (R)", BS_PUSHBUTTON | WS_TABSTOP, 0, 12, 526, 100, 28, ID_RESHUFFLE);
    ctl(L"BUTTON", L"一時停止 (Space)", BS_AUTOCHECKBOX | WS_TABSTOP, 0, 124, 526, 124, 28, ID_PAUSE);
    ctl(L"BUTTON", L"全画面 (F11)", BS_AUTOCHECKBOX | WS_TABSTOP, 0, 254, 526, 90, 28, ID_FULL);
    ctl(L"STATIC", L"↑↓ 速さ　1〜4 角度　R 再配置　S または右クリック 設定\n"
        L"F11 またはダブルクリック 全画面　Esc 全画面を解除\n"
        L"全画面では設定を出さず、解除すると出ます\n"
        L"幅と速さは px 単位。斜めは横方向、回転中は縞に垂直", 0, 0, 12, 566, 330, 72, -1);
    {
        RECT m;
        GetWindowRect(gMain, &m);
        SetWindowPos(gSet, NULL, m.left + S(24), m.top + S(48), 0, 0, SWP_NOSIZE | SWP_NOZORDER);
    }
    sync_ui();
}

static void toggle_settings(void)
{
    if (!gSet) make_settings();
    if (IsWindowVisible(gSet)) { ShowWindow(gSet, SW_HIDE); return; }
    ShowWindow(gSet, SW_SHOWNOACTIVATE);
}

/* S and right-click: settings in a window, the way out of full screen in full screen */
static void settings_or_leave_full(void)
{
    if (gFull) set_full(0);
    else toggle_settings();
}

/* ---- main window ---- */

static void tick(void)
{
    LARGE_INTEGER q;
    double dt, mid, v;
    int need;

    if (gPaused || IsIconic(gMain)) return;
    QueryPerformanceCounter(&q);
    if (!gLast) { gLast = q.QuadPart; gFpsT0 = gLast; gFrames = gDraws = 0; return; }
    dt = (double)(q.QuadPart - gLast) / (double)gFreq;
    gLast = q.QuadPart;
    if (dt > 0.25) dt = 0.25;
    gT += dt;
    mid = gT - dt / 2;
    v = gc.rnd ? st_flow_speed(mid, gWseed) * gc.dist / 100.0 : gc.speed;
    gPos += v * dt;
    gSince += dt;
    if (gc.split && gc.autosec && gSince >= gc.autosec) reshuffle();
    if (gRotOn) {
        double pv[2], p = WA + WB, dk;
        if (gc.rnd) gTheta -= st_rot_speed(mid, gWseed) * gc.dist / 100.0 * 0.01745329252 * dt;
        else        gTheta += (gc.rotcw ? -1 : 1) * gc.rotspd / 100.0 * 0.01745329252 * dt;
        if (gc.rnd || gc.wander) {
            st_pivot(gT, gCW, gCH, gWseed, pv);
        } else {
            pv[0] = gCW / 2.0;
            pv[1] = gCH / 2.0;
        }
        gComp += cos(gTheta) * (pv[0] - gPx) - sin(gTheta) * (pv[1] - gPy);
        gPx = pv[0];
        gPy = pv[1];
        rot_update();
        dk = fabs(fmod(gK - gDK, p));
        if (dk > p / 2) dk = p - dk;
        /* redraw when the farthest corner or the phase has moved an eighth of a pixel or more */
        need = dk > 0.125 || fabs(gTheta - gDTheta) * 0.5 * _hypot(gCW, gCH) > 0.5;
    } else {
        long long o = (long long)gPos;
        need = o != gOff;
        gOff = o;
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
    if (gc.rnd) {                    /* the random change has no speed: scale its size instead */
        gc.dist = clampi(up ? gc.dist * 5 / 4 + 1 : gc.dist * 4 / 5, 10, 500);
        sync_ui();
        return;
    }
    if (s == gc.speed) s += up ? 1 : -1;
    gc.speed = clampi(s, 1, SPEED_MAX);
    sync_ui();
}

static void key(WPARAM k)
{
    switch (k) {
    case VK_SPACE:  set_paused(!gPaused); break;
    case VK_F11:    set_full(!gFull); break;
    case VK_ESCAPE: set_full(0); break;
    case VK_UP:     change_speed(1); break;
    case VK_DOWN:   change_speed(0); break;
    case 'R':       reshuffle(); break;
    case 'S':       settings_or_leave_full(); break;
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
    case WM_LBUTTONDBLCLK:
        set_full(!gFull);
        return 0;
    case WM_RBUTTONUP:
        settings_or_leave_full();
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
    case WM_DESTROY:
        if (!gFull) GetWindowRect(w, &gWin);
        save();
        PostQuitMessage(0);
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
    (void)prev; (void)cmd; (void)show;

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

    wc.style = CS_DBLCLKS;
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

    gMain = CreateWindowExW(0, MAIN_CLASS, L"縞試験機", WS_OVERLAPPEDWINDOW, gc.wx, gc.wy, gc.ww, gc.wh,
                            NULL, NULL, inst, NULL);
    if (!gMain) return 1;
    gDpi = (int)GetDpiForWindow(gMain);
    gFpsFont = CreateFontW(-MulDiv(10, gDpi, 72), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                           CLEARTYPE_QUALITY, 0, L"Yu Gothic UI");
    rebuild();
    fade_update();
    GetWindowRect(gMain, &gWin);
    ShowWindow(gMain, SW_SHOW);
    if (gc.full) set_full(1);
    relayout();
    rot_reset();
    if (!gFull) toggle_settings();
    SetForegroundWindow(gMain);

    for (;;) {
        while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) return (int)msg.wParam;
            if (gSet && IsDialogMessageW(gSet, &msg)) continue;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (gPaused || IsIconic(gMain)) {
            gLast = 0;
            WaitMessage();
        } else {
            LARGE_INTEGER a, b;
            QueryPerformanceCounter(&a);
            DwmFlush();
            gFrames++;
            QueryPerformanceCounter(&b);
            if ((b.QuadPart - a.QuadPart) * 1000 < gFreq) Sleep(7);   /* no compositor: pace ourselves */
            tick();
        }
    }
}
