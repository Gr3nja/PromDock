
#define _CRT_SECURE_NO_WARNINGS
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include <windows.h>
#include <windowsx.h>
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
#endif

/* setting.c */
void Settings_RefreshMemo(void);
void Settings_OpenPage(int page); /* 9: メモのページ */

/* このファイルが公開する関数 */
void Memo_Init(HINSTANCE hInst);
void Memo_Shutdown(void);
BOOL Memo_Enabled(void);
void Memo_SetEnabled(BOOL on);
int Memo_GetDesign(void);
void Memo_SetDesign(int d);
int Memo_DesignCount(void);
const wchar_t *Memo_DesignName(int i);
int Memo_GetColor(void);
void Memo_SetColor(int c);
int Memo_ColorCount(void);
const wchar_t *Memo_ColorName(int i);
int Memo_GetFontSize(void);
void Memo_SetFontSize(int pct);
int Memo_GetOpacity(void);
void Memo_SetOpacity(int pct);
BOOL Memo_Movable(void);
void Memo_SetMovable(BOOL on);
void Memo_ResetPosition(void);
void Memo_Edit(void);
int Memo_Length(void);

static const wchar_t *const MM_FONTS[] = {L"Hiragino Maru Gothic ProN", L"ヒラギノ丸ゴシック ProN", L"Kosugi Maru",
                                          L"M PLUS Rounded 1c", L"Yu Gothic UI", L"Meiryo UI", L"Segoe UI"};

#define TIMER_Z 1     /* 最奥の位置を保つための見張り */
#define TIMER_SAVE 1  /* (書き込み用ウィンドウ) 入力が止まったら保存 */
#define TIMER_WATCH 2 /* (書き込み用ウィンドウ) 前面に来なかったときの後始末 */
#define TIMER_RESIZE 3
#define WM_EDIT_DONE (WM_APP + 1)
#define POS_AUTO 0x7fffffff
#define N_COLORS 5
#define MEMO_MAX_CHARS 200000
#define MEMO_MAX_FILE (2 * 1024 * 1024)
#define W_DEF 280 /* 大きさ (96DPI 基準の論理ピクセル) */
#define H_DEF 220
#define W_MIN 140
#define H_MIN 90
#define W_MAX 1600
#define H_MAX 1400
#define GRIP 22 /* 右下の「大きさを変える」つかみ部分 (論理ピクセル) */
#define MENU_EDIT 1
#define MENU_MOVABLE 2
#define MENU_CLEAR 3
#define MENU_HIDE 4
#define MENU_SETTINGS 5
#define MENU_COLOR 100  /* 100+番号: 色 */
#define MENU_FONT 120   /* 120+番号: 文字の大きさ */
#define MENU_DESIGN 140 /* 140+番号: デザイン */

typedef struct
{
    uint8_t r, g, b;    /* 背景 */
    uint8_t tr, tg, tb; /* 文字 */
} MemoColor;

static const MemoColor kCol[N_COLORS] = {
    {28, 28, 32, 242, 243, 245},  /* ダーク (他のウィジェットと同じチャコール) */
    {255, 236, 150, 58, 48, 20},  /* イエロー */
    {255, 208, 218, 70, 36, 46},  /* ピンク */
    {200, 224, 255, 26, 46, 80},  /* ブルー */
    {204, 238, 206, 28, 62, 36}}; /* グリーン */
static const wchar_t *const kColName[N_COLORS] = {L"ダーク", L"イエロー", L"ピンク", L"ブルー", L"グリーン"};
static const int kFontPct[] = {70, 85, 100, 120, 150, 200};
#define N_FONTPCT ((int)(sizeof(kFontPct) / sizeof(kFontPct[0])))

/* デザイン: 0 は従来の付箋 (kCol の色)。1〜3 はドック (promdock.c の g_themes) の同名デザインと同じ値。
 * 塗りは f0→f1、枠線は b0→b1 のグラデーション (alongU: 左→右 / そうでなければ 下→上)。
 * margin は、窓の内側に取るグローの余白 (96DPI 基準px)。グローがある分、カードは窓より少し小さく描かれる。 */
#define N_DESIGNS 4
typedef struct
{
    float r, g, b, a;
} MCol;
typedef struct
{
    float rad;          /* 角丸 */
    MCol f0, f1;        /* 塗り */
    BOOL alongU;        /* 塗りと枠線のグラデーションの向き */
    MCol b0, b1;        /* 枠線 */
    float bw;           /* 枠線の太さ */
    float shine, rim;   /* 上側の光沢 / 上の縁のハイライト */
    MCol sh;            /* グロー(影)の色 */
    float margin;       /* グローの余白 */
    MCol txt, acc;      /* 文字色 / スクロールバーなどの差し色 */
    uint8_t er, eg, eb; /* 書き込み中の入力欄の背景 (不透明な単色) */
} MemoTheme;

static const wchar_t *const kDesName[N_DESIGNS] = {L"標準", L"ネオン", L"オーロラ", L"ノワール"};
static const MemoTheme kTh[N_DESIGNS - 1] = {
    /* ネオン: 濃い紺 + マゼンタ→シアンの発光する枠線 */
    {16.0f, {12, 10, 26, 0.86f}, {12, 10, 26, 0.86f}, TRUE, {255, 64, 200, 1.0f}, {64, 220, 255, 1.0f}, 1.6f, 0.05f, 0.0f, {150, 90, 255, 0.50f}, 8.0f, {220, 245, 255, 1.0f}, {90, 245, 255, 1.0f}, 14, 12, 28},
    /* オーロラ: 紫→ピンクのグラデーション + 光沢 */
    {20.0f, {110, 90, 255, 0.62f}, {255, 110, 180, 0.62f}, TRUE, {255, 255, 255, 0.40f}, {255, 255, 255, 0.40f}, 1.0f, 0.18f, 0.25f, {90, 50, 180, 0.42f}, 8.0f, {255, 255, 255, 1.0f}, {255, 255, 255, 1.0f}, 76, 52, 150},
    /* ノワール: 黒 + シャンパンゴールドの細い縁。ほぼ直角に近い角丸 */
    {6.0f, {6, 6, 7, 0.95f}, {14, 14, 15, 0.95f}, FALSE, {196, 164, 104, 0.35f}, {222, 190, 130, 0.85f}, 1.0f, 0.0f, 0.0f, {0, 0, 0, 0.60f}, 6.0f, {240, 230, 210, 1.0f}, {222, 190, 130, 1.0f}, 10, 10, 11}};

/* ------------------------------------------------------------------ */
/* 状態                                                                  */
/* ------------------------------------------------------------------ */
static HINSTANCE g_hInst;
static BOOL g_ready, g_loaded;
static BOOL g_on, g_movable = TRUE;
static int g_col = 1, g_des = 0, g_font = 100, g_opa = 90, g_x = POS_AUTO, g_y = POS_AUTO, g_wl = W_DEF, g_hl = H_DEF,
           g_zOrder = 1;
static wchar_t g_ini[MAX_PATH], g_txt[MAX_PATH];
static float g_dpi = 1.0f;

static wchar_t *g_text; /* メモの本文 (改行は CR+LF)。Load 後は NULL にならない */
static int g_len;

static HWND g_hwnd;
static HDC g_dc;
static HBITMAP g_dib, g_old;
static uint32_t *g_bits;
static uint32_t *g_bgBits;
static int g_W, g_H;
static BOOL g_placing, g_bgValid;
static HFONT g_fBody;
static int g_fontPx, g_lineH = 16;
static const wchar_t *g_face;
static int g_scroll; /* 表示のスクロール量 (デバイスpx) */

/* 大きさ変更のドラッグ */
static BOOL g_sizing;
static POINT g_sizeP0;
static int g_sizeW0, g_sizeH0;
static int g_pendingW, g_pendingH;
static BOOL g_resizePending;

/* 書き込み用ウィンドウ */
static HWND g_editWnd, g_edit;
static HFONT g_fEdit;
static HBRUSH g_brEdit;
static WNDPROC g_editOldProc;
static BOOL g_editActive, g_editClosing, g_editInit;

static int ClampI(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static float Clamp01(float x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }

/* ------------------------------------------------------------------ */
/* 本文の保存 / 読み込み (memo.txt: UTF-8)                                */
/* ------------------------------------------------------------------ */
static void TextReplace(wchar_t *s, int n)
{ /* s は malloc したもの。所有権を受け取る */
    free(g_text);
    g_text = s;
    g_len = n;
}

static void TextSetEmpty(void)
{
    wchar_t *e = (wchar_t *)calloc(1, sizeof(wchar_t));
    TextReplace(e, 0);
}

/* 大きすぎて全部は読み込めない memo.txt は、あとで書き換えても元の内容が失われないよう、コピーを残す */
static void BackupText(void)
{
    wchar_t bak[MAX_PATH + 8];
    _snwprintf(bak, MAX_PATH + 8, L"%s.bak", g_txt);
    bak[MAX_PATH + 7] = 0;
    CopyFileW(g_txt, bak, FALSE);
}

static void LoadText(void)
{
    TextSetEmpty();
    HANDLE h = CreateFileW(g_txt, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return;
    LARGE_INTEGER sz;
    if (!GetFileSizeEx(h, &sz) || sz.QuadPart <= 0 || sz.QuadPart > MEMO_MAX_FILE)
    {
        CloseHandle(h);
        if (sz.QuadPart > MEMO_MAX_FILE)
            BackupText();
        return;
    }
    BYTE *buf = (BYTE *)malloc((size_t)sz.QuadPart);
    DWORD got = 0;
    BOOL ok = buf && ReadFile(h, buf, (DWORD)sz.QuadPart, &got, NULL);
    CloseHandle(h);
    if (!ok || got == 0)
    {
        free(buf);
        return;
    }
    const BYTE *p = buf;
    int n = (int)got;
    if (n >= 3 && p[0] == 0xEF && p[1] == 0xBB && p[2] == 0xBF) /* BOM */
    {
        p += 3;
        n -= 3;
    }
    int wl = n > 0 ? MultiByteToWideChar(CP_UTF8, 0, (LPCSTR)p, n, NULL, 0) : 0;
    wchar_t *w = wl > 0 ? (wchar_t *)malloc((size_t)wl * sizeof(wchar_t)) : NULL;
    if (w && MultiByteToWideChar(CP_UTF8, 0, (LPCSTR)p, n, w, wl) == wl)
    {
        /* 改行を CR+LF にそろえる (外のエディタで編集されて LF だけになっていても読めるように) */
        wchar_t *o = (wchar_t *)malloc(((size_t)wl * 2 + 1) * sizeof(wchar_t));
        if (o)
        {
            int k = 0, i = 0;
            for (; i < wl && k < MEMO_MAX_CHARS - 1; i++)
            {
                wchar_t c = w[i];
                if (c == L'\r' || c == L'\n')
                {
                    if (c == L'\r' && i + 1 < wl && w[i + 1] == L'\n')
                        i++;
                    o[k++] = L'\r';
                    o[k++] = L'\n';
                }
                else if (c != 0)
                    o[k++] = c;
            }
            o[k] = 0;
            if (i < wl) /* 上限を超えた分は読み込まれない */
                BackupText();
            TextReplace(o, k);
        }
    }
    free(w);
    free(buf);
}

/* 一時ファイルに書いてから置き換える (書き込み中に落ちても、元のメモを壊さない) */
static BOOL SaveText(void)
{
    int n = g_len > 0 ? WideCharToMultiByte(CP_UTF8, 0, g_text, g_len, NULL, 0, NULL, NULL) : 0;
    BYTE *buf = (BYTE *)malloc((size_t)n + 3);
    if (!buf)
        return FALSE;
    buf[0] = 0xEF;
    buf[1] = 0xBB;
    buf[2] = 0xBF;
    if (n > 0 && WideCharToMultiByte(CP_UTF8, 0, g_text, g_len, (LPSTR)buf + 3, n, NULL, NULL) != n)
    {
        free(buf);
        return FALSE;
    }
    wchar_t tmp[MAX_PATH + 8];
    _snwprintf(tmp, MAX_PATH + 8, L"%s.tmp", g_txt);
    tmp[MAX_PATH + 7] = 0;
    HANDLE h = CreateFileW(tmp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE)
    {
        free(buf);
        return FALSE;
    }
    DWORD wr = 0;
    BOOL ok = WriteFile(h, buf, (DWORD)(n + 3), &wr, NULL) && wr == (DWORD)(n + 3);
    CloseHandle(h);
    free(buf);
    if (ok)
        ok = MoveFileExW(tmp, g_txt, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    if (!ok)
        DeleteFileW(tmp);
    return ok;
}

/* ------------------------------------------------------------------ */
/* 設定の保存 / 読み込み (memo.ini)                                       */
/* ------------------------------------------------------------------ */
static void SaveMemo(void)
{
    wchar_t v[32];
#define PUT(key, val)                                       \
    do                                                      \
    {                                                       \
        _snwprintf(v, 32, L"%d", (int)(val));               \
        WritePrivateProfileStringW(L"Memo", key, v, g_ini); \
    } while (0)
    PUT(L"enabled", g_on);
    PUT(L"design", g_des);
    PUT(L"color", g_col);
    PUT(L"font", g_font);
    PUT(L"opacity", g_opa);
    PUT(L"movable", g_movable);
    PUT(L"z_order", g_zOrder);
    PUT(L"x", g_x);
    PUT(L"y", g_y);
    PUT(L"w", g_wl);
    PUT(L"h", g_hl);
#undef PUT
}

static void EnsureLoaded(void)
{
    if (g_loaded)
        return;
    g_loaded = TRUE;
    wchar_t dir[MAX_PATH];
    GetModuleFileNameW(NULL, dir, MAX_PATH);
    wchar_t *slash = wcsrchr(dir, L'\\');
    if (slash)
        slash[1] = 0;
    else
        dir[0] = 0;
    _snwprintf(g_ini, MAX_PATH, L"%smemo.ini", dir);
    g_ini[MAX_PATH - 1] = 0;
    _snwprintf(g_txt, MAX_PATH, L"%smemo.txt", dir);
    g_txt[MAX_PATH - 1] = 0;

    g_on = GetPrivateProfileIntW(L"Memo", L"enabled", 0, g_ini) != 0;
    g_des = ClampI((int)GetPrivateProfileIntW(L"Memo", L"design", 0, g_ini), 0, N_DESIGNS - 1);
    g_col = ClampI((int)GetPrivateProfileIntW(L"Memo", L"color", 1, g_ini), 0, N_COLORS - 1);
    g_font = ClampI((int)GetPrivateProfileIntW(L"Memo", L"font", 100, g_ini), 60, 200);
    g_opa = ClampI((int)GetPrivateProfileIntW(L"Memo", L"opacity", 90, g_ini), 30, 100);
    g_movable = GetPrivateProfileIntW(L"Memo", L"movable", 1, g_ini) != 0;
    g_zOrder = ClampI((int)GetPrivateProfileIntW(L"Memo", L"z_order", 1, g_ini), 0, 1);
    g_x = (int)GetPrivateProfileIntW(L"Memo", L"x", POS_AUTO, g_ini);
    g_y = (int)GetPrivateProfileIntW(L"Memo", L"y", POS_AUTO, g_ini);
    g_wl = ClampI((int)GetPrivateProfileIntW(L"Memo", L"w", W_DEF, g_ini), W_MIN, W_MAX);
    g_hl = ClampI((int)GetPrivateProfileIntW(L"Memo", L"h", H_DEF, g_ini), H_MIN, H_MAX);
    LoadText();
}

/* ------------------------------------------------------------------ */
/* フォント                                                              */
/* ------------------------------------------------------------------ */
static int CALLBACK FontFoundProc(const LOGFONTW *lf, const TEXTMETRICW *tm, DWORD type, LPARAM lp)
{
    (void)lf;
    (void)tm;
    (void)type;
    *(BOOL *)lp = TRUE;
    return 0;
}

static const wchar_t *PickFontName(void)
{
    if (g_face)
        return g_face;
    HDC dc = GetDC(NULL);
    const wchar_t *found = L"Segoe UI";
    for (int i = 0; i < (int)(sizeof(MM_FONTS) / sizeof(MM_FONTS[0])); i++)
    {
        LOGFONTW lf;
        memset(&lf, 0, sizeof(lf));
        lf.lfCharSet = DEFAULT_CHARSET;
        wcsncpy(lf.lfFaceName, MM_FONTS[i], LF_FACESIZE - 1);
        BOOL ok = FALSE;
        EnumFontFamiliesExW(dc, &lf, (FONTENUMPROCW)FontFoundProc, (LPARAM)&ok, 0);
        if (ok)
        {
            found = MM_FONTS[i];
            break;
        }
    }
    ReleaseDC(NULL, dc);
    g_face = found;
    return g_face;
}

static HFONT MkFont(int px, int weight, const wchar_t *name)
{
    return CreateFontW(-px, 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, name);
}

static void FreeFont(void)
{
    if (g_fBody)
        DeleteObject(g_fBody);
    g_fBody = NULL;
}

static void RebuildFont(void)
{
    FreeFont();
    g_fontPx = (int)(14.0f * g_font / 100.0f * g_dpi + 0.5f);
    if (g_fontPx < 8)
        g_fontPx = 8;
    g_fBody = MkFont(g_fontPx, FW_NORMAL, PickFontName());
}

/* ------------------------------------------------------------------ */
/* 描画プリミティブ (sysmon.c と同じ premultiplied BGRA)                    */
/* ------------------------------------------------------------------ */
static void BlendPx(int x, int y, float r, float g, float bl, float a)
{
    if (x < 0 || y < 0 || x >= g_W || y >= g_H || a <= 0)
        return;
    uint32_t *dp = &g_bits[y * g_W + x];
    uint32_t d = *dp;
    float inv = 1.0f - a;
    float oa = a * 255 + ((d >> 24) & 255) * inv;
    float orr = r * a + ((d >> 16) & 255) * inv;
    float og = g * a + ((d >> 8) & 255) * inv;
    float ob = bl * a + (d & 255) * inv;
    if (oa > 255)
        oa = 255;
    if (orr > 255)
        orr = 255;
    if (og > 255)
        og = 255;
    if (ob > 255)
        ob = 255;
    *dp = ((uint32_t)oa << 24) | ((uint32_t)orr << 16) | ((uint32_t)og << 8) | (uint32_t)ob;
}

static float RRectDist(float px, float py, float L, float T, float R, float B, float rad)
{
    float cx = (L + R) * 0.5f, cy = (T + B) * 0.5f, hw = (R - L) * 0.5f, hh = (B - T) * 0.5f;
    float qx = fabsf(px - cx) - hw + rad, qy = fabsf(py - cy) - hh + rad;
    float ox = fmaxf(qx, 0), oy = fmaxf(qy, 0);
    return sqrtf(ox * ox + oy * oy) + fminf(fmaxf(qx, qy), 0) - rad;
}

static void FillRRect(float L, float T, float R, float B, float rad, float r, float g, float bl, float a)
{
    if (R <= L || B <= T)
        return;
    int x0 = ClampI((int)L - 1, 0, g_W), x1 = ClampI((int)R + 2, 0, g_W);
    int y0 = ClampI((int)T - 1, 0, g_H), y1 = ClampI((int)B + 2, 0, g_H);
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++)
        {
            float cov = Clamp01(0.5f - RRectDist(x + 0.5f, y + 0.5f, L, T, R, B, rad));
            if (cov > 0)
                BlendPx(x, y, r, g, bl, a * cov);
        }
}

/* 背景: 枠線なしの単色半透明。角の丸みの内側は計算を省いて速く塗る */
static void DrawBg(float rad, float alpha)
{
    const MemoColor *c = &kCol[g_col];
    for (int y = 0; y < g_H; y++)
        for (int x = 0; x < g_W; x++)
        {
            float cov = 1.0f;
            if ((x < rad || x >= g_W - rad) && (y < rad || y >= g_H - rad))
                cov = Clamp01(0.5f - RRectDist(x + 0.5f, y + 0.5f, 0, 0, (float)g_W, (float)g_H, rad));
            if (cov > 0)
                BlendPx(x, y, c->r, c->g, c->b, alpha * cov);
        }
}

static const MemoTheme *Theme(void) { return g_des > 0 ? &kTh[g_des - 1] : NULL; }

/* グローの余白 (デバイスpx)。標準は 0 */
static int GlowMargin(void)
{
    const MemoTheme *t = Theme();
    return t ? (int)(t->margin * g_dpi + 0.5f) : 0;
}

/* カードの角丸 (デバイスpx)。小さい窓でも破綻しないよう、短い辺の半分までに収める */
static float CardRad(void)
{
    const MemoTheme *t = Theme();
    float r = (t ? t->rad : 14.0f) * g_dpi;
    float m = fminf((float)(g_W - 2 * GlowMargin()), (float)(g_H - 2 * GlowMargin())) * 0.5f;
    return r > m ? (m > 1.0f ? m : 1.0f) : r;
}

static void TextColor(float *r, float *g, float *b)
{
    const MemoTheme *t = Theme();
    if (t)
    {
        *r = t->txt.r;
        *g = t->txt.g;
        *b = t->txt.b;
    }
    else
    {
        *r = kCol[g_col].tr;
        *g = kCol[g_col].tg;
        *b = kCol[g_col].tb;
    }
}

static void AccentColor(float *r, float *g, float *b)
{
    const MemoTheme *t = Theme();
    if (t)
    {
        *r = t->acc.r;
        *g = t->acc.g;
        *b = t->acc.b;
    }
    else
        TextColor(r, g, b);
}

/* 書き込み中の入力欄の色 (背景 / 文字) */
static void EditColors(COLORREF *bg, COLORREF *tx)
{
    const MemoTheme *t = Theme();
    float tr, tg, tb;
    TextColor(&tr, &tg, &tb);
    *tx = RGB((int)tr, (int)tg, (int)tb);
    if (t)
        *bg = RGB(t->er, t->eg, t->eb);
    else
        *bg = RGB(kCol[g_col].r, kCol[g_col].g, kCol[g_col].b);
}

static float Lerpf(float a, float b, float t) { return a + (b - a) * t; }

#define OVER(cr, cg, cb, ca)      \
    do                            \
    {                             \
        float _a = (ca);          \
        float _i = 1.0f - _a;     \
        pr = (cr) * _a + pr * _i; \
        pg = (cg) * _a + pg * _i; \
        pb = (cb) * _a + pb * _i; \
        pa = _a + pa * _i;        \
    } while (0)

/* ネオン / オーロラ / ノワールの背景。ドックの DrawPanel と同じ要領で、
 * グロー + グラデーション塗り + 光沢 + 縁ハイライト + 枠線 を1パスで描く */
static void DrawTheme(const MemoTheme *t)
{
    int gm = GlowMargin();
    float L = (float)gm, T = (float)gm, R = (float)(g_W - gm), B = (float)(g_H - gm);
    float rad = CardRad(), d = g_dpi;
    float blur = (float)gm; /* グローは余白いっぱいまで広げる */
    float cx = (L + R) * 0.5f, cy = (T + B) * 0.5f, hw = (R - L) * 0.5f, hh = (B - T) * 0.5f;
    float bw = t->bw * d;
    float lu = fmaxf(R - L, 1.0f), lv = fmaxf(B - T, 1.0f);
    float aMul = g_opa / 90.0f; /* 初期値 90% でデザインどおりの濃さ */
    float fa0 = fminf(t->f0.a * aMul, 1.0f), fa1 = fminf(t->f1.a * aMul, 1.0f);

    for (int y = 0; y < g_H; y++)
        for (int x = 0; x < g_W; x++)
        {
            float px = x + 0.5f - cx, py = y + 0.5f - cy;
            float qx = fabsf(px) - hw + rad, qy = fabsf(py) - hh + rad;
            float ox = fmaxf(qx, 0.0f), oy = fmaxf(qy, 0.0f);
            float dist = sqrtf(ox * ox + oy * oy) + fminf(fmaxf(qx, qy), 0.0f) - rad; /* 角丸矩形SDF */
            if (dist > blur + 1.0f)
                continue;

            float pr = 0.0f, pg = 0.0f, pb = 0.0f, pa = 0.0f;
            if (blur > 0.0f && t->sh.a > 0.0f)
            { /* グロー: カードの外側だけ */
                float cov = Clamp01(dist + 0.5f);
                float k = Clamp01(1.0f - fmaxf(dist, 0.0f) / blur);
                OVER(t->sh.r, t->sh.g, t->sh.b, t->sh.a * k * k * cov);
            }

            float outer = Clamp01(0.5f - dist);
            if (outer > 0.0f)
            {
                float tu = Clamp01((x + 0.5f - L) / lu);
                float tv = 1.0f - Clamp01((y + 0.5f - T) / lv); /* 0:下 1:上 (ドックを下に置いたときと同じ向き) */
                float g = t->alongU ? tu : tv;

                OVER(Lerpf(t->f0.r, t->f1.r, g), Lerpf(t->f0.g, t->f1.g, g), Lerpf(t->f0.b, t->f1.b, g),
                     Lerpf(fa0, fa1, g) * outer);
                if (t->shine > 0.0f) /* 上側の半分に光沢 */
                {
                    float sa = t->shine * Clamp01((tv - 0.35f) / 0.65f);
                    OVER(255.0f, 255.0f, 255.0f, sa * outer);
                }
                if (t->rim > 0.0f) /* 上の縁のすぐ内側に細いハイライト */
                {
                    float rc = Clamp01(0.5f * d + 0.5f - fabsf(dist + bw + 0.5f * d));
                    float w = Clamp01((tv - 0.55f) / 0.45f);
                    OVER(255.0f, 255.0f, 255.0f, t->rim * rc * w * outer);
                }
                if (bw > 0.0f)
                {
                    float bc = Clamp01(0.5f - dist) - Clamp01(0.5f - (dist + bw));
                    if (bc > 0.0f)
                        OVER(Lerpf(t->b0.r, t->b1.r, g), Lerpf(t->b0.g, t->b1.g, g), Lerpf(t->b0.b, t->b1.b, g),
                             Lerpf(t->b0.a, t->b1.a, g) * bc);
                }
            }

            if (pa <= 0.0f)
                continue;
            uint32_t *dp = &g_bits[y * g_W + x];
            uint32_t dv = *dp;
            float inv = 1.0f - pa;
            float oa = pa * 255.0f + ((dv >> 24) & 255) * inv;
            float orr = pr + ((dv >> 16) & 255) * inv;
            float og = pg + ((dv >> 8) & 255) * inv;
            float ob = pb + (dv & 255) * inv;
            if (oa > 255.0f)
                oa = 255.0f;
            if (orr > oa)
                orr = oa; /* premultiplied を超えないように */
            if (og > oa)
                og = oa;
            if (ob > oa)
                ob = oa;
            *dp = ((uint32_t)(oa + 0.5f) << 24) | ((uint32_t)(orr + 0.5f) << 16) | ((uint32_t)(og + 0.5f) << 8) |
                  (uint32_t)(ob + 0.5f);
        }
}
#undef OVER

static void HitFill(void)
{
    for (int i = 0; i < g_W * g_H; i++)
        g_bits[i] = 0x01000000u; /* 完全に透明な所はクリックが通り抜けるので、ほぼ透明で塗る */
}

/* ------------------------------------------------------------------ */
/* 本文の描画: GDI で白文字をマスクに描いて合成 (他のウィジェットと同じ方式)       */
/* 折り返しは DT_EDITCONTROL で、書き込み中の入力欄とそろえる                    */
/* ------------------------------------------------------------------ */
static void DrawMemoText(int x0, int y0, int cw, int ch)
{
    float tr, tg, tb, ar, ag, ab;
    TextColor(&tr, &tg, &tb);
    AccentColor(&ar, &ag, &ab);
    BOOL empty = (g_len == 0 || !g_text);
    const wchar_t *s = empty ? L"ダブルクリックしてメモを書く" : g_text;
    int n = empty ? (int)wcslen(s) : g_len;
    const UINT fmt = DT_WORDBREAK | DT_NOPREFIX | DT_EDITCONTROL | DT_EXPANDTABS;

    HDC dc = CreateCompatibleDC(NULL);
    if (!dc)
        return;
    HFONT of = (HFONT)SelectObject(dc, g_fBody);
    TEXTMETRICW tm;
    memset(&tm, 0, sizeof(tm));
    GetTextMetricsW(dc, &tm);
    g_lineH = tm.tmHeight > 0 ? tm.tmHeight : 16;

    RECT rc = {0, 0, cw, 0};
    DrawTextW(dc, s, n, &rc, fmt | DT_CALCRECT);
    int th = rc.bottom;
    int maxScroll = th > ch ? th - ch : 0;
    g_scroll = ClampI(g_scroll, 0, maxScroll);

    BITMAPINFO bi;
    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = cw;
    bi.bmiHeader.biHeight = -ch;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void *bits = NULL;
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (bm && bits)
    {
        HBITMAP ob = (HBITMAP)SelectObject(dc, bm);
        memset(bits, 0, (size_t)cw * ch * 4);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        RECT dr = {0, -g_scroll, cw, -g_scroll + th + g_lineH};
        DrawTextW(dc, s, n, &dr, fmt);
        GdiFlush();
        float aT = empty ? 0.45f : 1.0f; /* 空のときの案内は薄く */
        const uint32_t *src = (const uint32_t *)bits;
        for (int yy = 0; yy < ch; yy++)
            for (int xx = 0; xx < cw; xx++)
            {
                uint8_t v = (uint8_t)((src[yy * cw + xx] >> 8) & 255);
                if (v)
                    BlendPx(x0 + xx, y0 + yy, tr, tg, tb, v / 255.0f * aT);
            }
        SelectObject(dc, ob);
    }
    if (bm)
        DeleteObject(bm);
    SelectObject(dc, of);
    DeleteDC(dc);

    if (maxScroll > 0)
    { /* 右端の細いスクロールバー */
        float trY = (float)y0, trH = (float)ch;
        float thH = fmaxf(24.0f * g_dpi, trH * (float)ch / (float)th);
        thH = fminf(thH, trH);
        float ty = trY + (trH - thH) * ((float)g_scroll / (float)maxScroll);
        float bx = g_W - GlowMargin() - 7.0f * g_dpi;
        FillRRect(bx, ty, bx + 3.0f * g_dpi, ty + thH, 1.5f * g_dpi, ar, ag, ab, 0.45f);
    }
}

/* 右下の「大きさを変える」しるし (点を三角形に並べる) */
static void DrawGrip(void)
{
    float ar, ag, ab;
    AccentColor(&ar, &ag, &ab);
    float d = 2.2f * g_dpi, step = 5.0f * g_dpi;
    float gx = g_W - GlowMargin() - 10.0f * g_dpi, gy = g_H - GlowMargin() - 10.0f * g_dpi;
    for (int j = 0; j < 3; j++)
        for (int i = 0; i + j < 3; i++)
        {
            float cx = gx - i * step, cy = gy - j * step;
            FillRRect(cx - d * 0.5f, cy - d * 0.5f, cx + d * 0.5f, cy + d * 0.5f, d * 0.5f, ar, ag, ab, 0.40f);
        }
}

static void MemoRender(void)
{
    if (g_hwnd) /* 発光の余白は見た目の外側: 他のウィジェットからそろえるときの基準にする */
        WidgetSnap_SetInset(g_hwnd, GlowMargin());
    if (!g_hwnd || !g_bits || !g_fBody)
        return;
    size_t bytes = (size_t)g_W * g_H * sizeof(uint32_t);
    if (g_bgBits && g_bgValid)
        memcpy(g_bits, g_bgBits, bytes);
    else
    {
        memset(g_bits, 0, bytes);
        HitFill();
        const MemoTheme *th = Theme();
        if (th)
            DrawTheme(th);
        else
            DrawBg(14.0f * g_dpi, g_opa / 100.0f);
        if (g_bgBits)
        {
            memcpy(g_bgBits, g_bits, bytes);
            g_bgValid = TRUE;
        }
    }

    int gm = GlowMargin();
    int padX = gm + (int)(14.0f * g_dpi + 0.5f), padT = gm + (int)(12.0f * g_dpi + 0.5f);
    int cw = g_W - padX * 2, ch = g_H - padT * 2;
    if (cw > 8 && ch > 8)
        DrawMemoText(padX, padT, cw, ch);
    if (g_movable)
        DrawGrip();

    POINT src = {0, 0};
    SIZE sz = {g_W, g_H};
    BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(g_hwnd, NULL, NULL, &sz, g_dc, &src, 0, &bf, ULW_ALPHA);
}

/* ------------------------------------------------------------------ */
/* 最奥への配置: デスクトップ本体 (Progman / WorkerW) の直上                 */
/* ------------------------------------------------------------------ */
static BOOL ClassIs(HWND w, const wchar_t *name)
{
    wchar_t c[32];
    return GetClassNameW(w, c, 32) && wcscmp(c, name) == 0;
}

static BOOL IsDesktopHost(HWND w) { return ClassIs(w, L"Progman") || ClassIs(w, L"WorkerW"); }

static BOOL IsOurs(HWND w)
{
    return ClassIs(w, L"PromMemoWnd") || ClassIs(w, L"PromSysMonWnd") || ClassIs(w, L"PromClockWnd") ||
           ClassIs(w, L"PromPhotoFrameWnd") || ClassIs(w, L"PromSearchBarWnd") || ClassIs(w, L"PromWeatherWnd");
}

static BOOL AtDesktopLevel(HWND h)
{
    HWND w = GetWindow(h, GW_HWNDNEXT);
    while (w && IsOurs(w))
        w = GetWindow(w, GW_HWNDNEXT);
    return w && IsDesktopHost(w);
}

static void ZPlace(void)
{
    if (!g_hwnd || Settings_WidgetZOrderIsCurrent(g_hwnd, AtDesktopLevel(g_hwnd), g_zOrder))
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
    g_placing = TRUE;
    Settings_ApplyWidgetZOrder(g_hwnd, after, g_zOrder);
    g_placing = FALSE;
}

void Memo_ApplyZOrder(void)
{
    ZPlace();
}

int Memo_GetZOrder(void)
{
    EnsureLoaded();
    return g_zOrder;
}

void Memo_SetZOrder(int zOrder)
{
    EnsureLoaded();
    g_zOrder = ClampI(zOrder, 0, 1);
    SaveMemo();
    ZPlace();
}

/* ------------------------------------------------------------------ */
/* 作成 / 破棄 / 再配置                                                   */
/* ------------------------------------------------------------------ */
static void FreeBuffers(void)
{
    if (g_dc)
    {
        if (g_dib)
        {
            SelectObject(g_dc, g_old);
            DeleteObject(g_dib);
        }
        DeleteDC(g_dc);
    }
    g_dc = NULL;
    g_dib = g_old = NULL;
    g_bits = NULL;
    free(g_bgBits);
    g_bgBits = NULL;
    g_bgValid = FALSE;
}

static BOOL MakeBuffers(void)
{
    g_dc = CreateCompatibleDC(NULL);
    if (!g_dc)
        return FALSE;
    BITMAPINFO bi;
    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = g_W;
    bi.bmiHeader.biHeight = -g_H;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    g_dib = CreateDIBSection(g_dc, &bi, DIB_RGB_COLORS, (void **)&g_bits, NULL, 0);
    if (!g_dib || !g_bits)
    {
        FreeBuffers();
        return FALSE;
    }
    g_old = (HBITMAP)SelectObject(g_dc, g_dib);
    g_bgBits = (uint32_t *)malloc((size_t)g_W * g_H * sizeof(uint32_t));
    return TRUE;
}

static void CalcSize(void)
{
    g_W = ClampI((int)(g_wl * g_dpi + 0.5f), 32, 8000);
    g_H = ClampI((int)(g_hl * g_dpi + 0.5f), 32, 8000);
}

static void ClampToWork(void)
{
    RECT r = {g_x, g_y, g_x + g_W, g_y + g_H};
    MONITORINFO mi;
    memset(&mi, 0, sizeof(mi));
    mi.cbSize = sizeof(mi);
    if (!GetMonitorInfoW(MonitorFromRect(&r, MONITOR_DEFAULTTONEAREST), &mi))
        return;
    const int keep = 40; /* はみ出しても構わないが、つかめる部分は必ず画面内に残す */
    g_x = ClampI(g_x, mi.rcWork.left - g_W + keep, mi.rcWork.right - keep);
    g_y = ClampI(g_y, mi.rcWork.top - g_H + keep, mi.rcWork.bottom - keep);
}

static void AutoPos(void)
{ /* 初期位置: 右下 (時計・天気・システムモニタとぶつからない場所) */
    POINT o = {0, 0};
    MONITORINFO mi;
    memset(&mi, 0, sizeof(mi));
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(MonitorFromPoint(o, MONITOR_DEFAULTTOPRIMARY), &mi);
    g_x = mi.rcWork.right - g_W - (int)(40 * g_dpi);
    g_y = mi.rcWork.bottom - g_H - (int)(40 * g_dpi);
}

static LRESULT CALLBACK MemoProc(HWND h, UINT m, WPARAM w, LPARAM l);

static void MemoCreate(void)
{
    if (g_hwnd || !g_on || !g_ready)
        return;
    RebuildFont();
    CalcSize();
    if (g_x == POS_AUTO || g_y == POS_AUTO)
        AutoPos();
    ClampToWork();
    g_hwnd = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_LAYERED, L"PromMemoWnd", L"PromMemo", WS_POPUP, g_x, g_y, g_W,
                             g_H, NULL, NULL, g_hInst, NULL);
    if (!g_hwnd)
        return;
    if (!MakeBuffers())
    {
        DestroyWindow(g_hwnd);
        return;
    }
    g_scroll = 0;
    MemoRender();
    ZPlace();
    ShowWindow(g_hwnd, SW_SHOWNOACTIVATE);
    ZPlace();
    SetTimer(g_hwnd, TIMER_Z, 1000, NULL);
}

static void EditEnd(void);

static void MemoDestroyWin(void)
{
    EditEnd(); /* 書き込み中なら、内容を確定してから閉じる */
    if (g_hwnd)
    {
        KillTimer(g_hwnd, TIMER_RESIZE);
        g_resizePending = FALSE;
        g_sizing = FALSE;
        DestroyWindow(g_hwnd);
    }
    g_hwnd = NULL;
    FreeBuffers();
}

/* 窓の大きさを変える (大きさのドラッグ中・位置のリセットなどで使う) */
static void ApplySize(int nw, int nh)
{
    if (!g_hwnd)
        return;
    FreeBuffers();
    g_W = nw;
    g_H = nh;
    SetWindowPos(g_hwnd, NULL, 0, 0, g_W, g_H, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    if (MakeBuffers())
        MemoRender();
}

static void ApplyPendingSize(void)
{
    if (g_resizePending && g_hwnd)
        KillTimer(g_hwnd, TIMER_RESIZE);
    g_resizePending = FALSE;
    if (g_pendingW != g_W || g_pendingH != g_H)
        ApplySize(g_pendingW, g_pendingH);
}

/* ------------------------------------------------------------------ */
/* 書き込み用ウィンドウ                                                    */
/* ------------------------------------------------------------------ */
static void ForceForeground(HWND h)
{ /* 自分の窓へ確実にキー入力が届くよう、前面にする */
    HWND fg = GetForegroundWindow();
    DWORD ft = fg ? GetWindowThreadProcessId(fg, NULL) : 0, mt = GetCurrentThreadId();
    if (ft && ft != mt)
        AttachThreadInput(mt, ft, TRUE);
    SetForegroundWindow(h);
    BringWindowToTop(h);
    if (ft && ft != mt)
        AttachThreadInput(mt, ft, FALSE);
}

/* 入力欄の内容を本文に取り込む。save が TRUE ならファイルにも書く */
static void SyncFromEdit(BOOL save)
{
    if (!g_edit)
        return;
    int n = GetWindowTextLengthW(g_edit);
    wchar_t *b = (wchar_t *)malloc(((size_t)n + 1) * sizeof(wchar_t));
    if (!b)
        return;
    GetWindowTextW(g_edit, b, n + 1);
    b[n] = 0;
    if (g_text && n == g_len && wcscmp(g_text, b) == 0)
    {
        free(b);
        return;
    }
    TextReplace(b, n);
    if (save)
        SaveText();
    if (!g_editWnd)
        MemoRender();
    Settings_RefreshMemo();
}

static LRESULT CALLBACK EditSubProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    HWND parent = GetParent(h);
    if (m == WM_KEYDOWN && w == VK_ESCAPE)
    {
        if (parent)
            PostMessageW(parent, WM_EDIT_DONE, 0, 0);
        return 0;
    }
    if (m == WM_CHAR && w == VK_ESCAPE)
        return 0; /* Esc で鳴るビープ音を防ぐ */
    if (m == WM_KEYDOWN && (w == 'A' || w == 'a') && GetKeyState(VK_CONTROL) < 0)
    {
        SendMessageW(h, EM_SETSEL, 0, -1);
        return 0;
    }
    return CallWindowProcW(g_editOldProc, h, m, w, l);
}

static LRESULT CALLBACK EditWndProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m)
    {
    case WM_CREATE:
    {
        const CREATESTRUCTW *cs = (const CREATESTRUCTW *)l;
        int px = (int)(14.0f * g_dpi + 0.5f), py = (int)(12.0f * g_dpi + 0.5f);
        g_edit = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN,
                                 px, py, cs->cx - px * 2, cs->cy - py * 2, h, (HMENU)(UINT_PTR)1, g_hInst, NULL);
        if (!g_edit)
            return -1;
        SendMessageW(g_edit, WM_SETFONT, (WPARAM)g_fEdit, TRUE);
        SendMessageW(g_edit, EM_LIMITTEXT, MEMO_MAX_CHARS, 0);
        SetWindowTextW(g_edit, g_text ? g_text : L"");
        g_editOldProc = (WNDPROC)SetWindowLongPtrW(g_edit, GWLP_WNDPROC, (LONG_PTR)EditSubProc);
        return 0;
    }

    case WM_CTLCOLOREDIT:
    {
        COLORREF bg, tx;
        EditColors(&bg, &tx);
        SetTextColor((HDC)w, tx);
        SetBkColor((HDC)w, bg);
        return (LRESULT)g_brEdit;
    }

    case WM_ERASEBKGND:
    {
        RECT rc;
        GetClientRect(h, &rc);
        FillRect((HDC)w, &rc, g_brEdit);
        return 1;
    }

    case WM_SETFOCUS:
        if (g_edit)
            SetFocus(g_edit);
        return 0;

    case WM_COMMAND:
        if (!g_editInit && LOWORD(w) == 1 && HIWORD(w) == EN_CHANGE)
            SetTimer(h, TIMER_SAVE, 600, NULL); /* 入力が止まったら保存 (書いている途中で落ちても残る) */
        return 0;

    case WM_TIMER:
        if (w == TIMER_SAVE)
        {
            KillTimer(h, TIMER_SAVE);
            if (!g_editClosing)
                SyncFromEdit(TRUE);
        }
        else if (w == TIMER_WATCH)
        {
            KillTimer(h, TIMER_WATCH);
            if (!g_editActive) /* 前面に来られなかった (キー入力できない) ときは閉じる */
                EditEnd();
        }
        return 0;

    case WM_ACTIVATE:
        if (LOWORD(w) == WA_INACTIVE)
        {
            if (g_editActive && h == g_editWnd && !g_editClosing)
                PostMessageW(h, WM_EDIT_DONE, 0, 0); /* 外をクリックした = 書き込みを終える */
        }
        else
        {
            g_editActive = TRUE;
            KillTimer(h, TIMER_WATCH);
            if (g_edit)
                SetFocus(g_edit);
        }
        return 0;

    case WM_EDIT_DONE:
    case WM_CLOSE:
        EditEnd();
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

static void EditBegin(void)
{
    if (!g_hwnd)
        return;
    if (g_editWnd)
    {
        ForceForeground(g_editWnd);
        return;
    }
    RECT rc;
    GetWindowRect(g_hwnd, &rc);
    int gm = GlowMargin(); /* グローの余白を除いた、カードの部分に重ねる */
    rc.left += gm;
    rc.top += gm;
    rc.right -= gm;
    rc.bottom -= gm;
    int W = rc.right - rc.left, H = rc.bottom - rc.top;
    COLORREF ebg, etx;
    EditColors(&ebg, &etx);
    g_brEdit = CreateSolidBrush(ebg);
    g_fEdit = MkFont(g_fontPx, FW_NORMAL, PickFontName());
    g_editActive = g_editClosing = FALSE;
    g_edit = NULL;
    g_editInit = TRUE; /* 最初に本文を入れるときの EN_CHANGE では保存しない */

    HWND hw = CreateWindowExW(WS_EX_TOOLWINDOW, L"PromMemoEditWnd", L"PromMemoEdit", WS_POPUP, rc.left, rc.top, W, H,
                              NULL, NULL, g_hInst, NULL);
    g_editInit = FALSE;
    if (!hw || !g_edit)
    {
        if (hw)
            DestroyWindow(hw);
        DeleteObject(g_brEdit);
        DeleteObject(g_fEdit);
        g_brEdit = NULL;
        g_fEdit = NULL;
        g_edit = NULL;
        return;
    }
    g_editWnd = hw;

    int r = (int)(CardRad() + 0.5f);
    HRGN rgn = CreateRoundRectRgn(0, 0, W + 1, H + 1, r * 2, r * 2); /* 表示のメモと同じ角の丸み */
    SetWindowRgn(hw, rgn, FALSE);

    ShowWindow(hw, SW_SHOW);
    ForceForeground(hw);
    SetFocus(g_edit);
    int len = GetWindowTextLengthW(g_edit);
    SendMessageW(g_edit, EM_SETSEL, (WPARAM)len, (LPARAM)len); /* 末尾から書き足せるように */
    SendMessageW(g_edit, EM_SCROLLCARET, 0, 0);
    SetTimer(hw, TIMER_WATCH, 1500, NULL);
}

static void EditEnd(void)
{
    if (!g_editWnd || g_editClosing)
        return;
    g_editClosing = TRUE;
    KillTimer(g_editWnd, TIMER_SAVE);
    KillTimer(g_editWnd, TIMER_WATCH);
    DWORD selS = 0, selE = 0;
    SendMessageW(g_edit, EM_GETSEL, (WPARAM)&selS, (LPARAM)&selE);
    BOOL atEnd = (int)selE >= GetWindowTextLengthW(g_edit);
    SyncFromEdit(TRUE);
    HWND w = g_editWnd;
    g_editWnd = NULL;
    g_edit = NULL;
    DestroyWindow(w);
    if (g_brEdit)
        DeleteObject(g_brEdit);
    if (g_fEdit)
        DeleteObject(g_fEdit);
    g_brEdit = NULL;
    g_fEdit = NULL;
    g_editActive = g_editClosing = FALSE;
    if (atEnd)
        g_scroll = 0x7fffffff; /* 末尾に書き足したなら、いちばん下 (書いたところ) を見せる。描画のときに範囲へ丸める */
    MemoRender();
}

/* ------------------------------------------------------------------ */
/* 右クリックメニュー / ウィンドウ                                          */
/* ------------------------------------------------------------------ */
static BOOL InGrip(int x, int y)
{
    int gp = (int)(GRIP * g_dpi + 0.5f);
    return g_movable && x >= g_W - GlowMargin() - gp && y >= g_H - GlowMargin() - gp;
}

static void SizeCommit(void)
{
    g_wl = ClampI((int)(g_W / g_dpi + 0.5f), W_MIN, W_MAX);
    g_hl = ClampI((int)(g_H / g_dpi + 0.5f), H_MIN, H_MAX);
    SaveMemo();
}

static void ShowMemoMenu(void)
{
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, MENU_EDIT, L"メモを書く・編集する");
    SetMenuDefaultItem(menu, MENU_EDIT, FALSE);
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    {
        HMENU sub = CreatePopupMenu();
        for (int i = 0; i < N_DESIGNS; i++)
            AppendMenuW(sub, MF_STRING | (g_des == i ? MF_CHECKED : 0), MENU_DESIGN + i, kDesName[i]);
        AppendMenuW(menu, MF_POPUP, (UINT_PTR)sub, L"デザイン");
    }
    {
        HMENU sub = CreatePopupMenu();
        for (int i = 0; i < N_COLORS; i++)
            AppendMenuW(sub, MF_STRING | (g_col == i ? MF_CHECKED : 0), MENU_COLOR + i, kColName[i]);
        /* 色は標準デザインのときだけ使える */
        AppendMenuW(menu, MF_POPUP | (g_des == 0 ? 0 : MF_GRAYED), (UINT_PTR)sub, L"色 (標準デザインのみ)");
    }
    {
        HMENU sub = CreatePopupMenu();
        for (int i = 0; i < N_FONTPCT; i++)
        {
            wchar_t t[16];
            _snwprintf(t, 16, L"%d%%", kFontPct[i]);
            t[15] = 0;
            AppendMenuW(sub, MF_STRING | (g_font == kFontPct[i] ? MF_CHECKED : 0), MENU_FONT + i, t);
        }
        AppendMenuW(menu, MF_POPUP, (UINT_PTR)sub, L"文字の大きさ");
    }
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING | (g_movable ? MF_CHECKED : 0), MENU_MOVABLE, L"ドラッグで移動・サイズ変更できるようにする");
    AppendMenuW(menu, MF_STRING | (g_len > 0 ? 0 : MF_GRAYED), MENU_CLEAR, L"内容をすべて消去…");
    AppendMenuW(menu, MF_STRING, MENU_HIDE, L"メモを消す");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, MENU_SETTINGS, L"アプリ設定…");

    POINT pt;
    GetCursorPos(&pt);
    HWND h = g_hwnd;
    SetForegroundWindow(h);
    int cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, h, NULL);
    DestroyMenu(menu);
    PostMessageW(h, WM_NULL, 0, 0);

    if (cmd == MENU_EDIT)
    {
        EditBegin();
        return;
    }
    else if (cmd >= MENU_DESIGN && cmd < MENU_DESIGN + N_DESIGNS)
        Memo_SetDesign(cmd - MENU_DESIGN);
    else if (cmd >= MENU_COLOR && cmd < MENU_COLOR + N_COLORS)
        Memo_SetColor(cmd - MENU_COLOR);
    else if (cmd >= MENU_FONT && cmd < MENU_FONT + N_FONTPCT)
        Memo_SetFontSize(kFontPct[cmd - MENU_FONT]);
    else if (cmd == MENU_MOVABLE)
        Memo_SetMovable(!g_movable);
    else if (cmd == MENU_CLEAR)
    {
        if (MessageBoxW(NULL, L"メモの内容をすべて消去します。\nこの操作は元に戻せません。よろしいですか？", L"PromDock メモ",
                        MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2 | MB_TOPMOST | MB_SETFOREGROUND) == IDYES)
        {
            TextSetEmpty();
            SaveText();
            g_scroll = 0;
            MemoRender();
        }
    }
    else if (cmd == MENU_HIDE)
        Memo_SetEnabled(FALSE); /* 窓が破棄されるので、これ以降触らない */
    else if (cmd == MENU_SETTINGS)
    {
        Settings_OpenPage(9);
        return;
    }
    else
        return;
    Settings_RefreshMemo();
}

static LRESULT CALLBACK MemoProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m)
    {
    case WM_WINDOWPOSCHANGING:
        if (!g_placing) /* クリックで手前に出てこないよう、自分以外からの重なり順の変更は無効にする */
            ((WINDOWPOS *)l)->flags |= SWP_NOZORDER;
        return 0;

    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;

    case WM_NCHITTEST:
    {
        if (!g_movable)
            return HTCLIENT;
        POINT pt = {GET_X_LPARAM(l), GET_Y_LPARAM(l)};
        ScreenToClient(h, &pt);
        if (InGrip(pt.x, pt.y))
            return HTCLIENT; /* 右下の角は大きさ変更 (自前で処理) */
        return HTCAPTION;    /* それ以外はどこを掴んでもドラッグで動かせる */
    }

    case WM_SETCURSOR:
    {
        POINT pt;
        GetCursorPos(&pt);
        ScreenToClient(h, &pt);
        if (g_sizing || InGrip(pt.x, pt.y))
        {
            SetCursor(LoadCursor(NULL, IDC_SIZENWSE));
            return TRUE;
        }
        if (LOWORD(l) == HTCAPTION)
        {
            SetCursor(LoadCursor(NULL, IDC_SIZEALL));
            return TRUE;
        }
        SetCursor(LoadCursor(NULL, IDC_ARROW));
        return TRUE;
    }

    case WM_LBUTTONDOWN:
        if (InGrip(GET_X_LPARAM(l), GET_Y_LPARAM(l)))
        {
            g_sizing = TRUE;
            g_pendingW = g_W;
            g_pendingH = g_H;
            GetCursorPos(&g_sizeP0);
            g_sizeW0 = g_W;
            g_sizeH0 = g_H;
            SetCapture(h);
        }
        return 0;

    case WM_MOUSEMOVE:
        if (g_sizing)
        {
            POINT pt;
            GetCursorPos(&pt);
            int nw = ClampI(g_sizeW0 + pt.x - g_sizeP0.x, (int)(W_MIN * g_dpi), (int)(W_MAX * g_dpi));
            int nh = ClampI(g_sizeH0 + pt.y - g_sizeP0.y, (int)(H_MIN * g_dpi), (int)(H_MAX * g_dpi));
            { /* 右端・下端を他のウィジェットにそろえる */
                RECT wr;
                GetWindowRect(h, &wr);
                WidgetSnap_SetInset(h, GlowMargin());
                WidgetSnap_Size(h, wr.left, wr.top, &nw, &nh);
                nw = ClampI(nw, (int)(W_MIN * g_dpi), (int)(W_MAX * g_dpi));
                nh = ClampI(nh, (int)(H_MIN * g_dpi), (int)(H_MAX * g_dpi));
            }
            g_pendingW = nw;
            g_pendingH = nh;
            if (!g_resizePending)
            {
                UINT interval = (UINT)Settings_GetWidgetFpsInterval(WIDGET_FPS_MEMO, 33);
                if (SetTimer(h, TIMER_RESIZE, interval, NULL))
                    g_resizePending = TRUE;
                else
                    ApplyPendingSize();
            }
        }
        return 0;

    case WM_LBUTTONUP:
        if (g_sizing)
        {
            g_sizing = FALSE;
            WidgetSnap_End();
            ApplyPendingSize();
            ReleaseCapture();
            SizeCommit();
        }
        return 0;

    case WM_CAPTURECHANGED:
        if (g_sizing)
        { /* 途中でマウスを奪われた場合も、そこまでの大きさを保存する */
            g_sizing = FALSE;
            WidgetSnap_End();
            ApplyPendingSize();
            SizeCommit();
        }
        return 0;

    case WM_LBUTTONDBLCLK: /* ロック中 (全面が HTCLIENT) のダブルクリック */
        if (!InGrip(GET_X_LPARAM(l), GET_Y_LPARAM(l)))
            EditBegin();
        return 0;

    case WM_NCLBUTTONDBLCLK: /* 移動できる状態のダブルクリック: 最大化などに化けないよう、ここで受ける */
        if (w == HTCAPTION)
        {
            EditBegin();
            return 0;
        }
        break;

    case WM_MOUSEWHEEL:
    {
        int d = GET_WHEEL_DELTA_WPARAM(w);
        g_scroll -= d * g_lineH * 3 / WHEEL_DELTA;
        if (g_scroll < 0)
            g_scroll = 0;
        MemoRender(); /* 範囲は描画のときに丸める */
        return 0;
    }

    case WM_MOVING: /* 他のウィジェット・画面の端にそろえる (Alt を押している間は無効) */
        WidgetSnap_SetInset(h, GlowMargin());
        WidgetSnap_Moving(h, (RECT *)l);
        return TRUE;

    case WM_EXITSIZEMOVE:
        WidgetSnap_End();
    { /* ドラッグ移動が終わったら位置を保存 */
        RECT rc;
        GetWindowRect(h, &rc);
        g_x = rc.left;
        g_y = rc.top;
        SaveMemo();
        return 0;
    }

    case WM_TIMER:
        if (w == TIMER_Z)
            ZPlace();
        else if (w == TIMER_RESIZE)
            ApplyPendingSize();
        return 0;

    case WM_NCRBUTTONDOWN:
        return 0;
    case WM_NCRBUTTONUP: /* 移動できる状態では全面が HTCAPTION なので、ここで右クリックを受ける */
    case WM_CONTEXTMENU:
        ShowMemoMenu();
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_NCDESTROY:
        g_hwnd = NULL;
        g_resizePending = FALSE;
        g_sizing = FALSE;
        break;
    }
    return DefWindowProcW(h, m, w, l);
}

/* ------------------------------------------------------------------ */
/* 公開関数                                                              */
/* ------------------------------------------------------------------ */
BOOL Memo_Enabled(void)
{
    EnsureLoaded();
    return g_on;
}

void Memo_SetEnabled(BOOL on)
{
    EnsureLoaded();
    on = on ? TRUE : FALSE;
    if (on == g_on)
        return;
    g_on = on;
    SaveMemo();
    if (!g_ready)
        return;
    if (on)
        MemoCreate();
    else
        MemoDestroyWin();
}

int Memo_DesignCount(void) { return N_DESIGNS; }

const wchar_t *Memo_DesignName(int i) { return kDesName[ClampI(i, 0, N_DESIGNS - 1)]; }

int Memo_GetDesign(void)
{
    EnsureLoaded();
    return g_des;
}

void Memo_SetDesign(int d)
{
    EnsureLoaded();
    d = ClampI(d, 0, N_DESIGNS - 1);
    if (d == g_des)
        return;
    EditEnd(); /* 余白と入力欄の色が変わるので、書き込み中なら内容を確定して閉じる */
    g_des = d;
    SaveMemo();
    g_bgValid = FALSE;
    MemoRender();
}

int Memo_ColorCount(void) { return N_COLORS; }

const wchar_t *Memo_ColorName(int i) { return kColName[ClampI(i, 0, N_COLORS - 1)]; }

int Memo_GetColor(void)
{
    EnsureLoaded();
    return g_col;
}

void Memo_SetColor(int c)
{
    EnsureLoaded();
    c = ClampI(c, 0, N_COLORS - 1);
    if (c == g_col)
        return;
    g_col = c;
    SaveMemo();
    g_bgValid = FALSE;
    MemoRender();
    if (g_editWnd)
    { /* 書き込み中なら、そのまま入力欄の色も変える */
        if (g_brEdit)
            DeleteObject(g_brEdit);
        COLORREF ebg, etx;
        EditColors(&ebg, &etx);
        g_brEdit = CreateSolidBrush(ebg);
        InvalidateRect(g_editWnd, NULL, TRUE);
        InvalidateRect(g_edit, NULL, TRUE);
    }
}

int Memo_GetFontSize(void)
{
    EnsureLoaded();
    return g_font;
}

void Memo_SetFontSize(int pct)
{
    EnsureLoaded();
    pct = ClampI(pct, 60, 200);
    if (pct == g_font)
        return;
    g_font = pct;
    SaveMemo();
    if (!g_hwnd)
        return;
    EditEnd(); /* 書き込み用の入力欄は文字の大きさが固定なので、いったん確定して閉じる */
    RebuildFont();
    MemoRender();
}

int Memo_GetOpacity(void)
{
    EnsureLoaded();
    return g_opa;
}

void Memo_SetOpacity(int pct)
{
    EnsureLoaded();
    pct = ClampI(pct, 30, 100);
    if (pct == g_opa)
        return;
    g_opa = pct;
    SaveMemo();
    g_bgValid = FALSE;
    MemoRender();
}

BOOL Memo_Movable(void)
{
    EnsureLoaded();
    return g_movable;
}

void Memo_SetMovable(BOOL on)
{
    EnsureLoaded();
    g_movable = on ? TRUE : FALSE;
    SaveMemo();
    MemoRender(); /* 右下のしるしを出し入れする */
}

void Memo_ResetPosition(void)
{
    EnsureLoaded();
    g_x = g_y = POS_AUTO;
    if (g_hwnd)
    {
        AutoPos();
        ClampToWork();
        SetWindowPos(g_hwnd, NULL, g_x, g_y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
    SaveMemo();
}

void Memo_Edit(void)
{
    EnsureLoaded();
    EditBegin();
}

int Memo_Length(void)
{
    EnsureLoaded();
    return g_len;
}

void Memo_SetAnimationFps(int fps)
{
    (void)fps;
    UINT interval = (UINT)Settings_GetWidgetFpsInterval(WIDGET_FPS_MEMO, 33);
    if (g_hwnd && g_sizing && g_resizePending)
        SetTimer(g_hwnd, TIMER_RESIZE, interval, NULL);
}

void Memo_Init(HINSTANCE hInst)
{
    g_hInst = hInst;
    HDC scr = GetDC(NULL);
    g_dpi = GetDeviceCaps(scr, LOGPIXELSX) / 96.0f;
    ReleaseDC(NULL, scr);
    EnsureLoaded();

    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = MemoProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = L"PromMemoWnd";
    RegisterClassExW(&wc);

    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = EditWndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_IBEAM);
    wc.lpszClassName = L"PromMemoEditWnd";
    RegisterClassExW(&wc);

    g_ready = TRUE;
    MemoCreate();
    if (g_hwnd)
        SaveMemo(); /* 自動配置した位置を記録 */
}

void Memo_Shutdown(void)
{
    g_ready = FALSE;
    MemoDestroyWin();
    FreeFont();
    free(g_text);
    g_text = NULL;
    g_len = 0;
}