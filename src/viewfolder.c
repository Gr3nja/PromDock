#define _CRT_SECURE_NO_WARNINGS
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "localization.h"
#include "widget_zorder.h"
#include "widget_fps.h"
#include "widget_snap.h"

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#endif

/* このファイルが公開する関数 */
void Viewfolder_Init(HINSTANCE hInst);
void Viewfolder_Shutdown(void);
void Viewfolder_New(void);
BOOL Viewfolder_Enabled(void);
void Viewfolder_SetEnabled(BOOL on);
int Viewfolder_Count(void);
/* 設定画面 (setting.c) 用 */
void Viewfolder_Name(int i, wchar_t *out, int cch);
void Viewfolder_Detail(int i, wchar_t *out, int cch);
BOOL Viewfolder_Remove(int i, HWND owner);
BOOL Viewfolder_GetPinned(int index);
void Viewfolder_SetPinned(int index, BOOL pinned);
BOOL Viewfolder_RenameFromSettings(int index, HWND owner);
BOOL Viewfolder_AddFromSettings(HWND owner, BOOL folder);
int Viewfolder_GetOpacity(void);
void Viewfolder_SetOpacity(int pct);
int Viewfolder_GetDesign(void);
void Viewfolder_SetDesign(int d);
int Viewfolder_DesignCount(void);
const wchar_t *Viewfolder_DesignName(int i);

/* setting.c */
void Settings_RefreshViewfolder(void);

#define MAX_FENCES 16
#define MAX_ITEMS 512
#define TIMER_Z 1      /* 最奥の位置を保つための見張り */
#define TIMER_PORTAL 2 /* 実際のフォルダーの表示の自動更新 */
#define TIMER_HIDE 3   /* 端に隠すビュー: マウスが近づいたか見張る */
#define TIMER_SLIDE 4  /* 端に隠すビュー: スライドのアニメーション */
#define HIDE_DELAY_MS 600
#define WM_VF_ENDEDIT (WM_APP + 1)
#define POS_AUTO 0x7fffffff
#define HOTKEY_NEW 1
#define DEF_TITLE L"新しいビュー"
#define DEF_OPACITY 78
#define N_DESIGNS 4

#define MENU_RENAME 1
#define MENU_ROLL 2
#define MENU_PORTAL 3
#define MENU_UNPORTAL 4
#define MENU_NEW 5
#define MENU_DELETE 6
#define MENU_AUTOHIDE 7
#define MENU_PIN 8
#define MENU_OPEN 10
#define MENU_LOCATE 11
#define MENU_REMOVE 12
#define MENU_DESIGN 100 /* 100+番号: デザイン */

/* ------------------------------------------------------------------ */
/* デザイン (ネオン / オーロラ / ノワールは promdock.c・weather.c と同じ値)  */
/* ------------------------------------------------------------------ */
typedef struct
{
    float f0[4], f1[4];           /* 塗り (r,g,b,a): f0 = 左上(または上) / f1 = 右下(または下) */
    BOOL diag;                    /* TRUE: 斜めにグラデーション / FALSE: 上→下 */
    float b0[4], b1[4];           /* 枠線の色 */
    float bw, shine, glow, rad;   /* 枠線の太さ / 上半分の光沢 / 枠線の内側の発光 / 角丸 (論理px) */
    float txt[3], acc[3], dat[3]; /* 項目の文字 / タイトルの文字 / 補助の文字・つまみ */
} VTheme;

static const VTheme kTh[N_DESIGNS] = {
    /* 0: 標準 (濃いグレー + 細い枠) */
    {{30, 32, 40, 0.86f}, {30, 32, 40, 0.86f}, FALSE, {84, 90, 108, 0.90f}, {84, 90, 108, 0.90f}, 1.0f, 0.04f, 0.0f, 4.0f, {236, 238, 244}, {236, 238, 244}, {150, 156, 170}},
    /* 1: ネオン (濃い紺 + マゼンタ→シアンに発光する枠線) */
    {{12, 10, 26, 0.86f}, {12, 10, 26, 0.86f}, TRUE, {255, 64, 200, 1.0f}, {64, 220, 255, 1.0f}, 1.6f, 0.05f, 0.30f, 6.0f, {228, 248, 255}, {90, 245, 255}, {150, 225, 255}},
    /* 2: オーロラ (紫→ピンクのグラデーション + 光沢 + 白い細い縁) */
    {{110, 90, 255, 0.62f}, {255, 110, 180, 0.62f}, TRUE, {255, 255, 255, 0.40f}, {255, 255, 255, 0.40f}, 1.0f, 0.18f, 0.0f, 8.0f, {255, 255, 255}, {255, 242, 214}, {255, 255, 255}},
    /* 3: ノワール (黒 + シャンパンゴールドの細い縁・文字) */
    {{6, 6, 7, 0.95f}, {14, 14, 15, 0.95f}, FALSE, {196, 164, 104, 0.35f}, {222, 190, 130, 0.85f}, 1.0f, 0.0f, 0.0f, 2.0f, {240, 230, 210}, {222, 190, 130}, {222, 190, 130}},
};
static const wchar_t *const kDesignName[N_DESIGNS] = {L"標準", L"ネオン", L"オーロラ", L"ノワール"};

typedef struct
{
    wchar_t path[MAX_PATH];
    wchar_t name[80]; /* 表示名 (.lnk の拡張子などは隠れる) */
    uint32_t *pix;    /* アイコン (ps x ps, 乗算済みアルファの ARGB) */
    int ps;
} VItem;

typedef struct Fence
{
    HWND hwnd;
    wchar_t title[64];
    wchar_t portal[MAX_PATH]; /* 空でなければ「実際のフォルダーの表示」 */
    int x, y, w, h, zOrder;   /* h は展開時の高さ (巻き上げ中も保持) */
    BOOL rolled;
    BOOL pinned; /* ピン留め: ドラッグでの移動・大きさ変更をロックする (ビューごと) */
    int design;
    VItem *items;
    int n, cap;
    int scroll;
    int hot;
    int drag; /* 0:なし 1:移動 2:サイズ変更 */
    POINT dragCur;
    RECT dragRect;
    HWND edit; /* 名前変更中のEDIT (タイトルバーの上に重ねる独立ウィンドウ) */
    WNDPROC editOld;
    BOOL tracking;
    /* 端に隠す (ドックのように、タイトルだけ残して端へ引っ込み、近づくとスライド表示) */
    BOOL ah;       /* 端に隠す機能のオン/オフ */
    int hedge;     /* 隠れる端 0:左 1:右 2:上 3:下 */
    float slide;   /* 0:全部表示 / 1:隠れている */
    float slideTo; /* スライドの目標 */
    DWORD leaveTick;
    BOOL menuOpen;
    BOOL vert; /* 左右の端に隠れていて、タイトルを縦書きで描いている状態 */
    /* 描画バッファ */
    HDC dc;
    HBITMAP dib;
    HGDIOBJ oldBmp;
    uint32_t *bits; /* ウィンドウに送る画像 (乗算済みアルファ) */
    uint32_t *bg;   /* 背景だけの画像 (サイズ・デザイン・濃さが変わったときだけ作り直す) */
    int bw, bh;
    BOOL bgValid;
} Fence;

static void Refresh(Fence *f);

static HINSTANCE g_hInst;
static float g_dpi = 1.0f;
static wchar_t g_ini[MAX_PATH];
static Fence *g_f[MAX_FENCES];
static int g_nf;
static BOOL g_on = TRUE;
static BOOL g_ready, g_closing;
static int g_pendingOn = -1; /* 初期化前 (初回設定) に決められた表示のオン/オフ */
static int g_opacity = DEF_OPACITY;
static int g_design;
static HWND g_hk;
static HFONT g_font, g_fontB;
static wchar_t g_fontName[LF_FACESIZE]; /* 使っているフォント名 (viewfolder.ini の font= で指定可) */

#define S(v) ((int)((v) * g_dpi + 0.5f))

static int ClampI(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static float Clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
static float Lerpf(float a, float b, float t) { return a + (b - a) * t; }

/* ------------------------------------------------------------------ */
/* 寸法                                                                   */
/* ------------------------------------------------------------------ */
static int TitleH(void) { return S(28); }
static int Pad(void) { return S(8); }
static int IconPx(void) { return GetSystemMetrics(SM_CXICON); }
static int CellW(void) { return S(82); }
static int CellH(void) { return S(6) + IconPx() + S(3) + S(16) * 2 + S(6); }
static int MinW(void) { return S(170); }
static int MinH(void) { return TitleH() + S(90); }
static int WinH(const Fence *f) { return f->rolled ? TitleH() : f->h; }

static int Cols(const Fence *f)
{
    int c = (f->w - Pad() * 2) / CellW();
    return c < 1 ? 1 : c;
}

static int MaxScroll(const Fence *f)
{
    int rows = (f->n + Cols(f) - 1) / Cols(f);
    int content = TitleH() + Pad() * 2 + rows * CellH();
    int m = content - f->h;
    return m < 0 ? 0 : m;
}

static void ItemRect(const Fence *f, int i, RECT *r)
{
    int cols = Cols(f);
    r->left = Pad() + (i % cols) * CellW();
    r->top = TitleH() + Pad() + (i / cols) * CellH() - f->scroll;
    r->right = r->left + CellW();
    r->bottom = r->top + CellH();
}

static int HitItem(const Fence *f, int x, int y)
{
    if (f->rolled || y < TitleH())
        return -1;
    int lx = x - Pad(), ly = y - TitleH() - Pad() + f->scroll;
    if (lx < 0 || ly < 0)
        return -1;
    int col = lx / CellW(), row = ly / CellH();
    if (col >= Cols(f))
        return -1;
    int idx = row * Cols(f) + col;
    return idx < f->n ? idx : -1;
}

static BOOL InGrip(const Fence *f, int x, int y)
{
    return !f->rolled && x >= f->w - S(18) && y >= f->h - S(18);
}

/* ------------------------------------------------------------------ */
/* 画素の合成 (乗算済みアルファ)                                           */
/* ------------------------------------------------------------------ */
/* r,g,b: 0..255 / a: 0..1 の色を、乗算済みの画素 p の上に重ねる */
static void BlendPx(uint32_t *p, float r, float g, float b, float a)
{
    if (a <= 0.0f)
        return;
    if (a > 1.0f)
        a = 1.0f;
    uint32_t d = *p;
    float ia = 1.0f - a;
    float da = (float)((d >> 24) & 255), dr = (float)((d >> 16) & 255), dg = (float)((d >> 8) & 255),
          db = (float)(d & 255);
    float oa = a * 255.0f + da * ia, orr = r * a + dr * ia, og = g * a + dg * ia, ob = b * a + db * ia;
    *p = ((uint32_t)(oa + 0.5f) << 24) | ((uint32_t)(orr + 0.5f) << 16) | ((uint32_t)(og + 0.5f) << 8) |
         (uint32_t)(ob + 0.5f);
}

/* 角丸の長方形までの符号付き距離 (内側が負) */
static float RRectDist(float px, float py, float x0, float y0, float x1, float y1, float rad)
{
    float cx = (x0 + x1) * 0.5f, cy = (y0 + y1) * 0.5f, hx = (x1 - x0) * 0.5f, hy = (y1 - y0) * 0.5f;
    float qx = fabsf(px - cx) - (hx - rad), qy = fabsf(py - cy) - (hy - rad);
    float ox = fmaxf(qx, 0.0f), oy = fmaxf(qy, 0.0f);
    return sqrtf(ox * ox + oy * oy) + fminf(fmaxf(qx, qy), 0.0f) - rad;
}

static float SegDist(float px, float py, float ax, float ay, float bx, float by)
{
    float vx = bx - ax, vy = by - ay, wx = px - ax, wy = py - ay;
    float len2 = vx * vx + vy * vy;
    float t = len2 > 1e-6f ? Clamp01((wx * vx + wy * vy) / len2) : 0.0f;
    float dx = px - (ax + vx * t), dy = py - (ay + vy * t);
    return sqrtf(dx * dx + dy * dy);
}

static void DrawSeg(Fence *f, float ax, float ay, float bx, float by, float th, const float *c, float a)
{
    int x0 = ClampI((int)floorf(fminf(ax, bx) - th - 1), 0, f->bw), x1 = ClampI((int)ceilf(fmaxf(ax, bx) + th + 1), 0, f->bw);
    int y0 = ClampI((int)floorf(fminf(ay, by) - th - 1), 0, f->bh), y1 = ClampI((int)ceilf(fmaxf(ay, by) + th + 1), 0, f->bh);
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++)
        {
            float cov = Clamp01(0.5f - (SegDist(x + 0.5f, y + 0.5f, ax, ay, bx, by) - th * 0.5f));
            if (cov > 0)
                BlendPx(&f->bits[y * f->bw + x], c[0], c[1], c[2], a * cov);
        }
}

static void FillTri(Fence *f, float ax, float ay, float bx, float by, float cx, float cy, const float *c, float a)
{
    int x0 = ClampI((int)floorf(fminf(ax, fminf(bx, cx))), 0, f->bw), x1 = ClampI((int)ceilf(fmaxf(ax, fmaxf(bx, cx))), 0, f->bw);
    int y0 = ClampI((int)floorf(fminf(ay, fminf(by, cy))), 0, f->bh), y1 = ClampI((int)ceilf(fmaxf(ay, fmaxf(by, cy))), 0, f->bh);
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++)
        {
            int hit = 0;
            for (int sy = 0; sy < 4; sy++)
                for (int sx = 0; sx < 4; sx++)
                {
                    float px = x + (sx + 0.5f) / 4.0f, py = y + (sy + 0.5f) / 4.0f;
                    float d1 = (px - bx) * (ay - by) - (ax - bx) * (py - by);
                    float d2 = (px - cx) * (by - cy) - (bx - cx) * (py - cy);
                    float d3 = (px - ax) * (cy - ay) - (cx - ax) * (py - ay);
                    BOOL neg = d1 < 0 || d2 < 0 || d3 < 0, pos = d1 > 0 || d2 > 0 || d3 > 0;
                    if (!(neg && pos))
                        hit++;
                }
            if (hit)
                BlendPx(&f->bits[y * f->bw + x], c[0], c[1], c[2], a * hit / 16.0f);
        }
}

static void FillRR(Fence *f, RECT r, float rad, const float *c, float a, RECT clip)
{
    int x0 = ClampI(max(r.left, clip.left), 0, f->bw), x1 = ClampI(min(r.right, clip.right), 0, f->bw);
    int y0 = ClampI(max(r.top, clip.top), 0, f->bh), y1 = ClampI(min(r.bottom, clip.bottom), 0, f->bh);
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++)
        {
            float d = RRectDist(x + 0.5f, y + 0.5f, (float)r.left, (float)r.top, (float)r.right, (float)r.bottom, rad);
            float cov = Clamp01(0.5f - d);
            if (cov > 0)
                BlendPx(&f->bits[y * f->bw + x], c[0], c[1], c[2], a * cov);
        }
}

/* ------------------------------------------------------------------ */
/* 文字・アイコンの合成 (GDI で白黒に描いて、濃淡を透明度として重ねる)         */
/* ------------------------------------------------------------------ */
static HDC g_sdc;
static HBITMAP g_sbm;
static HGDIOBJ g_sold;
static uint32_t *g_sbits;
static int g_sw, g_sh;

static void ScratchFree(void)
{
    if (g_sdc)
    {
        SelectObject(g_sdc, g_sold);
        DeleteDC(g_sdc);
    }
    if (g_sbm)
        DeleteObject(g_sbm);
    g_sdc = NULL;
    g_sbm = NULL;
    g_sbits = NULL;
    g_sw = g_sh = 0;
}

static BOOL Scratch(int w, int h)
{
    if (g_sdc && w <= g_sw && h <= g_sh)
        return TRUE;
    int nw = max(w, g_sw), nh = max(h, g_sh);
    nw = max(nw, 96);
    nh = max(nh, 64);
    ScratchFree();
    BITMAPINFO bi;
    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = nw;
    bi.bmiHeader.biHeight = -nh;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    HDC scr = GetDC(NULL);
    g_sbm = CreateDIBSection(scr, &bi, DIB_RGB_COLORS, (void **)&g_sbits, NULL, 0);
    ReleaseDC(NULL, scr);
    g_sdc = CreateCompatibleDC(NULL);
    if (!g_sbm || !g_sdc)
    {
        ScratchFree();
        return FALSE;
    }
    g_sold = SelectObject(g_sdc, g_sbm);
    g_sw = nw;
    g_sh = nh;
    return TRUE;
}

static void TxtBlend(Fence *f, HFONT font, const wchar_t *s, RECT r, UINT fmt, const float *col, float alpha, RECT clip)
{
    int w = r.right - r.left, h = r.bottom - r.top;
    if (w <= 0 || h <= 0 || !s[0] || !Scratch(w, h))
        return;
    for (int y = 0; y < h; y++)
        memset(g_sbits + (size_t)y * g_sw, 0, (size_t)w * 4);
    SelectObject(g_sdc, font);
    SetBkMode(g_sdc, TRANSPARENT);
    SetTextColor(g_sdc, RGB(255, 255, 255));
    RECT lr = {0, 0, w, h};
    DrawTextW(g_sdc, s, -1, &lr, fmt);
    for (int y = 0; y < h; y++)
    {
        int dy = r.top + y;
        if (dy < clip.top || dy >= clip.bottom || dy < 0 || dy >= f->bh)
            continue;
        for (int x = 0; x < w; x++)
        {
            int c = (g_sbits[(size_t)y * g_sw + x] >> 8) & 255;
            int dx = r.left + x;
            if (!c || dx < clip.left || dx >= clip.right || dx < 0 || dx >= f->bw)
                continue;
            BlendPx(&f->bits[dy * f->bw + dx], col[0], col[1], col[2], alpha * c / 255.0f);
        }
    }
}

/* HICON → 乗算済みアルファの ARGB。黒地と白地に1回ずつ描いて透明度を求める (アイコンの形式に依存しない) */
static uint32_t *IconToPixels(HICON ic, int ip)
{
    if (!Scratch(ip, ip))
        return NULL;
    uint32_t *out = (uint32_t *)malloc((size_t)ip * ip * 4);
    if (!out)
        return NULL;
    for (int y = 0; y < ip; y++)
        memset(g_sbits + (size_t)y * g_sw, 0, (size_t)ip * 4);
    DrawIconEx(g_sdc, 0, 0, ic, ip, ip, 0, NULL, DI_NORMAL);
    for (int y = 0; y < ip; y++)
        for (int x = 0; x < ip; x++)
            out[y * ip + x] = g_sbits[(size_t)y * g_sw + x] & 0x00FFFFFFu;
    for (int y = 0; y < ip; y++)
        for (int x = 0; x < ip; x++)
            g_sbits[(size_t)y * g_sw + x] = 0x00FFFFFFu;
    DrawIconEx(g_sdc, 0, 0, ic, ip, ip, 0, NULL, DI_NORMAL);
    for (int y = 0; y < ip; y++)
        for (int x = 0; x < ip; x++)
        {
            uint32_t b = out[y * ip + x], w = g_sbits[(size_t)y * g_sw + x] & 0x00FFFFFFu;
            int dr = (int)((w >> 16) & 255) - (int)((b >> 16) & 255);
            int dg = (int)((w >> 8) & 255) - (int)((b >> 8) & 255);
            int db = (int)(w & 255) - (int)(b & 255);
            int a = 255 - (dr + dg + db) / 3;
            a = ClampI(a, 0, 255);
            if (a == 0)
            {
                out[y * ip + x] = 0;
                continue;
            }
            int r = min((int)((b >> 16) & 255), a), g = min((int)((b >> 8) & 255), a), bl = min((int)(b & 255), a);
            out[y * ip + x] = ((uint32_t)a << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)bl;
        }
    return out;
}

static void BlitIcon(Fence *f, const uint32_t *pix, int ip, int dx, int dy, RECT clip)
{
    for (int y = 0; y < ip; y++)
    {
        int Y = dy + y;
        if (Y < clip.top || Y >= clip.bottom || Y < 0 || Y >= f->bh)
            continue;
        for (int x = 0; x < ip; x++)
        {
            uint32_t s = pix[y * ip + x];
            uint32_t sa = s >> 24;
            int X = dx + x;
            if (!sa || X < clip.left || X >= clip.right || X < 0 || X >= f->bw)
                continue;
            uint32_t *d = &f->bits[Y * f->bw + X];
            uint32_t dv = *d, ia = 255 - sa;
            uint32_t a = sa + ((dv >> 24) & 255) * ia / 255;
            uint32_t r = ((s >> 16) & 255) + ((dv >> 16) & 255) * ia / 255;
            uint32_t g = ((s >> 8) & 255) + ((dv >> 8) & 255) * ia / 255;
            uint32_t b = (s & 255) + (dv & 255) * ia / 255;
            *d = (min(a, 255u) << 24) | (min(r, 255u) << 16) | (min(g, 255u) << 8) | min(b, 255u);
        }
    }
}

/* ------------------------------------------------------------------ */
/* 項目                                                                   */
/* ------------------------------------------------------------------ */
static const wchar_t *BaseName(const wchar_t *p)
{
    const wchar_t *s = wcsrchr(p, L'\\');
    return s ? s + 1 : p;
}

static void LoadItemInfo(VItem *it)
{
    SHFILEINFOW sfi;
    memset(&sfi, 0, sizeof(sfi));
    DWORD_PTR r = SHGetFileInfoW(it->path, 0, &sfi, sizeof(sfi), SHGFI_ICON | SHGFI_LARGEICON | SHGFI_DISPLAYNAME);
    if (r && sfi.hIcon)
    {
        it->ps = IconPx();
        it->pix = IconToPixels(sfi.hIcon, it->ps);
        DestroyIcon(sfi.hIcon);
    }
    if (r && sfi.szDisplayName[0])
        wcsncpy(it->name, sfi.szDisplayName, 79);
    else
        wcsncpy(it->name, BaseName(it->path), 79);
}

static void ClearItems(Fence *f)
{
    for (int i = 0; i < f->n; i++)
        free(f->items[i].pix);
    free(f->items);
    f->items = NULL;
    f->n = f->cap = 0;
    f->scroll = 0;
    f->hot = -1;
}

static BOOL AddItem(Fence *f, const wchar_t *path)
{
    if (!path || !path[0] || f->n >= MAX_ITEMS)
        return FALSE;
    for (int i = 0; i < f->n; i++)
        if (_wcsicmp(f->items[i].path, path) == 0)
            return FALSE;
    if (f->n >= f->cap)
    {
        int nc = f->cap ? f->cap * 2 : 16;
        VItem *p = (VItem *)realloc(f->items, sizeof(VItem) * nc);
        if (!p)
            return FALSE;
        f->items = p;
        f->cap = nc;
    }
    VItem *it = &f->items[f->n];
    memset(it, 0, sizeof(*it));
    wcsncpy(it->path, path, MAX_PATH - 1);
    LoadItemInfo(it);
    f->n++;
    return TRUE;
}

static void RemoveItem(Fence *f, int i)
{
    if (i < 0 || i >= f->n)
        return;
    free(f->items[i].pix);
    memmove(&f->items[i], &f->items[i + 1], sizeof(VItem) * (f->n - i - 1));
    f->n--;
    f->hot = -1;
}

/* ------------------------------------------------------------------ */
/* 実際のフォルダーの表示: 中身の列挙 (フォルダー優先・名前順)                */
/* ------------------------------------------------------------------ */
typedef struct
{
    DWORD dir;
    wchar_t path[MAX_PATH];
} PEnt;

static int CmpPEnt(const void *a, const void *b)
{
    const PEnt *x = (const PEnt *)a, *y = (const PEnt *)b;
    if (x->dir != y->dir)
        return x->dir ? -1 : 1;
    return _wcsicmp(BaseName(x->path), BaseName(y->path));
}

static void ReloadPortal(Fence *f, BOOL force)
{
    if (!f->portal[0])
        return;
    PEnt *ents = (PEnt *)malloc(sizeof(PEnt) * MAX_ITEMS);
    if (!ents)
        return;
    int cnt = 0;
    wchar_t pat[MAX_PATH + 4];
    size_t len = wcslen(f->portal);
    _snwprintf(pat, MAX_PATH + 3, L"%s%s*", f->portal, (len && f->portal[len - 1] == L'\\') ? L"" : L"\\");
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pat, &fd);
    if (h != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0)
                continue;
            if (fd.dwFileAttributes & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM))
                continue;
            if (cnt >= MAX_ITEMS)
                break;
            ents[cnt].dir = (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ? 1 : 0;
            _snwprintf(ents[cnt].path, MAX_PATH - 1, L"%s%s%s", f->portal,
                       (len && f->portal[len - 1] == L'\\') ? L"" : L"\\", fd.cFileName);
            ents[cnt].path[MAX_PATH - 1] = 0;
            cnt++;
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    qsort(ents, cnt, sizeof(PEnt), CmpPEnt);

    BOOL same = !force && cnt == f->n;
    for (int i = 0; same && i < cnt; i++)
        if (_wcsicmp(ents[i].path, f->items[i].path) != 0)
            same = FALSE;
    if (!same)
    {
        int keep = f->scroll;
        ClearItems(f);
        for (int i = 0; i < cnt; i++)
            AddItem(f, ents[i].path);
        f->scroll = ClampI(keep, 0, MaxScroll(f));
        Refresh(f);
    }
    free(ents);
}

/* ------------------------------------------------------------------ */
/* 保存 / 読み込み (viewfolder.ini)                                       */
/* ------------------------------------------------------------------ */
static void PutKV(wchar_t *buf, size_t *p, size_t cap, const wchar_t *k, const wchar_t *v)
{
    size_t need = wcslen(k) + 1 + wcslen(v) + 1;
    if (*p + need + 1 > cap)
        return;
    _snwprintf(buf + *p, need, L"%s=%s", k, v);
    *p += need;
}

static void PutInt(wchar_t *buf, size_t *p, size_t cap, const wchar_t *k, int v)
{
    wchar_t t[24];
    _snwprintf(t, 24, L"%d", v);
    PutKV(buf, p, cap, k, t);
}

static void Save(void)
{
    if (!g_ready || !g_ini[0])
        return;
    wchar_t v[24];
    _snwprintf(v, 24, L"%d", g_on ? 1 : 0);
    WritePrivateProfileStringW(L"ViewFolder", L"enabled", v, g_ini);
    _snwprintf(v, 24, L"%d", g_opacity);
    WritePrivateProfileStringW(L"ViewFolder", L"opacity", v, g_ini);
    _snwprintf(v, 24, L"%d", g_design);
    WritePrivateProfileStringW(L"ViewFolder", L"design", v, g_ini);
    _snwprintf(v, 24, L"%d", g_nf);
    WritePrivateProfileStringW(L"ViewFolder", L"count", v, g_ini);

    for (int i = 0; i < g_nf; i++)
    {
        Fence *f = g_f[i];
        wchar_t sec[24];
        _snwprintf(sec, 24, L"Fence%d", i);
        size_t cap = (size_t)(f->n + 16) * (MAX_PATH + 16) + 1024, p = 0;
        wchar_t *buf = (wchar_t *)malloc(cap * sizeof(wchar_t));
        if (!buf)
            continue;
        PutKV(buf, &p, cap, L"title", f->title);
        PutInt(buf, &p, cap, L"x", f->x);
        PutInt(buf, &p, cap, L"y", f->y);
        PutInt(buf, &p, cap, L"w", f->w);
        PutInt(buf, &p, cap, L"h", f->h);
        PutInt(buf, &p, cap, L"rolled", f->rolled ? 1 : 0);
        PutInt(buf, &p, cap, L"design", f->design);
        PutInt(buf, &p, cap, L"autohide", f->ah ? 1 : 0);
        PutInt(buf, &p, cap, L"pinned", f->pinned ? 1 : 0);
        PutInt(buf, &p, cap, L"z_order", f->zOrder);
        PutKV(buf, &p, cap, L"portal", f->portal);
        if (!f->portal[0])
        {
            PutInt(buf, &p, cap, L"count", f->n);
            for (int j = 0; j < f->n; j++)
            {
                wchar_t key[16];
                _snwprintf(key, 16, L"i%d", j);
                PutKV(buf, &p, cap, key, f->items[j].path);
            }
        }
        buf[p] = 0; /* セクションは二重のNULで終わる */
        WritePrivateProfileSectionW(sec, buf, g_ini);
        free(buf);
    }
    /* 削除されたビューのセクションを消す */
    for (int i = g_nf; i < MAX_FENCES; i++)
    {
        wchar_t sec[24];
        _snwprintf(sec, 24, L"Fence%d", i);
        WritePrivateProfileStringW(sec, NULL, NULL, g_ini);
    }
    if (!g_closing)
        Settings_RefreshViewfolder(); /* 設定画面の一覧を最新にする */
}

/* 日本語のパスが失われないよう、iniは UTF-16 (BOM付き) で作る */
static void EnsureUnicodeIni(void)
{
    if (GetFileAttributesW(g_ini) != INVALID_FILE_ATTRIBUTES)
        return;
    HANDLE h = CreateFileW(g_ini, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return;
    const unsigned char bom[2] = {0xFF, 0xFE};
    DWORD wr;
    WriteFile(h, bom, 2, &wr, NULL);
    CloseHandle(h);
}

/* ------------------------------------------------------------------ */
/* 最奥への配置: デスクトップ本体 (Progman / WorkerW) の直上                 */
/* (weather.c などと同じ方式)                                              */
/* ------------------------------------------------------------------ */
static BOOL ClassIs(HWND w, const wchar_t *name)
{
    wchar_t c[32];
    return GetClassNameW(w, c, 32) && wcscmp(c, name) == 0;
}

static BOOL IsDesktopHost(HWND w) { return ClassIs(w, L"Progman") || ClassIs(w, L"WorkerW"); }

static BOOL IsOurs(HWND w)
{
    return ClassIs(w, L"PromViewFolderWnd") || ClassIs(w, L"PromWeatherWnd") || ClassIs(w, L"PromClockWnd") ||
           ClassIs(w, L"PromPhotoFrameWnd") || ClassIs(w, L"PromSearchBarWnd") || ClassIs(w, L"PromSysMonWnd") ||
           ClassIs(w, L"PromMemoWnd");
}

static BOOL AtDesktopLevel(HWND h)
{
    HWND w = GetWindow(h, GW_HWNDNEXT);
    while (w && IsOurs(w))
        w = GetWindow(w, GW_HWNDNEXT);
    return w && IsDesktopHost(w);
}

static void ZPlace(Fence *f)
{
    if (!f->hwnd || Settings_WidgetZOrderIsCurrent(f->hwnd, AtDesktopLevel(f->hwnd), f->zOrder))
        return;
    HWND host = NULL;
    for (HWND w = GetTopWindow(NULL); w; w = GetWindow(w, GW_HWNDNEXT))
        if (IsDesktopHost(w))
        {
            host = w;
            break;
        }
    if (!host)
        return;
    HWND after = GetWindow(host, GW_HWNDPREV);
    if (!after || (GetWindowLongW(after, GWL_EXSTYLE) & WS_EX_TOPMOST))
        after = HWND_NOTOPMOST;
    Settings_ApplyWidgetZOrder(f->hwnd, after, f->zOrder);
}

void Viewfolder_ApplyZOrder(void)
{
    for (int i = 0; i < g_nf; ++i)
        if (g_f[i])
            ZPlace(g_f[i]);
}

/* ------------------------------------------------------------------ */
/* 描画                                                                   */
/* ------------------------------------------------------------------ */
static int CALLBACK FontProbe(const LOGFONTW *lf, const TEXTMETRICW *tm, DWORD type, LPARAM p)
{
    (void)lf;
    (void)tm;
    (void)type;
    *(BOOL *)p = TRUE;
    return 0; /* 1つ見つかれば十分 */
}

static BOOL HasFont(const wchar_t *name)
{
    LOGFONTW lf;
    memset(&lf, 0, sizeof(lf));
    lf.lfCharSet = DEFAULT_CHARSET;
    wcsncpy(lf.lfFaceName, name, LF_FACESIZE - 1);
    BOOL found = FALSE;
    HDC dc = GetDC(NULL);
    EnumFontFamiliesExW(dc, &lf, FontProbe, (LPARAM)&found, 0);
    ReleaseDC(NULL, dc);
    return found;
}

/* ヒラギノ角ゴ (macOS) に近い、やわらかく読みやすい日本語フォントを探して使う。
 * 入っている最初のものを採用: ヒラギノ → Zen Kaku Gothic New → BIZ UDPゴシック → 游ゴシック UI。
 * viewfolder.ini の [ViewFolder] font=フォント名 で好きなフォントを指定することもできる */
static void PickFontName(void)
{
    static const wchar_t *const cand[] = {L"Hiragino Sans", L"Hiragino Kaku Gothic ProN", L"ヒラギノ角ゴ ProN",
                                          L"ヒラギノ角ゴシック", L"Zen Kaku Gothic New", L"BIZ UDPGothic",
                                          L"Yu Gothic UI", L"Meiryo UI"};
    wchar_t want[LF_FACESIZE];
    want[0] = 0;
    if (g_ini[0])
        GetPrivateProfileStringW(L"ViewFolder", L"font", L"", want, LF_FACESIZE, g_ini);
    if (want[0] && HasFont(want))
    {
        wcscpy(g_fontName, want);
        return;
    }
    for (int i = 0; i < (int)(sizeof(cand) / sizeof(cand[0])); i++)
        if (HasFont(cand[i]))
        {
            wcscpy(g_fontName, cand[i]);
            return;
        }
    wcscpy(g_fontName, L"Segoe UI");
}

static void MakeFonts(void)
{
    if (g_font)
        DeleteObject(g_font);
    if (g_fontB)
        DeleteObject(g_fontB);
    PickFontName();
    /* 文字は白黒で描いて自前で合成するので、ClearType ではなくグレースケールの滑らかさにする */
    g_font = CreateFontW(-S(12), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                         ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, g_fontName);
    g_fontB = CreateFontW(-S(13), 0, 0, 0, FW_MEDIUM, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                          CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, g_fontName);
}

static void FreeBuffers(Fence *f)
{
    if (f->dc)
    {
        SelectObject(f->dc, f->oldBmp);
        DeleteDC(f->dc);
    }
    if (f->dib)
        DeleteObject(f->dib);
    free(f->bg);
    f->dc = NULL;
    f->dib = NULL;
    f->bits = NULL;
    f->bg = NULL;
    f->bw = f->bh = 0;
    f->bgValid = FALSE;
}

static BOOL MakeBuffers(Fence *f)
{
    int W = f->w, H = WinH(f);
    if (f->bits && f->bw == W && f->bh == H)
        return TRUE;
    FreeBuffers(f);
    BITMAPINFO bi;
    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = W;
    bi.bmiHeader.biHeight = -H;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    HDC scr = GetDC(NULL);
    f->dib = CreateDIBSection(scr, &bi, DIB_RGB_COLORS, (void **)&f->bits, NULL, 0);
    ReleaseDC(NULL, scr);
    f->dc = CreateCompatibleDC(NULL);
    f->bg = (uint32_t *)malloc((size_t)W * H * 4);
    if (!f->dib || !f->dc || !f->bg)
    {
        FreeBuffers(f);
        return FALSE;
    }
    f->oldBmp = SelectObject(f->dc, f->dib);
    f->bw = W;
    f->bh = H;
    return TRUE;
}

/* 背景: 塗り (グラデーション) / 光沢 / 縁の発光 / 枠線 / タイトルバー */
static void BuildBg(Fence *f)
{
    const VTheme *T = &kTh[ClampI(f->design, 0, N_DESIGNS - 1)];
    int W = f->bw, H = f->bh, th = TitleH();
    memset(f->bg, 0, (size_t)W * H * 4);
    float mul = g_opacity / (float)DEF_OPACITY;
    float bw = fmaxf(1.0f, S(1) * T->bw), gr = (float)S(10);
    float rad = fminf((float)S((int)T->rad), H * 0.5f);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++)
        {
            float px = x + 0.5f, py = y + 0.5f;
            float d = RRectDist(px, py, 0, 0, (float)W, (float)H, rad);
            float cov = Clamp01(0.5f - d);
            if (cov <= 0)
                continue;
            uint32_t *p = &f->bg[y * W + x];
            float t = T->diag ? Clamp01((px / W + py / H) * 0.5f) : Clamp01(py / H);
            float fa = fminf(1.0f, Lerpf(T->f0[3], T->f1[3], t) * mul);
            BlendPx(p, Lerpf(T->f0[0], T->f1[0], t), Lerpf(T->f0[1], T->f1[1], t), Lerpf(T->f0[2], T->f1[2], t),
                    fa * cov);
            if (T->shine > 0 && py < H * 0.5f)
                BlendPx(p, 255, 255, 255, T->shine * (1.0f - py / (H * 0.5f)) * cov);
            if (y < th) /* タイトルバーは少し暗く */
                BlendPx(p, 0, 0, 0, 0.22f * cov);
            float cr = Lerpf(T->b0[0], T->b1[0], t), cg = Lerpf(T->b0[1], T->b1[1], t), cb = Lerpf(T->b0[2], T->b1[2], t),
                  ca = Lerpf(T->b0[3], T->b1[3], t);
            if (y == th && H > th + 2) /* タイトルバーの下の区切り線 */
                BlendPx(p, cr, cg, cb, 0.28f * cov);
            if (T->glow > 0)
            {
                float k = Clamp01(1.0f + d / gr); /* d は内側で負。縁に近いほど 1 */
                BlendPx(p, cr, cg, cb, T->glow * k * k * cov);
            }
            float bd = Clamp01(0.5f - (fabsf(d + bw * 0.5f) - bw * 0.5f));
            if (bd > 0)
                BlendPx(p, cr, cg, cb, ca * bd);
        }
}

static int PeekSide(void);

/* 左右の端に隠れている間は、細い帯にタイトルを縦(上から下)に表示する */
static BOOL WantVert(const Fence *f)
{
    return f->ah && f->hedge < 2 && f->slide > 0.5f && !f->rolled;
}

/* 横に描いた文字を時計回りに90度回して重ねる (上から下へ読む縦のタイトル)。
 * r は回転後 (縦長) の矩形 */
static void TxtBlendVert(Fence *f, HFONT font, const wchar_t *s, RECT r, const float *col, float alpha)
{
    int len = r.bottom - r.top, thick = r.right - r.left; /* 回転前の幅 = 縦の長さ / 高さ = 横の厚み */
    if (len <= 0 || thick <= 0 || !s[0] || !Scratch(len, thick))
        return;
    for (int y = 0; y < thick; y++)
        memset(g_sbits + (size_t)y * g_sw, 0, (size_t)len * 4);
    SelectObject(g_sdc, font);
    SetBkMode(g_sdc, TRANSPARENT);
    SetTextColor(g_sdc, RGB(255, 255, 255));
    RECT lr = {0, 0, len, thick};
    DrawTextW(g_sdc, s, -1, &lr, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
    for (int y = 0; y < thick; y++)
        for (int x = 0; x < len; x++)
        {
            int c = (g_sbits[(size_t)y * g_sw + x] >> 8) & 255;
            if (!c)
                continue;
            int dx = r.left + (thick - 1 - y), dy = r.top + x;
            if (dx < 0 || dx >= f->bw || dy < 0 || dy >= f->bh)
                continue;
            BlendPx(&f->bits[dy * f->bw + dx], col[0], col[1], col[2], alpha * c / 255.0f);
        }
}

static void RenderFence(Fence *f)
{
    if (!f->hwnd || !MakeBuffers(f))
        return;
    if (!f->bgValid)
    {
        BuildBg(f);
        f->bgValid = TRUE;
    }
    int W = f->bw, H = f->bh, th = TitleH();
    memcpy(f->bits, f->bg, (size_t)W * H * 4);
    const VTheme *T = &kTh[ClampI(f->design, 0, N_DESIGNS - 1)];
    RECT all = {0, 0, W, H};

    f->vert = WantVert(f);
    if (f->vert)
    { /* 隠れている間: 左側の細い帯に、三角と縦書きのタイトルだけを描く */
        int pk = PeekSide();
        float cx = pk * 0.5f, cy = (float)S(15), r = (float)S(4);
        FillTri(f, cx - r * 0.5f, cy - r, cx - r * 0.5f, cy + r, cx + r, cy, T->dat, 0.85f); /* ▶ */
        RECT vt = {S(4), S(30), pk - S(4), H - S(8)};
        TxtBlendVert(f, g_fontB, f->title, vt, T->acc, 1.0f);
        POINT src0 = {0, 0};
        SIZE sz0 = {W, H};
        BLENDFUNCTION bf0 = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
        UpdateLayeredWindow(f->hwnd, NULL, NULL, &sz0, f->dc, &src0, 0, &bf0, ULW_ALPHA);
        return;
    }

    /* 巻き上げ表示の三角 (展開中: ▼ / 巻き上げ中: ▶) */
    {
        float cx = (float)S(14), cy = th * 0.5f, r = (float)S(4);
        if (f->rolled)
            FillTri(f, cx - r * 0.5f, cy - r, cx - r * 0.5f, cy + r, cx + r, cy, T->dat, 0.85f);
        else
            FillTri(f, cx - r, cy - r * 0.5f, cx + r, cy - r * 0.5f, cx, cy + r, T->dat, 0.85f);
    }
    RECT tt = {S(26), 0, W - S(8) - (f->pinned ? S(14) : 0), th};
    TxtBlend(f, g_fontB, f->title, tt, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX, T->acc, 1.0f, all);
    if (f->pinned) /* ピン留め中の目印: タイトル右端の小さな丸 */
    {
        RECT pr = {W - S(18), th / 2 - S(3), W - S(12), th / 2 + S(3)};
        FillRR(f, pr, (float)S(3), T->acc, 0.9f, all);
    }

    if (!f->rolled)
    {
        RECT clip = {0, th + 1, W, H};
        for (int i = 0; i < f->n; i++)
        {
            RECT r;
            ItemRect(f, i, &r);
            if (r.bottom < th || r.top > H)
                continue;
            if (i == f->hot)
            {
                RECT hr = {r.left + 2, r.top + 2, r.right - 2, r.bottom - 2};
                FillRR(f, hr, (float)S(4), T->acc, 0.17f, clip);
            }
            VItem *it = &f->items[i];
            if (it->pix)
                BlitIcon(f, it->pix, it->ps, r.left + (CellW() - it->ps) / 2, r.top + S(6), clip);
            RECT lt = {r.left + S(3), r.top + S(6) + IconPx() + S(3), r.right - S(3), r.bottom - S(2)};
            TxtBlend(f, g_font, it->name, lt, DT_CENTER | DT_WORDBREAK | DT_END_ELLIPSIS | DT_NOPREFIX, T->txt, 0.96f,
                     clip);
        }
        if (f->n == 0)
        {
            RECT hr = {Pad(), th, W - Pad(), H};
            TxtBlend(f, g_font, f->portal[0] ? L"(このフォルダーは空です)" : L"ここにファイルをドロップして登録", hr,
                     DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX, T->dat, 0.75f, clip);
        }
        /* サイズ変更のつまみ */
        for (int k = 1; k <= 3; k++)
        {
            float d = (float)S(4) * k;
            DrawSeg(f, W - d - S(2), (float)(H - S(3)), (float)(W - S(3)), H - d - S(2), 1.2f * g_dpi, T->dat, 0.7f);
        }
    }

    POINT src = {0, 0};
    SIZE sz = {W, H};
    BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(f->hwnd, NULL, NULL, &sz, f->dc, &src, 0, &bf, ULW_ALPHA);
}

static void Refresh(Fence *f) { RenderFence(f); }

/* ------------------------------------------------------------------ */
/* 大きさ・位置                                                            */
/* ------------------------------------------------------------------ */
/* ---- 端に隠す: 位置の計算 ----
 *   隠れるとタイトルバー(左右の端では左端の細い帯)だけが画面の端に残る。
 *   左・上: ウィンドウは動かさず、表示範囲(リージョン)だけを狭める
 *   右・下: ウィンドウごと端へ引っ込める (はみ出した部分はリージョンで切り取る = 隣のモニターに漏れない) */
static int PeekSide(void) { return S(44); }

static RECT WorkOf(const Fence *f)
{
    RECT r = {f->x, f->y, f->x + f->w, f->y + WinH(f)};
    MONITORINFO mi;
    memset(&mi, 0, sizeof(mi));
    mi.cbSize = sizeof(mi);
    if (!GetMonitorInfoW(MonitorFromRect(&r, MONITOR_DEFAULTTONEAREST), &mi))
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &mi.rcWork, 0);
    return mi.rcWork;
}

/* 現在の画面上の見えている矩形を返し、必要なら位置・リージョンも反映する */
static RECT PlaceFence(Fence *f, BOOL apply)
{
    int w = f->w, wh = WinH(f);
    int x = f->x, y = f->y;
    int cr = w, cb = wh; /* ウィンドウ内の表示範囲 (右端・下端) */
    if (f->ah)
    {
        RECT wk = WorkOf(f);
        float s = f->slide;
        switch (f->hedge)
        {
        case 0: /* 左: 端に貼り付き、右側を切り取る */
            x = wk.left;
            y = ClampI(y, wk.top, max(wk.top, wk.bottom - wh));
            cr = PeekSide() + (int)((1.0f - s) * (w - PeekSide()) + 0.5f);
            break;
        case 1: /* 右: 端へ引っ込める */
            y = ClampI(y, wk.top, max(wk.top, wk.bottom - wh));
            x = wk.right - w + (int)(s * (w - PeekSide()) + 0.5f);
            cr = min(w, wk.right - x);
            break;
        case 2: /* 上: 端に貼り付き、下側を切り取る (タイトルバーは残る) */
            y = wk.top;
            x = ClampI(x, wk.left, max(wk.left, wk.right - w));
            cb = min(wh, TitleH() + (int)((1.0f - s) * (wh - TitleH()) + 0.5f));
            break;
        default: /* 下: 端へ引っ込める (タイトルバーは残る) */
            x = ClampI(x, wk.left, max(wk.left, wk.right - w));
            y = wk.bottom - wh + (int)(s * (wh - min(TitleH(), wh)) + 0.5f);
            cb = min(wh, wk.bottom - y);
            break;
        }
    }
    if (apply && f->hwnd)
    {
        SetWindowPos(f->hwnd, NULL, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
        if (cr < w || cb < wh)
            SetWindowRgn(f->hwnd, CreateRectRgn(0, 0, max(cr, 1), max(cb, 1)), TRUE);
        else
            SetWindowRgn(f->hwnd, NULL, TRUE);
    }
    RECT out = {x, y, x + cr, y + cb};
    return out;
}

/* いちばん近い端を選んで、そこへ貼り付ける */
static void SnapEdge(Fence *f)
{
    RECT wk = WorkOf(f);
    int wh = WinH(f);
    int dl = abs(f->x - wk.left), dr = abs(wk.right - (f->x + f->w));
    int dt = abs(f->y - wk.top), db = abs(wk.bottom - (f->y + wh));
    int best = dl, e = 0;
    if (dr < best)
        best = dr, e = 1;
    if (dt < best)
        best = dt, e = 2;
    if (db < best)
        best = db, e = 3;
    f->hedge = e;
    switch (e)
    {
    case 0:
        f->x = wk.left;
        break;
    case 1:
        f->x = wk.right - f->w;
        break;
    case 2:
        f->y = wk.top;
        break;
    default:
        f->y = wk.bottom - wh;
        break;
    }
}

static void StartSlide(Fence *f, float to)
{
    f->slideTo = to;
    if (f->hwnd && f->slide != to)
    {
        UINT interval = (UINT)Settings_GetWidgetFpsInterval(WIDGET_FPS_VIEW, 16);
        SetTimer(f->hwnd, TIMER_SLIDE, interval, NULL);
    }
}

void Viewfolder_SetAnimationFps(int fps)
{
    (void)fps;
    UINT interval = (UINT)Settings_GetWidgetFpsInterval(WIDGET_FPS_VIEW, 16);
    for (int i = 0; i < g_nf; i++)
        if (g_f[i] && g_f[i]->hwnd && g_f[i]->slide != g_f[i]->slideTo)
            SetTimer(g_f[i]->hwnd, TIMER_SLIDE, interval, NULL);
}

static void ApplySize(Fence *f)
{
    int wh = WinH(f);
    f->scroll = ClampI(f->scroll, 0, MaxScroll(f));
    SetWindowPos(f->hwnd, NULL, 0, 0, f->w, wh, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    f->bgValid = FALSE;
    RenderFence(f);
    if (f->ah && !f->drag)
        PlaceFence(f, TRUE);
}

/* デザイン・濃さが変わったとき: 背景を作り直す */
static void Restyle(Fence *f)
{
    f->bgValid = FALSE;
    RenderFence(f);
}

/* はみ出しても構わないが、つかめる部分 (40px) は必ず画面内に残す */
static void ClampToWork(Fence *f)
{
    RECT r = {f->x, f->y, f->x + f->w, f->y + f->h};
    MONITORINFO mi;
    memset(&mi, 0, sizeof(mi));
    mi.cbSize = sizeof(mi);
    if (!GetMonitorInfoW(MonitorFromRect(&r, MONITOR_DEFAULTTONEAREST), &mi))
        return;
    const int keep = 40;
    f->x = ClampI(f->x, mi.rcWork.left - f->w + keep, mi.rcWork.right - keep);
    f->y = ClampI(f->y, mi.rcWork.top, mi.rcWork.bottom - keep);
}

static void SaveRect(Fence *f)
{
    RECT r;
    GetWindowRect(f->hwnd, &r);
    f->x = r.left;
    f->y = r.top;
    if (f->ah)
    { /* ドラッグを終えたら、いちばん近い端に貼り付ける */
        SnapEdge(f);
        PlaceFence(f, TRUE);
    }
}

/* ------------------------------------------------------------------ */
/* ビューの作成 / 削除                                                     */
/* ------------------------------------------------------------------ */
static LRESULT CALLBACK FenceProc(HWND h, UINT m, WPARAM w, LPARAM l);

static void CreateFenceWindow(Fence *f)
{
    ClampToWork(f);
    f->hwnd = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_LAYERED | WS_EX_ACCEPTFILES, L"PromViewFolderWnd", f->title,
                              WS_POPUP, f->x, f->y, f->w, WinH(f), NULL, NULL, g_hInst, f);
    if (!f->hwnd)
        return;
    if (f->ah)
    { /* 端に隠す設定のビューは、隠れた状態で始まる */
        SnapEdge(f);
        f->slide = f->slideTo = 1.0f;
        f->leaveTick = 0;
        SetTimer(f->hwnd, TIMER_HIDE, 50, NULL);
    }
    ApplySize(f);
    ZPlace(f);
    ShowWindow(f->hwnd, g_on ? SW_SHOWNOACTIVATE : SW_HIDE);
    ZPlace(f);
    SetTimer(f->hwnd, TIMER_Z, 1000, NULL);
    if (f->portal[0])
        SetTimer(f->hwnd, TIMER_PORTAL, 3000, NULL);
}

static Fence *NewFence(void)
{
    if (g_nf >= MAX_FENCES)
        return NULL;
    Fence *f = (Fence *)calloc(1, sizeof(Fence));
    if (!f)
        return NULL;
    wcscpy(f->title, DEF_TITLE);
    f->w = S(340);
    f->h = S(260);
    f->x = f->y = POS_AUTO;
    f->hot = -1;
    f->design = g_design;
    f->zOrder = 1;
    g_f[g_nf++] = f;
    return f;
}

static void FreeFence(Fence *f)
{
    if (f->edit)
        DestroyWindow(f->edit);
    f->edit = NULL;
    if (f->hwnd)
        DestroyWindow(f->hwnd);
    f->hwnd = NULL;
    FreeBuffers(f);
    ClearItems(f);
    free(f);
}

static void DeleteFence(Fence *f)
{
    int idx = -1;
    for (int i = 0; i < g_nf; i++)
        if (g_f[i] == f)
            idx = i;
    if (idx < 0)
        return;
    FreeFence(f);
    for (int k = idx; k < g_nf - 1; k++)
        g_f[k] = g_f[k + 1];
    g_f[--g_nf] = NULL;
    Save();
}

/* ------------------------------------------------------------------ */
/* 名前の変更 (タイトルバーの上にEDITを重ねる。独立したウィンドウ)           */
/* ------------------------------------------------------------------ */
static LRESULT CALLBACK EditProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    Fence *f = (Fence *)GetWindowLongPtrW(h, GWLP_USERDATA);
    if (!f)
        return DefWindowProcW(h, m, w, l);
    if (m == WM_KEYDOWN && (w == VK_RETURN || w == VK_ESCAPE))
    {
        PostMessageW(f->hwnd, WM_VF_ENDEDIT, w == VK_RETURN ? 1 : 0, 0);
        return 0;
    }
    if (m == WM_CHAR && (w == VK_RETURN || w == VK_ESCAPE))
        return 0;
    if (m == WM_KILLFOCUS)
        PostMessageW(f->hwnd, WM_VF_ENDEDIT, 1, 0);
    return CallWindowProcW(f->editOld, h, m, w, l);
}

static void StartRename(Fence *f)
{
    if (f->edit || !f->hwnd)
        return;
    RECT wr;
    GetWindowRect(f->hwnd, &wr);
    f->edit = CreateWindowExW(WS_EX_TOOLWINDOW, L"EDIT", f->title, WS_POPUP | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                              wr.left + S(24), wr.top + S(3), f->w - S(32), TitleH() - S(6), f->hwnd, NULL, g_hInst, NULL);
    if (!f->edit)
        return;
    SetWindowLongPtrW(f->edit, GWLP_USERDATA, (LONG_PTR)f);
    f->editOld = (WNDPROC)SetWindowLongPtrW(f->edit, GWLP_WNDPROC, (LONG_PTR)EditProc);
    SendMessageW(f->edit, WM_SETFONT, (WPARAM)g_font, TRUE);
    SendMessageW(f->edit, EM_LIMITTEXT, 60, 0);
    SetForegroundWindow(f->edit); /* 入力を受けるため一時的に前面へ。終わったら ZPlace で最奥へ戻す */
    SetFocus(f->edit);
    SendMessageW(f->edit, EM_SETSEL, 0, -1);
}

static void EndRename(Fence *f, BOOL commit)
{
    if (!f->edit)
        return;
    HWND e = f->edit;
    f->edit = NULL;
    if (commit)
    {
        wchar_t t[64];
        GetWindowTextW(e, t, 64);
        if (t[0])
            wcscpy(f->title, t);
    }
    DestroyWindow(e);
    SetWindowTextW(f->hwnd, f->title);
    Refresh(f);
    ZPlace(f);
    Save();
}

/* ------------------------------------------------------------------ */
/* メニュー / 操作                                                         */
/* ------------------------------------------------------------------ */
static BOOL PickFolder(HWND owner, wchar_t *out)
{
    BROWSEINFOW bi;
    memset(&bi, 0, sizeof(bi));
    bi.hwndOwner = owner;
    bi.lpszTitle = L"表示するフォルダーを選んでください";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    PIDLIST_ABSOLUTE pidl = SHBrowseForFolderW(&bi);
    if (!pidl)
        return FALSE;
    BOOL ok = SHGetPathFromIDListW(pidl, out);
    CoTaskMemFree(pidl);
    return ok;
}

static void OpenItem(const VItem *it)
{
    ShellExecuteW(NULL, L"open", it->path, NULL, NULL, SW_SHOWNORMAL);
}

static void ToggleRoll(Fence *f)
{
    if (f->edit)
        EndRename(f, TRUE);
    f->rolled = !f->rolled;
    ApplySize(f);
    Save();
}

static void FenceMenu(Fence *f, POINT scr)
{
    HMENU m = CreatePopupMenu();
    HMENU dm = CreatePopupMenu();
    for (int i = 0; i < N_DESIGNS; i++)
        AppendMenuW(dm, MF_STRING | (i == f->design ? MF_CHECKED : 0), MENU_DESIGN + i, kDesignName[i]);
    AppendMenuW(m, MF_STRING, MENU_RENAME, L"名前を変更");
    AppendMenuW(m, MF_STRING, MENU_ROLL, f->rolled ? L"展開" : L"巻き上げ");
    AppendMenuW(m, MF_STRING | (f->pinned ? MF_CHECKED : 0), MENU_PIN, L"ピン留め (移動・大きさ変更を固定)");
    AppendMenuW(m, MF_POPUP, (UINT_PTR)dm, L"デザイン");
    AppendMenuW(m, MF_STRING | (f->ah ? MF_CHECKED : 0), MENU_AUTOHIDE, L"端に隠す (近づくとスライド表示)");
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING, MENU_PORTAL, L"実際のフォルダーを表示…");
    if (f->portal[0])
        AppendMenuW(m, MF_STRING, MENU_UNPORTAL, L"実際のフォルダーの表示を解除");
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, g_nf < MAX_FENCES ? MF_STRING : MF_STRING | MF_GRAYED, MENU_NEW, L"新しいビューを追加");
    AppendMenuW(m, MF_STRING, MENU_DELETE, L"このビューを削除");
    SetForegroundWindow(f->hwnd);
    f->menuOpen = TRUE; /* メニュー表示中は隠れない */
    int cmd = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, scr.x, scr.y, 0, f->hwnd, NULL);
    f->menuOpen = FALSE;
    f->leaveTick = GetTickCount();
    PostMessageW(f->hwnd, WM_NULL, 0, 0);
    DestroyMenu(m); /* 入れ子のメニューも一緒に破棄される */

    if (cmd >= MENU_DESIGN && cmd < MENU_DESIGN + N_DESIGNS)
    {
        f->design = cmd - MENU_DESIGN;
        Restyle(f);
        Save();
        ZPlace(f);
        return;
    }
    switch (cmd)
    {
    case MENU_RENAME:
        StartRename(f);
        return;
    case MENU_ROLL:
        ToggleRoll(f);
        break;
    case MENU_PIN:
        f->pinned = !f->pinned;
        Save();
        break;
    case MENU_AUTOHIDE:
        f->ah = !f->ah;
        f->slide = f->slideTo = 0.0f;
        f->leaveTick = GetTickCount();
        KillTimer(f->hwnd, TIMER_SLIDE);
        if (f->ah)
        {
            SnapEdge(f);
            SetTimer(f->hwnd, TIMER_HIDE, 50, NULL);
        }
        else
            KillTimer(f->hwnd, TIMER_HIDE);
        PlaceFence(f, TRUE); /* 隠す設定を外したときは、貼り付いていた位置に全体を表示 */
        Save();
        break;
    case MENU_PORTAL:
    {
        wchar_t p[MAX_PATH];
        if (PickFolder(f->hwnd, p))
        {
            if (wcscmp(f->title, DEF_TITLE) == 0)
            {
                const wchar_t *nm = BaseName(p);
                wcsncpy(f->title, nm[0] ? nm : p, 63);
                SetWindowTextW(f->hwnd, f->title);
            }
            wcscpy(f->portal, p);
            ClearItems(f);
            ReloadPortal(f, TRUE);
            SetTimer(f->hwnd, TIMER_PORTAL, 3000, NULL);
            Save();
        }
        break;
    }
    case MENU_UNPORTAL:
        f->portal[0] = 0;
        ClearItems(f);
        KillTimer(f->hwnd, TIMER_PORTAL);
        Save();
        break;
    case MENU_NEW:
        Viewfolder_New();
        return;
    case MENU_DELETE:
        if (f->n > 0 && !f->portal[0])
        {
            if (MessageBoxW(f->hwnd, L"このビューを削除しますか?\n(登録したファイル自体は削除されません)", L"PromDock",
                            MB_YESNO | MB_ICONQUESTION) != IDYES)
                break;
        }
        DeleteFence(f);
        return; /* f は解放済み */
    default:
        break;
    }
    ZPlace(f);
    Refresh(f);
}

static void ItemMenu(Fence *f, int idx, POINT scr)
{
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING, MENU_OPEN, L"開く");
    AppendMenuW(m, MF_STRING, MENU_LOCATE, L"ファイルの場所を開く");
    if (!f->portal[0])
    {
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        AppendMenuW(m, MF_STRING, MENU_REMOVE, L"ビューから外す");
    }
    SetForegroundWindow(f->hwnd);
    f->menuOpen = TRUE;
    int cmd = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, scr.x, scr.y, 0, f->hwnd, NULL);
    f->menuOpen = FALSE;
    f->leaveTick = GetTickCount();
    PostMessageW(f->hwnd, WM_NULL, 0, 0);
    DestroyMenu(m);

    if (cmd == MENU_OPEN)
        OpenItem(&f->items[idx]);
    else if (cmd == MENU_LOCATE)
    {
        wchar_t prm[MAX_PATH + 16];
        _snwprintf(prm, MAX_PATH + 15, L"/select,\"%s\"", f->items[idx].path);
        ShellExecuteW(NULL, L"open", L"explorer.exe", prm, NULL, SW_SHOWNORMAL);
    }
    else if (cmd == MENU_REMOVE)
    {
        RemoveItem(f, idx);
        f->scroll = ClampI(f->scroll, 0, MaxScroll(f));
        Save();
    }
    ZPlace(f);
    Refresh(f);
}

/* ------------------------------------------------------------------ */
/* ウィンドウプロシージャ                                                   */
/* ------------------------------------------------------------------ */
static LRESULT CALLBACK FenceProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    Fence *f = (Fence *)GetWindowLongPtrW(h, GWLP_USERDATA);
    if (m == WM_NCCREATE)
    {
        f = (Fence *)((CREATESTRUCTW *)l)->lpCreateParams;
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)f);
        return DefWindowProcW(h, m, w, l);
    }
    if (!f)
        return DefWindowProcW(h, m, w, l);

    switch (m)
    {
    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT: /* 描画は UpdateLayeredWindow で行う。無効領域だけ解消する */
    {
        PAINTSTRUCT ps;
        BeginPaint(h, &ps);
        EndPaint(h, &ps);
        return 0;
    }

    case WM_MOUSEACTIVATE: /* クリックしても前面に出ない */
        return MA_NOACTIVATE;

    case WM_LBUTTONDOWN:
    {
        int x = (short)LOWORD(l), y = (short)HIWORD(l);
        if (f->edit)
        {
            EndRename(f, TRUE);
            return 0;
        }
        if (f->ah && f->slide > 0.0f)
        { /* スライド途中でつかんだら、すぐ全部表示する */
            f->slide = f->slideTo = 0.0f;
            KillTimer(h, TIMER_SLIDE);
            if (f->vert)
                RenderFence(f);
            PlaceFence(f, TRUE);
            y = (short)HIWORD(l); /* クライアント座標は変わらない */
        }
        if (f->pinned) /* ピン留め中は移動も大きさ変更もしない (ダブルクリックの巻き上げは使える) */
            return 0;
        if (InGrip(f, x, y))
            f->drag = 2;
        else if (y < TitleH())
            f->drag = 1;
        if (f->drag)
        {
            GetCursorPos(&f->dragCur);
            GetWindowRect(h, &f->dragRect);
            f->dragRect.bottom = f->dragRect.top + f->h; /* サイズ変更の基準は展開時の高さ */
            SetCapture(h);
        }
        return 0;
    }

    case WM_LBUTTONDBLCLK:
    {
        int x = (short)LOWORD(l), y = (short)HIWORD(l);
        if (y < TitleH())
            ToggleRoll(f);
        else
        {
            int i = HitItem(f, x, y);
            if (i >= 0)
                OpenItem(&f->items[i]);
        }
        return 0;
    }

    case WM_MOUSEMOVE:
    {
        int x = (short)LOWORD(l), y = (short)HIWORD(l);
        if (f->drag)
        {
            POINT c;
            GetCursorPos(&c);
            int dx = c.x - f->dragCur.x, dy = c.y - f->dragCur.y;
            if (f->drag == 1)
            {
                /* 他のウィジェット・画面の端にそろえる (Alt を押している間は無効) */
                int nx = f->dragRect.left + dx, ny = f->dragRect.top + dy;
                WidgetSnap_Move(h, &nx, &ny);
                SetWindowPos(h, NULL, nx, ny, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
            }
            else
            {
                int nw = (int)(f->dragRect.right - f->dragRect.left) + dx;
                int nh = (int)(f->dragRect.bottom - f->dragRect.top) + dy;
                /* 巻き上げ中は見えている高さが違うので、幅だけそろえる */
                WidgetSnap_Size(h, f->dragRect.left, f->dragRect.top, &nw, f->rolled ? NULL : &nh);
                f->w = max(MinW(), nw);
                f->h = max(MinH(), nh);
                ApplySize(f);
            }
            return 0;
        }
        int hot = HitItem(f, x, y);
        if (hot != f->hot)
        {
            f->hot = hot;
            Refresh(f);
        }
        if (!f->tracking)
        {
            TRACKMOUSEEVENT te = {sizeof(te), TME_LEAVE, h, 0};
            TrackMouseEvent(&te);
            f->tracking = TRUE;
        }
        SetCursor(LoadCursor(NULL, InGrip(f, x, y) && !f->pinned ? IDC_SIZENWSE : IDC_ARROW));
        return 0;
    }

    case WM_MOUSELEAVE:
        f->tracking = FALSE;
        if (f->hot != -1)
        {
            f->hot = -1;
            Refresh(f);
        }
        return 0;

    case WM_LBUTTONUP:
        if (f->drag)
        {
            WidgetSnap_End();
            ReleaseCapture();
            SaveRect(f);
            Save();
        }
        return 0;

    case WM_CAPTURECHANGED:
        if (f->drag)
            WidgetSnap_End();
        f->drag = 0;
        return 0;

    case WM_RBUTTONUP:
    {
        int x = (short)LOWORD(l), y = (short)HIWORD(l);
        POINT scr = {x, y};
        ClientToScreen(h, &scr);
        int i = HitItem(f, x, y);
        if (i >= 0)
            ItemMenu(f, i, scr);
        else
            FenceMenu(f, scr);
        return 0;
    }

    case WM_MOUSEWHEEL:
        if (!f->rolled)
        {
            int d = GET_WHEEL_DELTA_WPARAM(w);
            f->scroll = ClampI(f->scroll - d * CellH() / 240, 0, MaxScroll(f));
            Refresh(f);
        }
        return 0;

    case WM_DROPFILES:
    {
        HDROP hd = (HDROP)w;
        if (f->portal[0])
            MessageBeep(MB_ICONASTERISK); /* 実際のフォルダーの表示は表示専用 (今は登録しない) */
        else
        {
            UINT cnt = DragQueryFileW(hd, 0xFFFFFFFF, NULL, 0);
            BOOL added = FALSE;
            for (UINT i = 0; i < cnt; i++)
            {
                wchar_t p[MAX_PATH];
                if (DragQueryFileW(hd, i, p, MAX_PATH))
                    added |= AddItem(f, p);
            }
            if (added)
            {
                if (f->rolled) /* 巻き上げ中に落とされたら展開して見せる */
                {
                    f->rolled = FALSE;
                    ApplySize(f);
                }
                Save();
                Refresh(f);
            }
        }
        DragFinish(hd);
        return 0;
    }

    case WM_TIMER:
        if (w == TIMER_Z)
        {
            if (!f->edit) /* 名前変更中は、入力欄が隠れないよう動かさない */
                ZPlace(f);
        }
        else if (w == TIMER_PORTAL && !f->rolled && IsWindowVisible(h))
            ReloadPortal(f, FALSE);
        else if (w == TIMER_HIDE)
        { /* 端に隠す: マウスが見えている部分に乗っている間は表示、離れて少し経つと隠す */
            if (!f->ah || !IsWindowVisible(h))
                return 0;
            DWORD now = GetTickCount();
            POINT c;
            GetCursorPos(&c);
            RECT vis = PlaceFence(f, FALSE);
            BOOL over = PtInRect(&vis, c) && WindowFromPoint(c) == h;
            if (over || f->drag || f->edit || f->menuOpen)
            {
                f->leaveTick = now;
                StartSlide(f, 0.0f);
            }
            else if (now - f->leaveTick > HIDE_DELAY_MS)
                StartSlide(f, 1.0f);
        }
        else if (w == TIMER_SLIDE)
        {
            float d = f->slideTo - f->slide;
            if (fabsf(d) < 0.02f)
            {
                f->slide = f->slideTo;
                KillTimer(h, TIMER_SLIDE);
            }
            else
                f->slide += d * 0.3f;
            if (WantVert(f) != f->vert)
                RenderFence(f); /* 縦書き表示 <-> 通常表示の切り替わり */
            PlaceFence(f, TRUE);
        }
        return 0;

    case WM_VF_ENDEDIT:
        EndRename(f, w != 0);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

static LRESULT CALLBACK HotkeyProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_HOTKEY && w == HOTKEY_NEW)
    {
        Viewfolder_New();
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

/* ------------------------------------------------------------------ */
/* 公開関数                                                               */
/* ------------------------------------------------------------------ */
void Viewfolder_New(void)
{
    if (!g_ready)
        return;
    if (!g_on)
        Viewfolder_SetEnabled(TRUE);
    Fence *f = NewFence();
    if (!f)
    {
        MessageBeep(MB_ICONEXCLAMATION);
        return;
    }
    POINT c;
    GetCursorPos(&c);
    f->x = c.x - f->w / 2;
    f->y = c.y - TitleH() / 2;
    CreateFenceWindow(f);
    if (!f->hwnd)
    {
        g_f[--g_nf] = NULL;
        FreeFence(f);
        return;
    }
    Save();
    StartRename(f); /* 作ったらすぐ名前を付けられる */
}

BOOL Viewfolder_Enabled(void) { return g_on; }

void Viewfolder_SetEnabled(BOOL on)
{
    if (!g_ready) /* Settings_Init() は Viewfolder_Init() より先に走る */
    {
        g_pendingOn = on ? 1 : 0;
        g_on = on ? TRUE : FALSE;
        return;
    }
    g_on = on ? TRUE : FALSE;
    for (int i = 0; i < g_nf; i++)
        if (g_f[i]->hwnd)
        {
            ShowWindow(g_f[i]->hwnd, g_on ? SW_SHOWNOACTIVATE : SW_HIDE);
            if (g_on)
                ZPlace(g_f[i]);
        }
    Save();
}

int Viewfolder_Count(void) { return g_nf; }

int Viewfolder_GetZOrder(int index)
{
    return (index >= 0 && index < g_nf) ? g_f[index]->zOrder : 1;
}

void Viewfolder_SetZOrder(int index, int zOrder)
{
    if (index < 0 || index >= g_nf)
        return;
    Fence *f = g_f[index];
    f->zOrder = ClampI(zOrder, 0, 1);
    Save();
    ZPlace(f);
}

BOOL Viewfolder_GetPinned(int index)
{
    return (index >= 0 && index < g_nf) ? g_f[index]->pinned : FALSE;
}

void Viewfolder_SetPinned(int index, BOOL pinned)
{
    if (index < 0 || index >= g_nf)
        return;
    Fence *f = g_f[index];
    pinned = pinned ? TRUE : FALSE;
    if (f->pinned == pinned)
        return;
    if (pinned && f->drag) /* つかんでいる途中なら、そこで止める */
        ReleaseCapture();
    f->pinned = pinned;
    Save();
    Refresh(f);
}

/* ---- 設定画面から名前を変更する小さなダイアログ ---- */
#define RD_EDIT 101
typedef struct
{
    wchar_t text[64];
    HWND edit;
    HFONT font;
    BOOL ok;
} RenameState;

static LRESULT CALLBACK RenameProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    RenameState *st = (RenameState *)GetWindowLongPtrW(h, GWLP_USERDATA);
    switch (m)
    {
    case WM_CREATE:
    {
        st = (RenameState *)((CREATESTRUCTW *)l)->lpCreateParams;
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)st);
        HINSTANCE hi = GetModuleHandleW(NULL);
        st->font = CreateFontW(-S(14), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                               CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
        HWND lb = CreateWindowExW(0, L"STATIC", L"ビューの名前", WS_CHILD | WS_VISIBLE, S(12), S(12), S(356), S(20), h,
                                  NULL, hi, NULL);
        st->edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", st->text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                   S(12), S(36), S(356), S(26), h, (HMENU)(INT_PTR)RD_EDIT, hi, NULL);
        HWND ok = CreateWindowExW(0, L"BUTTON", L"OK", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, S(196), S(78),
                                  S(80), S(28), h, (HMENU)(INT_PTR)IDOK, hi, NULL);
        HWND ca = CreateWindowExW(0, L"BUTTON", L"キャンセル", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, S(288),
                                  S(78), S(80), S(28), h, (HMENU)(INT_PTR)IDCANCEL, hi, NULL);
        SendMessageW(st->edit, EM_LIMITTEXT, 60, 0);
        SendMessageW(lb, WM_SETFONT, (WPARAM)st->font, TRUE);
        SendMessageW(st->edit, WM_SETFONT, (WPARAM)st->font, TRUE);
        SendMessageW(ok, WM_SETFONT, (WPARAM)st->font, TRUE);
        SendMessageW(ca, WM_SETFONT, (WPARAM)st->font, TRUE);
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(w) == IDOK)
        {
            GetWindowTextW(st->edit, st->text, 64);
            if (st->text[0])
            {
                st->ok = TRUE;
                DestroyWindow(h);
            }
            else
                MessageBoxW(h, L"名前を入力してください。", L"PromDock", MB_OK | MB_ICONINFORMATION);
        }
        else if (LOWORD(w) == IDCANCEL)
            DestroyWindow(h);
        return 0;
    case WM_CLOSE:
        DestroyWindow(h);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

/* 設定画面の一覧から、ビューの名前を変更する。変更したら TRUE */
BOOL Viewfolder_RenameFromSettings(int index, HWND owner)
{
    if (index < 0 || index >= g_nf)
        return FALSE;
    Fence *f = g_f[index];
    if (f->edit)
        EndRename(f, FALSE); /* ビュー上で名前を入力中なら、そちらは閉じる */

    static BOOL reg;
    HINSTANCE hi = GetModuleHandleW(NULL);
    if (!reg)
    {
        WNDCLASSEXW wc;
        memset(&wc, 0, sizeof(wc));
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = RenameProc;
        wc.hInstance = hi;
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wc.lpszClassName = L"PromViewRename";
        RegisterClassExW(&wc);
        reg = TRUE;
    }
    RenameState st;
    memset(&st, 0, sizeof(st));
    wcsncpy(st.text, f->title, 63);

    if (owner && !IsWindow(owner))
        owner = NULL;
    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU, ex = WS_EX_TOPMOST | WS_EX_DLGMODALFRAME;
    RECT rc = {0, 0, S(380), S(120)};
    AdjustWindowRectEx(&rc, style, FALSE, ex);
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    MONITORINFO mi;
    memset(&mi, 0, sizeof(mi));
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(MonitorFromWindow(owner, MONITOR_DEFAULTTOPRIMARY), &mi);
    int x = mi.rcWork.left + ((mi.rcWork.right - mi.rcWork.left) - w) / 2;
    int y = mi.rcWork.top + ((mi.rcWork.bottom - mi.rcWork.top) - h) / 3;

    HWND dlg = CreateWindowExW(ex, L"PromViewRename", L"ビューの名前を変更", style, x, y, w, h, owner, NULL, hi, &st);
    if (!dlg)
        return FALSE;
    if (owner)
        EnableWindow(owner, FALSE);
    ShowWindow(dlg, SW_SHOW);
    SetForegroundWindow(dlg);
    SetFocus(st.edit);
    SendMessageW(st.edit, EM_SETSEL, 0, -1);
    MSG msg;
    while (IsWindow(dlg) && GetMessageW(&msg, NULL, 0, 0) > 0)
        if (!IsDialogMessage(dlg, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    if (owner)
    {
        EnableWindow(owner, TRUE);
        SetForegroundWindow(owner);
    }
    if (st.font)
        DeleteObject(st.font);
    if (!st.ok)
        return FALSE;
    /* ダイアログを開いている間にビューが消えていないか確かめる */
    BOOL alive = FALSE;
    for (int i = 0; i < g_nf; i++)
        if (g_f[i] == f)
            alive = TRUE;
    if (!alive)
        return FALSE;
    wcsncpy(f->title, st.text, 63);
    f->title[63] = 0;
    if (f->hwnd)
        SetWindowTextW(f->hwnd, f->title);
    Refresh(f);
    ZPlace(f);
    Save();
    return TRUE;
}

void Viewfolder_Name(int i, wchar_t *out, int cch)
{
    if (i < 0 || i >= g_nf)
    {
        if (cch > 0)
            out[0] = 0;
        return;
    }
    _snwprintf(out, cch, L"%s", g_f[i]->title);
    if (cch > 0)
        out[cch - 1] = 0;
}

void Viewfolder_Detail(int i, wchar_t *out, int cch)
{
    if (i < 0 || i >= g_nf)
    {
        if (cch > 0)
            out[0] = 0;
        return;
    }
    Fence *f = g_f[i];
    if (f->portal[0])
        _snwprintf(out, cch, L"%s / 実際のフォルダー: %s", kDesignName[ClampI(f->design, 0, N_DESIGNS - 1)], f->portal);
    else
        _snwprintf(out, cch, L"%s / フォルダー: %d 件を登録", kDesignName[ClampI(f->design, 0, N_DESIGNS - 1)], f->n);
    if (cch > 0)
        out[cch - 1] = 0;
}

BOOL Viewfolder_Remove(int i, HWND owner)
{
    if (i < 0 || i >= g_nf)
        return FALSE;
    Fence *f = g_f[i];
    if (f->n > 0 && !f->portal[0])
    {
        if (MessageBoxW(owner, L"このビューを削除しますか?\n(登録したファイル自体は削除されません)", L"PromDock",
                        MB_YESNO | MB_ICONQUESTION) != IDYES)
            return FALSE;
    }
    DeleteFence(f);
    return TRUE;
}

/* 設定画面から作る: カーソルではなく、プライマリ画面の左上から少しずつずらして置く */
BOOL Viewfolder_AddFromSettings(HWND owner, BOOL folder)
{
    if (!g_ready)
        return FALSE;
    wchar_t pick[MAX_PATH] = L"";
    if (folder && !PickFolder(owner, pick))
        return FALSE;
    if (!g_on)
        Viewfolder_SetEnabled(TRUE);
    Fence *f = NewFence();
    if (!f)
    {
        MessageBoxW(owner, L"ビューは最大16個までです。", L"PromDock", MB_OK | MB_ICONINFORMATION);
        return FALSE;
    }
    POINT o = {0, 0};
    MONITORINFO mi;
    memset(&mi, 0, sizeof(mi));
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(MonitorFromPoint(o, MONITOR_DEFAULTTOPRIMARY), &mi);
    f->x = mi.rcWork.left + S(60) + ((g_nf - 1) % 8) * S(30);
    f->y = mi.rcWork.top + S(60) + ((g_nf - 1) % 8) * S(30);
    if (folder)
    {
        const wchar_t *nm = BaseName(pick);
        wcsncpy(f->title, nm[0] ? nm : pick, 63);
        wcscpy(f->portal, pick);
        ReloadPortal(f, TRUE);
    }
    CreateFenceWindow(f);
    if (!f->hwnd)
    {
        g_f[--g_nf] = NULL;
        FreeFence(f);
        return FALSE;
    }
    Save();
    return TRUE;
}

int Viewfolder_GetOpacity(void) { return g_opacity; }

void Viewfolder_SetOpacity(int pct)
{
    g_opacity = ClampI(pct, 30, 100);
    for (int i = 0; i < g_nf; i++)
        Restyle(g_f[i]);
    Save();
}

int Viewfolder_GetDesign(void) { return g_design; }
int Viewfolder_DesignCount(void) { return N_DESIGNS; }
const wchar_t *Viewfolder_DesignName(int i) { return kDesignName[ClampI(i, 0, N_DESIGNS - 1)]; }

/* 全ビューのデザインをまとめて変える (新しいビューの標準デザインにもなる) */
void Viewfolder_SetDesign(int d)
{
    g_design = ClampI(d, 0, N_DESIGNS - 1);
    for (int i = 0; i < g_nf; i++)
    {
        g_f[i]->design = g_design;
        Restyle(g_f[i]);
    }
    Save();
}

static void LoadAll(void)
{
    g_on = GetPrivateProfileIntW(L"ViewFolder", L"enabled", 1, g_ini) != 0;
    g_opacity = ClampI((int)GetPrivateProfileIntW(L"ViewFolder", L"opacity", DEF_OPACITY, g_ini), 30, 100);
    g_design = ClampI((int)GetPrivateProfileIntW(L"ViewFolder", L"design", 0, g_ini), 0, N_DESIGNS - 1);
    int n = ClampI((int)GetPrivateProfileIntW(L"ViewFolder", L"count", 0, g_ini), 0, MAX_FENCES);
    for (int i = 0; i < n; i++)
    {
        wchar_t sec[24];
        _snwprintf(sec, 24, L"Fence%d", i);
        Fence *f = NewFence();
        if (!f)
            break;
        GetPrivateProfileStringW(sec, L"title", DEF_TITLE, f->title, 64, g_ini);
        f->x = (int)GetPrivateProfileIntW(sec, L"x", POS_AUTO, g_ini);
        f->y = (int)GetPrivateProfileIntW(sec, L"y", POS_AUTO, g_ini);
        f->w = ClampI((int)GetPrivateProfileIntW(sec, L"w", S(340), g_ini), MinW(), 4000);
        f->h = ClampI((int)GetPrivateProfileIntW(sec, L"h", S(260), g_ini), MinH(), 4000);
        f->rolled = GetPrivateProfileIntW(sec, L"rolled", 0, g_ini) != 0;
        f->design = ClampI((int)GetPrivateProfileIntW(sec, L"design", g_design, g_ini), 0, N_DESIGNS - 1);
        f->ah = GetPrivateProfileIntW(sec, L"autohide", 0, g_ini) != 0;
        f->pinned = GetPrivateProfileIntW(sec, L"pinned", 0, g_ini) != 0;
        f->zOrder = ClampI((int)GetPrivateProfileIntW(sec, L"z_order", 1, g_ini), 0, 1);
        GetPrivateProfileStringW(sec, L"portal", L"", f->portal, MAX_PATH, g_ini);
        if (f->x == POS_AUTO || f->y == POS_AUTO)
        {
            POINT o = {0, 0};
            MONITORINFO mi;
            memset(&mi, 0, sizeof(mi));
            mi.cbSize = sizeof(mi);
            GetMonitorInfoW(MonitorFromPoint(o, MONITOR_DEFAULTTOPRIMARY), &mi);
            f->x = mi.rcWork.left + S(60) + i * S(30);
            f->y = mi.rcWork.top + S(60) + i * S(30);
        }
        if (f->portal[0])
            ReloadPortal(f, TRUE);
        else
        {
            int cnt = ClampI((int)GetPrivateProfileIntW(sec, L"count", 0, g_ini), 0, MAX_ITEMS);
            for (int j = 0; j < cnt; j++)
            {
                wchar_t key[16], p[MAX_PATH];
                _snwprintf(key, 16, L"i%d", j);
                GetPrivateProfileStringW(sec, key, L"", p, MAX_PATH, g_ini);
                AddItem(f, p);
            }
        }
    }
}

void Viewfolder_Init(HINSTANCE hInst)
{
    g_hInst = hInst;
    HDC scr = GetDC(NULL);
    g_dpi = GetDeviceCaps(scr, LOGPIXELSX) / 96.0f;
    ReleaseDC(NULL, scr);

    GetModuleFileNameW(NULL, g_ini, MAX_PATH);
    wchar_t *slash = wcsrchr(g_ini, L'\\');
    if (slash)
        wcscpy(slash + 1, L"viewfolder.ini");
    else
        wcscpy(g_ini, L"viewfolder.ini");
    EnsureUnicodeIni();
    MakeFonts();

    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = FenceProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = L"PromViewFolderWnd";
    RegisterClassExW(&wc);

    WNDCLASSEXW hc;
    memset(&hc, 0, sizeof(hc));
    hc.cbSize = sizeof(hc);
    hc.lpfnWndProc = HotkeyProc;
    hc.hInstance = hInst;
    hc.lpszClassName = L"PromViewFolderHK";
    RegisterClassExW(&hc);
    g_hk = CreateWindowExW(0, L"PromViewFolderHK", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, NULL, hInst, NULL);
    if (g_hk)
        RegisterHotKey(g_hk, HOTKEY_NEW, MOD_CONTROL | MOD_ALT, 'V'); /* 失敗 (他のアプリが使用中) でも動作は続ける */

    LoadAll();
    if (g_pendingOn >= 0)
        g_on = g_pendingOn != 0;
    g_ready = TRUE;
    for (int i = 0; i < g_nf; i++)
        CreateFenceWindow(g_f[i]);
}

void Viewfolder_Shutdown(void)
{
    g_closing = TRUE; /* 設定画面は先に閉じられているので、更新通知は送らない */
    if (g_ready)
        Save();
    g_ready = FALSE;
    if (g_hk)
    {
        UnregisterHotKey(g_hk, HOTKEY_NEW);
        DestroyWindow(g_hk);
        g_hk = NULL;
    }
    while (g_nf > 0)
    {
        Fence *f = g_f[--g_nf];
        g_f[g_nf] = NULL;
        FreeFence(f);
    }
    ScratchFree();
    if (g_font)
        DeleteObject(g_font);
    if (g_fontB)
        DeleteObject(g_fontB);
    g_font = g_fontB = NULL;
}