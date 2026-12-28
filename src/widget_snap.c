/* widget_snap.c - ウィジェット同士の位置・大きさをそろえる共通のスナップ処理 (widget_snap.h 参照) */
#define _CRT_SECURE_NO_WARNINGS
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include <windows.h>
#include <stdlib.h>
#include <stdint.h>
#include "widget_snap.h"

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#endif

#define SNAP_PX 8        /* 吸着する距離 (96dpi 換算) */
#define MAX_TARGETS 64   /* 比較する相手の最大数 */
#define MAX_GUIDES 6     /* 縦3本 + 横3本 */
#define MIN_TARGET_PX 24 /* これより小さいウィンドウは相手にしない */
#define PROP_EXCLUDE L"PromNoSnap"
#define MAX_INSETS 64

typedef struct
{
    HWND h;
    RECT in; /* 左・上・右・下の余白 (left/top/right/bottom に各辺の値を入れる) */
} InsetEnt;
static InsetEnt g_ins[MAX_INSETS];

static RECT InsetsOf(HWND h)
{
    RECT z = {0, 0, 0, 0};
    for (int i = 0; i < MAX_INSETS; i++)
        if (g_ins[i].h == h)
            return g_ins[i].in;
    return z;
}

/* ウィンドウ矩形 rc を、見た目の矩形にする (余白が大きすぎるときは何もしない) */
static void Visible(HWND h, RECT *rc)
{
    RECT in = InsetsOf(h);
    if (rc->right - rc->left > in.left + in.right + MIN_TARGET_PX && rc->bottom - rc->top > in.top + in.bottom + MIN_TARGET_PX)
    {
        rc->left += in.left;
        rc->top += in.top;
        rc->right -= in.right;
        rc->bottom -= in.bottom;
    }
}

static void Unvisible(HWND h, RECT *rc, const RECT *win)
{ /* 見た目の矩形 rc を、元のウィンドウ矩形 win との関係でウィンドウ矩形に戻す */
    RECT v = *win;
    Visible(h, &v);
    RECT d = {win->left - v.left, win->top - v.top, win->right - v.right, win->bottom - v.bottom};
    rc->left += d.left;
    rc->top += d.top;
    rc->right += d.right;
    rc->bottom += d.bottom;
}
#define GUIDE_CLASS L"PromSnapGuide"
#define GUIDE_COLOR RGB(255, 64, 160)

static BOOL g_enabled = TRUE;
static HWND g_guide[MAX_GUIDES];
static RECT g_guideRc[MAX_GUIDES];
static int g_guideN;
static BOOL g_guideClass;

/* ---------------- ガイド線 ---------------- */

static LRESULT CALLBACK GuideProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_NCHITTEST)
        return HTTRANSPARENT;
    if (m == WM_MOUSEACTIVATE)
        return MA_NOACTIVATE;
    return DefWindowProcW(h, m, w, l);
}

static BOOL IsGuide(HWND h)
{
    for (int i = 0; i < MAX_GUIDES; i++)
        if (g_guide[i] == h)
            return TRUE;
    return FALSE;
}

static HWND EnsureGuide(int i)
{
    if (g_guide[i])
        return g_guide[i];
    HINSTANCE hi = GetModuleHandleW(NULL);
    if (!g_guideClass)
    {
        WNDCLASSW wc = {0};
        wc.lpfnWndProc = GuideProc;
        wc.hInstance = hi;
        wc.hbrBackground = CreateSolidBrush(GUIDE_COLOR);
        wc.lpszClassName = GUIDE_CLASS;
        RegisterClassW(&wc);
        g_guideClass = TRUE;
    }
    HWND h = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT,
                             GUIDE_CLASS, L"", WS_POPUP, 0, 0, 1, 1, NULL, NULL, hi, NULL);
    if (h)
        SetLayeredWindowAttributes(h, 0, 210, LWA_ALPHA);
    g_guide[i] = h;
    return h;
}

static void ShowGuide(int i, int x, int y, int w, int hgt)
{
    HWND h = EnsureGuide(i);
    if (!h)
        return;
    RECT rc = {x, y, x + w, y + hgt};
    BOOL wasShown = IsWindowVisible(h);
    if (wasShown && EqualRect(&rc, &g_guideRc[i]))
        return;
    g_guideRc[i] = rc;
    SetWindowPos(h, HWND_TOPMOST, x, y, w, hgt, SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

static void HideGuidesFrom(int from)
{
    for (int i = from; i < MAX_GUIDES; i++)
        if (g_guide[i] && IsWindowVisible(g_guide[i]))
            ShowWindow(g_guide[i], SW_HIDE);
}

void WidgetSnap_End(void)
{
    HideGuidesFrom(0);
    g_guideN = 0;
}

void WidgetSnap_Shutdown(void)
{
    for (int i = 0; i < MAX_GUIDES; i++)
        if (g_guide[i])
        {
            DestroyWindow(g_guide[i]);
            g_guide[i] = NULL;
        }
    g_guideN = 0;
}

/* ---------------- 相手のウィジェットを集める ---------------- */

typedef struct
{
    HWND self;
    DWORD pid;
    RECT rc[MAX_TARGETS];
    int n;
} Targets;

static BOOL CALLBACK EnumProc(HWND h, LPARAM lp)
{
    Targets *t = (Targets *)lp;
    if (h == t->self || t->n >= MAX_TARGETS || IsGuide(h) || !IsWindowVisible(h) || IsIconic(h))
        return TRUE;
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    if (pid != t->pid)
        return TRUE;
    LONG_PTR st = GetWindowLongPtrW(h, GWL_STYLE);
    if ((st & WS_CAPTION) == WS_CAPTION) /* 設定画面やダイアログは相手にしない */
        return TRUE;
    if (GetPropW(h, PROP_EXCLUDE))
        return TRUE;
    RECT rc;
    if (!GetWindowRect(h, &rc))
        return TRUE;
    if (rc.right - rc.left < MIN_TARGET_PX || rc.bottom - rc.top < MIN_TARGET_PX)
        return TRUE;
    /* 画面をほぼ覆うウィンドウ (壁紙など) は相手にしない */
    HMONITOR mon = MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi = {sizeof(mi)};
    if (GetMonitorInfoW(mon, &mi))
    {
        double a = (double)(rc.right - rc.left) * (rc.bottom - rc.top);
        double b = (double)(mi.rcMonitor.right - mi.rcMonitor.left) * (mi.rcMonitor.bottom - mi.rcMonitor.top);
        if (b > 0 && a >= b * 0.9)
            return TRUE;
    }
    Visible(h, &rc); /* 発光・影の余白を除いた、見た目の矩形で比べる */
    t->rc[t->n++] = rc;
    return TRUE;
}

static int Dpi(void)
{
    HDC dc = GetDC(NULL);
    int d = dc ? GetDeviceCaps(dc, LOGPIXELSX) : 96;
    if (dc)
        ReleaseDC(NULL, dc);
    return d > 0 ? d : 96;
}

/* Shift を押している間だけ、位置そろえ (吸着・ガイド線) を働かせる */
static BOOL Active(void) { return g_enabled && (GetKeyState(VK_SHIFT) & 0x8000); }

/* 全モニターの作業領域 (画面の端として、どのモニターの端にもそろえられるようにする) */
#define MAX_WORKS 16
typedef struct
{
    RECT r[MAX_WORKS];
    int n;
} Works;

static BOOL CALLBACK MonProc(HMONITOR m, HDC dc, LPRECT rc, LPARAM lp)
{
    Works *w = (Works *)lp;
    MONITORINFO mi = {sizeof(mi)};
    (void)dc;
    (void)rc;
    if (w->n < MAX_WORKS && GetMonitorInfoW(m, &mi))
        w->r[w->n++] = mi.rcWork;
    return TRUE;
}

static void GetWorks(Works *w)
{
    w->n = 0;
    EnumDisplayMonitors(NULL, NULL, MonProc, (LPARAM)w);
    if (w->n == 0)
    {
        RECT d = {0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)};
        w->r[w->n++] = d;
    }
}

/* ---------------- 吸着の計算 ---------------- */

/* 自分の座標 sv[ns] を、相手の座標 tv[nt] のどれかに thr 以内で寄せる。 寄せる量を返す (寄せなければ 0, found=FALSE) */
static int Best(const int *sv, int ns, const int *tv, int nt, int thr, BOOL *found)
{
    int bestAbs = thr + 1, bestD = 0;
    for (int i = 0; i < ns; i++)
        for (int j = 0; j < nt; j++)
        {
            int d = tv[j] - sv[i];
            if (abs(d) < bestAbs)
                bestAbs = abs(d), bestD = d;
        }
    *found = bestAbs <= thr;
    return *found ? bestD : 0;
}

/* 相手の矩形一覧 (最後に作業領域) から、横方向 (x) / 縦方向 (y) の候補座標を作る */
static int Cands(const Targets *t, const Works *wk, BOOL horiz, int *out)
{
    int n = 0;
    for (int i = 0; i < t->n; i++)
    {
        const RECT *r = &t->rc[i];
        if (horiz)
        {
            out[n++] = r->left;
            out[n++] = (r->left + r->right) / 2;
            out[n++] = r->right;
        }
        else
        {
            out[n++] = r->top;
            out[n++] = (r->top + r->bottom) / 2;
            out[n++] = r->bottom;
        }
    }
    for (int i = 0; i < wk->n; i++)
    {
        const RECT *r = &wk->r[i];
        if (horiz)
        {
            out[n++] = r->left;
            out[n++] = (r->left + r->right) / 2;
            out[n++] = r->right;
        }
        else
        {
            out[n++] = r->top;
            out[n++] = (r->top + r->bottom) / 2;
            out[n++] = r->bottom;
        }
    }
    return n;
}

/* 位置が決まった自分の矩形 me について、そろっている辺・中心にガイド線を出す。
   useX / useY はその軸で吸着した (またはガイド対象にする) 座標の種類: 1=左/上 2=中心 4=右/下 */
static void DrawGuides(const RECT *me, const Targets *t, const Works *wk, int useX, int useY)
{
    int gi = 0, th = max(1, Dpi() / 96);
    int sx[3] = {me->left, (me->left + me->right) / 2, me->right};
    int sy[3] = {me->top, (me->top + me->bottom) / 2, me->bottom};

    for (int k = 0; k < 3; k++)
    {
        if (!(useX & (1 << k)) || gi >= MAX_GUIDES)
            continue;
        int lo = me->top, hi = me->bottom;
        BOOL hit = FALSE;
        for (int i = 0; i < t->n + wk->n; i++)
        {
            RECT r = (i < t->n) ? t->rc[i] : wk->r[i - t->n];
            int c[3] = {r.left, (r.left + r.right) / 2, r.right};
            for (int j = 0; j < 3; j++)
                if (c[j] == sx[k])
                {
                    hit = TRUE;
                    if (i < t->n)
                        lo = min(lo, r.top), hi = max(hi, r.bottom);
                    break;
                }
        }
        if (hit)
            ShowGuide(gi++, sx[k] - th / 2, lo, th, hi - lo);
    }
    for (int k = 0; k < 3; k++)
    {
        if (!(useY & (1 << k)) || gi >= MAX_GUIDES)
            continue;
        int lo = me->left, hi = me->right;
        BOOL hit = FALSE;
        for (int i = 0; i < t->n + wk->n; i++)
        {
            RECT r = (i < t->n) ? t->rc[i] : wk->r[i - t->n];
            int c[3] = {r.top, (r.top + r.bottom) / 2, r.bottom};
            for (int j = 0; j < 3; j++)
                if (c[j] == sy[k])
                {
                    hit = TRUE;
                    if (i < t->n)
                        lo = min(lo, r.left), hi = max(hi, r.right);
                    break;
                }
        }
        if (hit)
            ShowGuide(gi++, lo, sy[k] - th / 2, hi - lo, th);
    }
    HideGuidesFrom(gi);
    g_guideN = gi;
}

static void Collect(HWND self, Targets *t)
{
    t->self = self;
    t->n = 0;
    t->pid = GetCurrentProcessId();
    EnumWindows(EnumProc, (LPARAM)t);
}

void WidgetSnap_Move(HWND self, int *x, int *y)
{
    if (!self || !x || !y)
        return;
    if (!Active())
    {
        WidgetSnap_End();
        return;
    }
    RECT cur;
    if (!GetWindowRect(self, &cur))
        return;
    int w = cur.right - cur.left, h = cur.bottom - cur.top;
    RECT me = {*x, *y, *x + w, *y + h};
    Visible(self, &me); /* 見た目の矩形 */

    Targets t;
    Collect(self, &t);
    Works wk;
    GetWorks(&wk);

    int thr = MulDiv(SNAP_PX, Dpi(), 96);
    int tx[(MAX_TARGETS + MAX_WORKS) * 3], ty[(MAX_TARGETS + MAX_WORKS) * 3];
    int ntx = Cands(&t, &wk, TRUE, tx), nty = Cands(&t, &wk, FALSE, ty);
    int sx[3] = {me.left, (me.left + me.right) / 2, me.right};
    int sy[3] = {me.top, (me.top + me.bottom) / 2, me.bottom};
    BOOL fx, fy;
    int dx = Best(sx, 3, tx, ntx, thr, &fx);
    int dy = Best(sy, 3, ty, nty, thr, &fy);
    if (fx)
        *x += dx;
    if (fy)
        *y += dy;
    OffsetRect(&me, fx ? dx : 0, fy ? dy : 0);

    /* 吸着後に実際にそろっている辺すべてにガイドを出す */
    DrawGuides(&me, &t, &wk, 7, 7);
}

/* 大きさ変更の本体: rc (ウィンドウ矩形) の指定した辺だけを動かして補正する */
static void SnapEdges(HWND self, RECT *rc, BOOL eL, BOOL eT, BOOL eR, BOOL eB)
{
    if (!eL && !eT && !eR && !eB)
        return;
    RECT win0 = *rc, me = *rc;
    Visible(self, &me);

    Targets t;
    Collect(self, &t);
    Works wk;
    GetWorks(&wk);
    int thr = MulDiv(SNAP_PX, Dpi(), 96);
    int tx[(MAX_TARGETS + MAX_WORKS) * 3], ty[(MAX_TARGETS + MAX_WORKS) * 3];
    int ntx = Cands(&t, &wk, TRUE, tx), nty = Cands(&t, &wk, FALSE, ty);
    int useX = 0, useY = 0;
    BOOL f;
    int d;

    for (int pass = 0; pass < 2; pass++)
    {
        BOOL horiz = (pass == 0);
        BOOL e1 = horiz ? eL : eT, e2 = horiz ? eR : eB; /* 動かす辺: 左/上, 右/下 */
        int *tv = horiz ? tx : ty;
        int nt = horiz ? ntx : nty;
        LONG *c1 = horiz ? &me.left : &me.top;
        LONG *c2 = horiz ? &me.right : &me.bottom;
        int *use = horiz ? &useX : &useY;
        if (e1)
        {
            int sv[1] = {(int)*c1};
            d = Best(sv, 1, tv, nt, thr, &f);
            if (f)
                *c1 += d, *use |= 1;
            else
            { /* 辺がそろわなければ、他のウィジェットと同じ幅・高さに寄せる */
                int sz[MAX_TARGETS], m = 0;
                for (int i = 0; i < t.n; i++)
                    sz[m++] = horiz ? t.rc[i].right - t.rc[i].left : t.rc[i].bottom - t.rc[i].top;
                int cs[1] = {(int)(*c2 - *c1)}, dd = Best(cs, 1, sz, m, thr, &f);
                if (f)
                    *c1 -= dd;
            }
        }
        if (e2)
        {
            int sv[1] = {(int)*c2};
            d = Best(sv, 1, tv, nt, thr, &f);
            if (f)
                *c2 += d, *use |= 4;
            else
            {
                int sz[MAX_TARGETS], m = 0;
                for (int i = 0; i < t.n; i++)
                    sz[m++] = horiz ? t.rc[i].right - t.rc[i].left : t.rc[i].bottom - t.rc[i].top;
                int cs[1] = {(int)(*c2 - *c1)}, dd = Best(cs, 1, sz, m, thr, &f);
                if (f)
                    *c2 += dd;
            }
        }
    }
    *rc = me;
    Unvisible(self, rc, &win0);
    DrawGuides(&me, &t, &wk, useX, useY);
}

void WidgetSnap_Size(HWND self, int left, int top, int *w, int *h)
{
    if (!self || (!w && !h))
        return;
    if (!Active())
    {
        WidgetSnap_End();
        return;
    }
    RECT rc = {left, top, left + (w ? *w : 0), top + (h ? *h : 0)};
    SnapEdges(self, &rc, FALSE, FALSE, w != NULL, h != NULL);
    if (w)
        *w = rc.right - rc.left;
    if (h)
        *h = rc.bottom - rc.top;
}

void WidgetSnap_Moving(HWND self, RECT *rc)
{
    if (!self || !rc)
        return;
    int x = rc->left, y = rc->top;
    WidgetSnap_Move(self, &x, &y);
    OffsetRect(rc, x - rc->left, y - rc->top);
}

void WidgetSnap_Sizing(HWND self, UINT edge, RECT *rc)
{
    if (!self || !rc)
        return;
    if (!Active())
    {
        WidgetSnap_End();
        return;
    }
    /* WMSZ_LEFT=1 RIGHT=2 TOP=3 TOPLEFT=4 TOPRIGHT=5 BOTTOM=6 BOTTOMLEFT=7 BOTTOMRIGHT=8 */
    BOOL eL = (edge == 1 || edge == 4 || edge == 7), eR = (edge == 2 || edge == 5 || edge == 8);
    BOOL eT = (edge == 3 || edge == 4 || edge == 5), eB = (edge == 6 || edge == 7 || edge == 8);
    SnapEdges(self, rc, eL, eT, eR, eB);
}

void WidgetSnap_SetInsets(HWND hwnd, int l, int t, int r, int b)
{
    if (!hwnd)
        return;
    int free_i = -1;
    for (int i = 0; i < MAX_INSETS; i++)
    {
        if (g_ins[i].h == hwnd)
        {
            free_i = i;
            break;
        }
        if (free_i < 0 && (!g_ins[i].h || !IsWindow(g_ins[i].h)))
            free_i = i;
    }
    if (free_i < 0)
        return;
    g_ins[free_i].h = hwnd;
    g_ins[free_i].in.left = max(0, l);
    g_ins[free_i].in.top = max(0, t);
    g_ins[free_i].in.right = max(0, r);
    g_ins[free_i].in.bottom = max(0, b);
}

void WidgetSnap_SetInset(HWND hwnd, int px) { WidgetSnap_SetInsets(hwnd, px, px, px, px); }

void WidgetSnap_SetEnabled(BOOL on)
{
    g_enabled = on;
    if (!on)
        WidgetSnap_End();
}

BOOL WidgetSnap_GetEnabled(void) { return g_enabled; }

void WidgetSnap_Exclude(HWND hwnd, BOOL exclude)
{
    if (!hwnd)
        return;
    if (exclude)
        SetPropW(hwnd, PROP_EXCLUDE, (HANDLE)1);
    else
        RemovePropW(hwnd, PROP_EXCLUDE);
}