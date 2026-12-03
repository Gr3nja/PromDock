/*
 * calendar.c - PromDock のデスクトップ・カレンダーウィジェット (clock.c などと同じ exe にビルド)
 *
 *     cl ... promdock.c ... clock.c calendar.c ... /link /SUBSYSTEM:WINDOWS
 *
 * 機能:
 *   - デスクトップに月のカレンダーを置く (アプリ設定の「カレンダー」ページで表示のオン/オフ)
 *       今日を丸で強調 / 日曜・土曜・祝日を色分け / 前月・翌月の日付をうっすら表示
 *       日本の祝日 (振替休日・国民の休日・春分/秋分を含む) は内蔵の計算で表示するので、通信は不要
 *   - ヘッダの「‹」「›」で前月 / 翌月、タイトル (年月) をクリックで今月に戻る。マウスホイールでも月を移動できる
 *     (日付が変わると自動で今月に戻る)
 *   - 時計・検索バーなどと同じく、最前面ではなく最奥 (壁紙のすぐ上=デスクトップの上) に置く
 *   - ドラッグで好きな場所に移動できる (アプリ設定でロックも可能)。位置は自動保存
 *   - 日付ごとの「色」と「メモ」: 日付をダブルクリック (または右クリック → メモ・色を編集) で編集ウィンドウを開く
 *       色は8色から選べて、その日がやわらかい色の角丸で塗られる。メモのある日には小さな点が付き、
 *       マウスを重ねるとメモが吹き出しで表示される。データは exe と同じフォルダの calendar_notes.txt (UTF-8) に保存
 *   - 右クリック: (日付の上なら) この日のメモ・色 / デザイン / 週の始まり / 祝日 / ドラッグ移動 / 今月に戻る / カレンダーを消す / アプリ設定
 *   - デザイン (variant): 0:カード / 1:背景なし(白) / 2:ネオン / 3:オーロラ / 4:ノワール
 *       (ネオン・オーロラ・ノワールはドック (promdock.c) と同じ配色)
 *   - 設定は exe と同じフォルダの calendar.ini に保存
 *       [Calendar]
 *       enabled=1
 *       variant=0        (0〜4)
 *       week_start=0     (0:日曜はじまり / 1:月曜はじまり)
 *       holidays=1       (祝日を色分けする)
 *       size=100         (%)
 *       opacity=78       (%)
 *       movable=1
 *       x=1500
 *       y=700
 *
 * 外部 (promdock.c / setting.c) から呼ぶ関数:
 *     Calendar_Init(hInst) / Calendar_Shutdown()          ... 起動時/終了時に1回
 *     Calendar_Enabled / _SetEnabled                      ... 表示のオン/オフ
 *     Calendar_GetVariant / _SetVariant / _VariantCount / _VariantName
 *     Calendar_GetWeekStart / _SetWeekStart               ... 週の始まり
 *     Calendar_GetHolidays / _SetHolidays                 ... 祝日の表示
 *     Calendar_GetSize / _SetSize, _GetOpacity / _SetOpacity
 *     Calendar_Movable / _SetMovable / _ResetPosition     ... 配置
 *     Calendar_NoteCount / Calendar_ClearNotes            ... 色・メモを付けた日の数 / すべて消す
 *   ※ Settings_Init() は Calendar_Init() より先に走るので、設定の変更は初期化前に呼ばれても安全。
 */
#define _CRT_SECURE_NO_WARNINGS
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "dwmapi.lib")
#endif

/* setting.c */
void Settings_RefreshCalendar(void);
void Settings_OpenPage(int page); /* 13: カレンダーのページ */
BOOL Settings_IsDark(void);       /* アプリ設定のテーマ (自動/ライト/ダーク) が今ダークか */

/* このファイルが公開する関数 */
void Calendar_Init(HINSTANCE hInst);
void Calendar_Shutdown(void);
BOOL Calendar_Enabled(void);
void Calendar_SetEnabled(BOOL on);
int Calendar_VariantCount(void);
const wchar_t *Calendar_VariantName(int i);
int Calendar_GetVariant(void);
void Calendar_SetVariant(int v);
int Calendar_GetWeekStart(void);
void Calendar_SetWeekStart(int ws);
BOOL Calendar_GetHolidays(void);
void Calendar_SetHolidays(BOOL on);
int Calendar_GetSize(void);
void Calendar_SetSize(int pct);
int Calendar_GetOpacity(void);
void Calendar_SetOpacity(int pct);
BOOL Calendar_Movable(void);
void Calendar_SetMovable(BOOL on);
void Calendar_ResetPosition(void);
int Calendar_NoteCount(void);
void Calendar_ClearNotes(void);

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#define SETTINGS_PAGE_CALENDAR 13 /* setting.c の PAGE_CALENDAR と同じ値 */

static const wchar_t *const CK_FONTS[] = {L"Hiragino Maru Gothic ProN", L"ヒラギノ丸ゴシック ProN", L"Kosugi Maru",
                                          L"M PLUS Rounded 1c", L"Yu Gothic UI", L"Meiryo UI", L"Segoe UI"};
#define TIMER_TICK 1  /* 日付が変わったか見張る */
#define TIMER_Z 2     /* 最奥の位置を保つための見張り */
#define TIMER_HOVER 3 /* マウスが、メモのある日の上にあるか見張る */
#define POS_AUTO 0x7fffffff
#define N_VAR 5
#define MENU_VAR 100 /* 100+番号: デザイン */
#define MENU_WS_SUN 20
#define MENU_WS_MON 21
#define MENU_HOLIDAY 22
#define MENU_MOVABLE 23
#define MENU_TODAY 24
#define MENU_HIDE 25
#define MENU_SETTINGS 26
#define MENU_EDIT 30    /* この日のメモ・色を編集 */
#define MENU_NOTEDEL 31 /* この日の色・メモを消す */
#define MENU_MARK 200   /* 200+番号 (0:なし 1〜8:色): この日の色 */
#define N_MARK 8
#define NOTE_MEMO_MAX 120

typedef struct
{
    uint8_t *p;
    int w, h;
    int top, bot;
} Mask;

static HINSTANCE g_hInst;
static BOOL g_ready, g_loaded;
static BOOL g_on, g_hol = TRUE, g_movable = TRUE;
static int g_var, g_ws, g_size = 100, g_opa = 78, g_x = POS_AUTO, g_y = POS_AUTO;
static wchar_t g_ini[MAX_PATH];
static float g_dpi = 1.0f;

static HWND g_hwnd;
static HDC g_dc;
static HBITMAP g_dib, g_old;
static uint32_t *g_bits;
static int g_W, g_H;
static BOOL g_placing;
static int g_lastKey = -1;
static int g_viewY, g_viewM; /* 表示している年・月 */
static HFONT g_fHead, g_fCell, g_fWk;
static HDC g_mdc;
static RECT g_rPrev, g_rNext, g_rTitle; /* クリックできる範囲 (窓内の座標) */
static HWND g_tip;                      /* メモの吹き出し */
static int g_tipKey;                    /* 吹き出しを出している日 (0: 出していない) */
static wchar_t g_tipText[NOTE_MEMO_MAX + 40];
static BOOL g_editing; /* 編集ウィンドウを開いている間は TRUE */

static int ClampI(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static float Clamp01(float x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }
static float Lerpf(float a, float b, float t) { return a + (b - a) * t; }
static int S(float v) { return (int)(v * g_dpi + 0.5f); }

/* ------------------------------------------------------------------ */
/* 日付の計算と、日本の祝日                                                */
/* ------------------------------------------------------------------ */
static int DaysIn(int y, int m)
{
    static const int d[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0))
        return 29;
    return d[(m - 1) % 12];
}

/* 0:日 〜 6:土 */
static int DayOfWeek(int y, int m, int d)
{
    static const int t[12] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (m < 3)
        y--;
    return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}

static void PrevDay(int *y, int *m, int *d)
{
    if (--*d >= 1)
        return;
    if (--*m < 1)
    {
        *m = 12;
        --*y;
    }
    *d = DaysIn(*y, *m);
}

static void NextDay(int *y, int *m, int *d)
{
    if (++*d <= DaysIn(*y, *m))
        return;
    *d = 1;
    if (++*m > 12)
    {
        *m = 1;
        ++*y;
    }
}

/* 第 n 月曜日の日 */
static int NthMonday(int y, int m, int n) { return 1 + (1 - DayOfWeek(y, m, 1) + 7) % 7 + 7 * (n - 1); }

static int SpringEquinox(int y) { return (int)(20.8431 + 0.242194 * (y - 1980) - (int)((y - 1980) / 4)); }
static int AutumnEquinox(int y) { return (int)(23.2488 + 0.242194 * (y - 1980) - (int)((y - 1980) / 4)); }

/* 法律で決まっている祝日そのもの (振替休日・国民の休日は含まない)。2000年以降の制度で計算する */
static const wchar_t *BaseHoliday(int y, int m, int d)
{
    if (y < 2000 || y > 2099)
        return NULL;
    switch (m)
    {
    case 1:
        if (d == 1)
            return L"元日";
        if (d == NthMonday(y, 1, 2))
            return L"成人の日";
        break;
    case 2:
        if (d == 11)
            return L"建国記念の日";
        if (d == 23 && y >= 2020)
            return L"天皇誕生日";
        break;
    case 3:
        if (d == SpringEquinox(y))
            return L"春分の日";
        break;
    case 4:
        if (d == 29)
            return y >= 2007 ? L"昭和の日" : L"みどりの日";
        break;
    case 5:
        if (d == 3)
            return L"憲法記念日";
        if (d == 4 && y >= 2007)
            return L"みどりの日";
        if (d == 5)
            return L"こどもの日";
        break;
    case 7:
        if (y == 2020)
            return d == 23 ? L"海の日" : (d == 24 ? L"スポーツの日" : NULL);
        if (y == 2021)
            return d == 22 ? L"海の日" : (d == 23 ? L"スポーツの日" : NULL);
        if (d == NthMonday(y, 7, 3))
            return L"海の日";
        break;
    case 8:
        if (y == 2020)
            return d == 10 ? L"山の日" : NULL;
        if (y == 2021)
            return d == 8 ? L"山の日" : NULL;
        if (d == 11 && y >= 2016)
            return L"山の日";
        break;
    case 9:
        if (d == NthMonday(y, 9, 3))
            return L"敬老の日";
        if (d == AutumnEquinox(y))
            return L"秋分の日";
        break;
    case 10:
        if (y != 2020 && y != 2021 && d == NthMonday(y, 10, 2))
            return y >= 2020 ? L"スポーツの日" : L"体育の日";
        break;
    case 11:
        if (d == 3)
            return L"文化の日";
        if (d == 23)
            return L"勤労感謝の日";
        break;
    case 12:
        if (d == 23 && y <= 2018 && y >= 1989)
            return L"天皇誕生日";
        break;
    }
    return NULL;
}

/* 振替休日・国民の休日を含めた祝日の名前 (祝日でなければ NULL) */
static const wchar_t *HolidayName(int y, int m, int d)
{
    const wchar_t *n = BaseHoliday(y, m, d);
    if (n)
        return n;
    if (y < 2000 || y > 2099)
        return NULL;
    /* 振替休日: 日曜の祝日のあと、最初の平日 */
    {
        int yy = y, mm = m, dd = d;
        PrevDay(&yy, &mm, &dd);
        while (BaseHoliday(yy, mm, dd))
        {
            if (DayOfWeek(yy, mm, dd) == 0)
                return L"振替休日";
            PrevDay(&yy, &mm, &dd);
        }
    }
    /* 国民の休日: 祝日と祝日にはさまれた平日 */
    if (DayOfWeek(y, m, d) != 0)
    {
        int y1 = y, m1 = m, d1 = d, y2 = y, m2 = m, d2 = d;
        PrevDay(&y1, &m1, &d1);
        NextDay(&y2, &m2, &d2);
        if (BaseHoliday(y1, m1, d1) && BaseHoliday(y2, m2, d2))
            return L"国民の休日";
    }
    return NULL;
}

/* ------------------------------------------------------------------ */
/* 保存 / 読み込み (calendar.ini)                                         */
/* ------------------------------------------------------------------ */
static void SaveCal(void)
{
    wchar_t v[32];
#define PUT(key, val)                                           \
    do                                                          \
    {                                                           \
        _snwprintf(v, 32, L"%d", (int)(val));                   \
        WritePrivateProfileStringW(L"Calendar", key, v, g_ini); \
    } while (0)
    PUT(L"enabled", g_on);
    PUT(L"variant", g_var);
    PUT(L"week_start", g_ws);
    PUT(L"holidays", g_hol);
    PUT(L"size", g_size);
    PUT(L"opacity", g_opa);
    PUT(L"movable", g_movable);
    PUT(L"x", g_x);
    PUT(L"y", g_y);
#undef PUT
}

/* ------------------------------------------------------------------ */
/* 日付ごとの色・メモ (calendar_notes.txt: 1行 = 日付(YYYYMMDD) TAB 色(0-8) TAB メモ, UTF-8) */
/* ------------------------------------------------------------------ */
typedef struct
{
    int key; /* YYYYMMDD */
    int col; /* 0:なし 1〜N_MARK: 色 */
    wchar_t memo[NOTE_MEMO_MAX + 1];
} DayNote;

static const float kMark[N_MARK][3] = {{239, 83, 80}, {255, 152, 0}, {255, 205, 40}, {76, 175, 80}, {38, 198, 218}, {66, 133, 244}, {171, 71, 188}, {240, 98, 146}};
static const wchar_t *const kMarkName[N_MARK] = {L"赤", L"オレンジ", L"黄", L"緑", L"水色", L"青", L"紫", L"ピンク"};
static const float kWhite[3] = {255, 255, 255};

static DayNote *g_notes;
static int g_nNotes, g_capNotes;
static wchar_t g_notesPath[MAX_PATH];

static DayNote *NoteGet(int key)
{
    for (int i = 0; i < g_nNotes; i++)
        if (g_notes[i].key == key)
            return &g_notes[i];
    return NULL;
}

static int NoteCmp(const void *a, const void *b) { return ((const DayNote *)a)->key - ((const DayNote *)b)->key; }

static void NotesSave(void)
{
    if (!g_notesPath[0])
        return;
    if (g_nNotes == 0)
    {
        DeleteFileW(g_notesPath);
        return;
    }
    qsort(g_notes, (size_t)g_nNotes, sizeof(DayNote), NoteCmp);
    size_t cap = (size_t)g_nNotes * (NOTE_MEMO_MAX + 32) + 8;
    wchar_t *w = (wchar_t *)malloc(cap * sizeof(wchar_t));
    if (!w)
        return;
    size_t len = 0;
    for (int i = 0; i < g_nNotes; i++)
    {
        int n = _snwprintf(w + len, cap - len, L"%d\t%d\t%s\n", g_notes[i].key, g_notes[i].col, g_notes[i].memo);
        if (n < 0)
            break;
        len += (size_t)n;
    }
    int bytes = WideCharToMultiByte(CP_UTF8, 0, w, (int)len, NULL, 0, NULL, NULL);
    char *u = bytes > 0 ? (char *)malloc((size_t)bytes) : NULL;
    if (u)
    {
        WideCharToMultiByte(CP_UTF8, 0, w, (int)len, u, bytes, NULL, NULL);
        wchar_t tmp[MAX_PATH + 8];
        _snwprintf(tmp, MAX_PATH + 8, L"%s.tmp", g_notesPath);
        tmp[MAX_PATH + 7] = 0;
        HANDLE f = CreateFileW(tmp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (f != INVALID_HANDLE_VALUE)
        {
            DWORD wr = 0;
            BOOL ok = WriteFile(f, u, (DWORD)bytes, &wr, NULL) && wr == (DWORD)bytes;
            CloseHandle(f);
            if (ok)
                MoveFileExW(tmp, g_notesPath, MOVEFILE_REPLACE_EXISTING);
            else
                DeleteFileW(tmp);
        }
        free(u);
    }
    free(w);
}

static void NotesLoad(void)
{
    wcscpy(g_notesPath, g_ini);
    wchar_t *slash = wcsrchr(g_notesPath, L'\\');
    if (slash)
        wcscpy(slash + 1, L"calendar_notes.txt");
    else
        wcscpy(g_notesPath, L"calendar_notes.txt");

    HANDLE f = CreateFileW(g_notesPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE)
        return;
    DWORD sz = GetFileSize(f, NULL);
    if (sz == INVALID_FILE_SIZE || sz > 8u * 1024 * 1024)
    {
        CloseHandle(f);
        return;
    }
    char *buf = (char *)malloc((size_t)sz + 1);
    DWORD rd = 0;
    if (!buf || !ReadFile(f, buf, sz, &rd, NULL))
    {
        free(buf);
        CloseHandle(f);
        return;
    }
    CloseHandle(f);
    const char *src = buf;
    int n = (int)rd;
    if (n >= 3 && (unsigned char)src[0] == 0xEF && (unsigned char)src[1] == 0xBB && (unsigned char)src[2] == 0xBF)
    {
        src += 3;
        n -= 3;
    }
    int wn = n > 0 ? MultiByteToWideChar(CP_UTF8, 0, src, n, NULL, 0) : 0;
    wchar_t *w = wn > 0 ? (wchar_t *)malloc(((size_t)wn + 1) * sizeof(wchar_t)) : NULL;
    if (w)
    {
        MultiByteToWideChar(CP_UTF8, 0, src, n, w, wn);
        w[wn] = 0;
        wchar_t *p = w;
        while (*p)
        {
            wchar_t *eol = wcschr(p, L'\n');
            if (eol)
                *eol = 0;
            size_t ll = wcslen(p);
            if (ll && p[ll - 1] == L'\r')
                p[ll - 1] = 0;
            wchar_t *end = NULL;
            long key = wcstol(p, &end, 10);
            if (end && *end == L'\t' && key >= 20000101 && key <= 20991231)
            {
                wchar_t *p2 = end + 1;
                long col = wcstol(p2, &end, 10);
                if (end && *end == L'\t')
                {
                    const wchar_t *memo = end + 1;
                    if (g_nNotes == g_capNotes)
                    {
                        int nc = g_capNotes ? g_capNotes * 2 : 64;
                        DayNote *nn = (DayNote *)realloc(g_notes, (size_t)nc * sizeof(DayNote));
                        if (!nn)
                            break;
                        g_notes = nn;
                        g_capNotes = nc;
                    }
                    DayNote *d = &g_notes[g_nNotes++];
                    d->key = (int)key;
                    d->col = ClampI((int)col, 0, N_MARK);
                    wcsncpy(d->memo, memo, NOTE_MEMO_MAX);
                    d->memo[NOTE_MEMO_MAX] = 0;
                    if (d->col == 0 && !d->memo[0])
                        g_nNotes--;
                }
            }
            if (!eol)
                break;
            p = eol + 1;
        }
        free(w);
    }
    free(buf);
}

/* 色 (0:なし) とメモを設定する。どちらも空なら、その日の記録を消す。保存まで行う */
static void NoteSet(int key, int col, const wchar_t *memo)
{
    wchar_t m[NOTE_MEMO_MAX + 1];
    wcsncpy(m, memo ? memo : L"", NOTE_MEMO_MAX);
    m[NOTE_MEMO_MAX] = 0;
    for (wchar_t *q = m; *q; q++)
        if (*q == L'\r' || *q == L'\n' || *q == L'\t')
            *q = L' ';
    size_t ml = wcslen(m);
    while (ml && m[ml - 1] == L' ')
        m[--ml] = 0;
    col = ClampI(col, 0, N_MARK);

    DayNote *d = NoteGet(key);
    if (col == 0 && !m[0])
    {
        if (!d)
            return;
        *d = g_notes[--g_nNotes];
    }
    else
    {
        if (!d)
        {
            if (g_nNotes == g_capNotes)
            {
                int nc = g_capNotes ? g_capNotes * 2 : 64;
                DayNote *nn = (DayNote *)realloc(g_notes, (size_t)nc * sizeof(DayNote));
                if (!nn)
                    return;
                g_notes = nn;
                g_capNotes = nc;
            }
            d = &g_notes[g_nNotes++];
            d->key = key;
        }
        d->col = col;
        wcscpy(d->memo, m);
    }
    NotesSave();
}

static void EnsureLoaded(void)
{
    if (g_loaded)
        return;
    g_loaded = TRUE;
    GetModuleFileNameW(NULL, g_ini, MAX_PATH);
    wchar_t *slash = wcsrchr(g_ini, L'\\');
    if (slash)
        wcscpy(slash + 1, L"calendar.ini");
    else
        wcscpy(g_ini, L"calendar.ini");

    g_on = GetPrivateProfileIntW(L"Calendar", L"enabled", 0, g_ini) != 0;
    g_var = ClampI((int)GetPrivateProfileIntW(L"Calendar", L"variant", 0, g_ini), 0, N_VAR - 1);
    g_ws = ClampI((int)GetPrivateProfileIntW(L"Calendar", L"week_start", 0, g_ini), 0, 1);
    g_hol = GetPrivateProfileIntW(L"Calendar", L"holidays", 1, g_ini) != 0;
    g_size = ClampI((int)GetPrivateProfileIntW(L"Calendar", L"size", 100, g_ini), 60, 200);
    g_opa = ClampI((int)GetPrivateProfileIntW(L"Calendar", L"opacity", 78, g_ini), 30, 100);
    g_movable = GetPrivateProfileIntW(L"Calendar", L"movable", 1, g_ini) != 0;
    g_x = (int)GetPrivateProfileIntW(L"Calendar", L"x", POS_AUTO, g_ini);
    g_y = (int)GetPrivateProfileIntW(L"Calendar", L"y", POS_AUTO, g_ini);
    NotesLoad();
}

/* ------------------------------------------------------------------ */
/* フォント / 文字 (GDI で白文字をマスクに描いて合成。時計と同じ方式)            */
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
    HDC dc = GetDC(NULL);
    const wchar_t *found = L"Segoe UI";
    for (int i = 0; i < (int)(sizeof(CK_FONTS) / sizeof(CK_FONTS[0])); i++)
    {
        LOGFONTW lf;
        memset(&lf, 0, sizeof(lf));
        lf.lfCharSet = DEFAULT_CHARSET;
        wcsncpy(lf.lfFaceName, CK_FONTS[i], LF_FACESIZE - 1);
        BOOL ok = FALSE;
        EnumFontFamiliesExW(dc, &lf, (FONTENUMPROCW)FontFoundProc, (LPARAM)&ok, 0);
        if (ok)
        {
            found = CK_FONTS[i];
            break;
        }
    }
    ReleaseDC(NULL, dc);
    return found;
}

static Mask MakeMask(HFONT font, const wchar_t *s, int n)
{
    Mask m = {NULL, 0, 0, 0, 0};
    if (n <= 0)
        return m;
    HDC dc = CreateCompatibleDC(NULL);
    HFONT of = (HFONT)SelectObject(dc, font);
    SIZE sz;
    TEXTMETRICW tm;
    GetTextExtentPoint32W(dc, s, n, &sz);
    GetTextMetricsW(dc, &tm);
    int w = ClampI(sz.cx + 4, 1, 8192), h = tm.tmHeight + 2;

    BITMAPINFO bi;
    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void *bits = NULL;
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (bm && bits)
    {
        HBITMAP ob = (HBITMAP)SelectObject(dc, bm);
        memset(bits, 0, (size_t)w * h * 4);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        TextOutW(dc, 1, 1, s, n);
        GdiFlush();
        m.p = (uint8_t *)malloc((size_t)w * h);
        if (m.p)
        {
            for (int i = 0; i < w * h; i++)
                m.p[i] = (uint8_t)((((uint32_t *)bits)[i] >> 8) & 255);
            m.w = w;
            m.h = h;
            m.top = h;
            m.bot = -1;
            for (int y = 0; y < h; y++)
                for (int x = 0; x < w; x++)
                    if (m.p[y * w + x] > 48)
                    {
                        if (y < m.top)
                            m.top = y;
                        m.bot = y;
                    }
            if (m.bot < m.top)
            {
                m.top = 0;
                m.bot = h - 1;
            }
        }
        SelectObject(dc, ob);
    }
    if (bm)
        DeleteObject(bm);
    SelectObject(dc, of);
    DeleteDC(dc);
    return m;
}

static void FreeMask(Mask *m)
{
    free(m->p);
    m->p = NULL;
    m->w = m->h = m->top = m->bot = 0;
}

static HFONT MkFont(int px, int weight, const wchar_t *name)
{
    return CreateFontW(-px, 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, name);
}

static void FreeFonts(void)
{
    if (g_fHead)
        DeleteObject(g_fHead);
    if (g_fCell)
        DeleteObject(g_fCell);
    if (g_fWk)
        DeleteObject(g_fWk);
    g_fHead = g_fCell = g_fWk = NULL;
}

static void RebuildFonts(void)
{
    FreeFonts();
    float sc = g_size / 100.0f;
    const wchar_t *name = PickFontName();
    g_fHead = MkFont(S(17 * sc), FW_SEMIBOLD, name);
    g_fCell = MkFont(S(14 * sc), FW_NORMAL, name);
    g_fWk = MkFont(S(11 * sc), FW_NORMAL, name);
}

/* ------------------------------------------------------------------ */
/* 描画プリミティブ (premultiplied BGRA ビットマップへ)                       */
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

static void DrawBg(float rad, float alpha)
{
    for (int y = 0; y < g_H; y++)
        for (int x = 0; x < g_W; x++)
        {
            float cov = Clamp01(0.5f - RRectDist(x + 0.5f, y + 0.5f, 0, 0, (float)g_W, (float)g_H, rad));
            if (cov > 0)
                BlendPx(x, y, 28, 28, 32, alpha * cov);
        }
}

/* ドックと同じ配色 (clock.c の kTh と同じ値): 塗り・枠線・光沢・発光 */
typedef struct
{
    float f0[4], f1[4];
    BOOL diag;
    float b0[4], b1[4];
    float bw, shine, glow, rad;
} CalTheme;

static const CalTheme kTh[3] = {
    /* ネオン */
    {{12, 10, 26, 0.86f}, {12, 10, 26, 0.86f}, TRUE, {255, 64, 200, 1.0f}, {64, 220, 255, 1.0f}, 1.6f, 0.05f, 0.30f, 16.0f},
    /* オーロラ */
    {{110, 90, 255, 0.62f}, {255, 110, 180, 0.62f}, TRUE, {255, 255, 255, 0.40f}, {255, 255, 255, 0.40f}, 1.0f, 0.18f, 0.0f, 20.0f},
    /* ノワール */
    {{6, 6, 7, 0.95f}, {14, 14, 15, 0.95f}, FALSE, {196, 164, 104, 0.35f}, {222, 190, 130, 0.85f}, 1.0f, 0.0f, 0.0f, 5.0f},
};

static void DrawThemeBg(const CalTheme *T, float rad)
{
    float dd = g_dpi * g_size / 100.0f, mul = g_opa / 78.0f;
    float bw = fmaxf(1.0f, T->bw * dd), gr = 10.0f * dd;
    for (int y = 0; y < g_H; y++)
        for (int x = 0; x < g_W; x++)
        {
            float px = x + 0.5f, py = y + 0.5f;
            float d = RRectDist(px, py, 0, 0, (float)g_W, (float)g_H, rad);
            float cov = Clamp01(0.5f - d);
            if (cov <= 0)
                continue;
            float t = T->diag ? Clamp01((px / g_W + py / g_H) * 0.5f) : Clamp01(py / g_H);
            float fa = Lerpf(T->f0[3], T->f1[3], t) * mul;
            if (fa > 1.0f)
                fa = 1.0f;
            BlendPx(x, y, Lerpf(T->f0[0], T->f1[0], t), Lerpf(T->f0[1], T->f1[1], t), Lerpf(T->f0[2], T->f1[2], t),
                    fa * cov);
            if (T->shine > 0 && py < g_H * 0.5f)
                BlendPx(x, y, 255, 255, 255, T->shine * (1.0f - py / (g_H * 0.5f)) * cov);
            float cr = Lerpf(T->b0[0], T->b1[0], t), cg = Lerpf(T->b0[1], T->b1[1], t),
                  cb = Lerpf(T->b0[2], T->b1[2], t), ca = Lerpf(T->b0[3], T->b1[3], t);
            if (T->glow > 0)
            {
                float k = Clamp01(1.0f + d / gr);
                BlendPx(x, y, cr, cg, cb, T->glow * k * k * cov);
            }
            float bd = Clamp01(0.5f - (fabsf(d + bw * 0.5f) - bw * 0.5f));
            if (bd > 0)
                BlendPx(x, y, cr, cg, cb, ca * bd);
        }
}

static float SegDist(float px, float py, float ax, float ay, float bx, float by)
{
    float vx = bx - ax, vy = by - ay, wx = px - ax, wy = py - ay;
    float len2 = vx * vx + vy * vy;
    float t = len2 > 1e-6f ? Clamp01((wx * vx + wy * vy) / len2) : 0.0f;
    float dx = px - (ax + vx * t), dy = py - (ay + vy * t);
    return sqrtf(dx * dx + dy * dy);
}

static void DrawSeg(float ax, float ay, float bx, float by, float th, const float *c, float a)
{
    int x0 = ClampI((int)floorf(fminf(ax, bx) - th - 1), 0, g_W), x1 = ClampI((int)ceilf(fmaxf(ax, bx) + th + 1), 0, g_W);
    int y0 = ClampI((int)floorf(fminf(ay, by) - th - 1), 0, g_H), y1 = ClampI((int)ceilf(fmaxf(ay, by) + th + 1), 0, g_H);
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++)
        {
            float cov = Clamp01(0.5f - (SegDist(x + 0.5f, y + 0.5f, ax, ay, bx, by) - th * 0.5f));
            if (cov > 0)
                BlendPx(x, y, c[0], c[1], c[2], cov * a);
        }
}

/* 塗りつぶしの円 (今日の印)。ring > 0 なら、その外側にもう1本の輪 (発光) を描く */
static void DrawDisc(float cx, float cy, float rad, const float *c, float a, float glowA)
{
    float R = rad + (glowA > 0 ? S(5) : 0);
    int x0 = ClampI((int)floorf(cx - R - 1), 0, g_W), x1 = ClampI((int)ceilf(cx + R + 1), 0, g_W);
    int y0 = ClampI((int)floorf(cy - R - 1), 0, g_H), y1 = ClampI((int)ceilf(cy + R + 1), 0, g_H);
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++)
        {
            float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
            float d = sqrtf(dx * dx + dy * dy) - rad;
            if (glowA > 0 && d > 0)
            {
                float k = Clamp01(1.0f - d / S(5));
                BlendPx(x, y, c[0], c[1], c[2], glowA * k * k);
            }
            float cov = Clamp01(0.5f - d);
            if (cov > 0)
                BlendPx(x, y, c[0], c[1], c[2], cov * a);
        }
}

/* 塗りつぶしの角丸四角 (色を付けた日の印) */
static void DrawRBox(float L, float T, float R, float B, float rad, const float *c, float a)
{
    int x0 = ClampI((int)floorf(L - 1), 0, g_W), x1 = ClampI((int)ceilf(R + 1), 0, g_W);
    int y0 = ClampI((int)floorf(T - 1), 0, g_H), y1 = ClampI((int)ceilf(B + 1), 0, g_H);
    float hx = (R - L) * 0.5f, hy = (B - T) * 0.5f, mx = (L + R) * 0.5f, my = (T + B) * 0.5f;
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++)
        {
            float qx = fabsf(x + 0.5f - mx) - (hx - rad), qy = fabsf(y + 0.5f - my) - (hy - rad);
            float ox = fmaxf(qx, 0.0f), oy = fmaxf(qy, 0.0f);
            float d = sqrtf(ox * ox + oy * oy) + fminf(fmaxf(qx, qy), 0.0f) - rad;
            float cov = Clamp01(0.5f - d);
            if (cov > 0)
                BlendPx(x, y, c[0], c[1], c[2], cov * a);
        }
}

static void BlitMask(const Mask *m, int dx, int dy, const float *c, float alpha)
{
    if (!m->p)
        return;
    for (int y = 0; y < m->h; y++)
    {
        int py = dy + y;
        if (py < 0 || py >= g_H)
            continue;
        for (int x = 0; x < m->w; x++)
        {
            int px = dx + x;
            if (px < 0 || px >= g_W)
                continue;
            uint8_t v = m->p[y * m->w + x];
            if (v)
                BlendPx(px, py, c[0], c[1], c[2], v / 255.0f * alpha);
        }
    }
}

/* 文字列を (cx, 文字の縦中心 cy) に中央そろえで描く。shadow: 背景のないデザイン用のうっすら影 */
static void DrawTextC(HFONT f, const wchar_t *s, float cx, float cy, const float *c, float a, BOOL shadow)
{
    Mask m = MakeMask(f, s, (int)wcslen(s));
    if (!m.p)
        return;
    int dx = (int)(cx - m.w * 0.5f + 0.5f), dy = (int)(cy - (m.top + m.bot) * 0.5f + 0.5f);
    if (shadow)
    {
        static const float k[3] = {0, 0, 0};
        BlitMask(&m, dx, dy + (int)fmaxf(1.0f, 1.5f * g_dpi), k, a * 0.35f);
    }
    BlitMask(&m, dx, dy, c, a);
    FreeMask(&m);
}

/* 背景のないデザインでも全面をつかめるように、ほぼ透明 (alpha=1) で全体を塗る */
static void HitFill(void)
{
    for (int i = 0; i < g_W * g_H; i++)
        g_bits[i] = 0x01000000u;
}

/* ------------------------------------------------------------------ */
/* 配色                                                                  */
/* ------------------------------------------------------------------ */
typedef struct
{
    float txt[3], sun[3], sat[3], todF[3], todT[3], head[3];
    float glow; /* 今日の丸の発光 (ネオン) */
} CalPal;

static const CalPal kPal[N_VAR] = {
    /* 0 カード */
    {{238, 238, 240}, {255, 122, 122}, {128, 178, 255}, {90, 160, 255}, {255, 255, 255}, {238, 238, 240}, 0},
    /* 1 背景なし(白) */
    {{255, 255, 255}, {255, 160, 160}, {170, 205, 255}, {255, 255, 255}, {30, 30, 34}, {255, 255, 255}, 0},
    /* 2 ネオン */
    {{228, 248, 255}, {255, 90, 210}, {90, 245, 255}, {255, 64, 200}, {255, 255, 255}, {228, 248, 255}, 0.45f},
    /* 3 オーロラ */
    {{255, 255, 255}, {255, 214, 232}, {214, 226, 255}, {255, 255, 255}, {110, 70, 230}, {255, 255, 255}, 0},
    /* 4 ノワール */
    {{240, 230, 210}, {226, 150, 130}, {188, 200, 216}, {222, 190, 130}, {8, 8, 9}, {222, 190, 130}, 0},
};

static const wchar_t *const kVarName[N_VAR] = {L"カード", L"背景なし (白)", L"ネオン", L"オーロラ", L"ノワール"};
static const wchar_t *const kWkName[7] = {L"日", L"月", L"火", L"水", L"木", L"金", L"土"};

/* ------------------------------------------------------------------ */
/* 寸法 / 描画                                                            */
/* ------------------------------------------------------------------ */
static void Metrics(int *pad, int *cw, int *ch, int *headH, int *wkH)
{
    float sc = g_size / 100.0f;
    *pad = S(14 * sc);
    *cw = S(36 * sc);
    *ch = S(30 * sc);
    *headH = S(34 * sc);
    *wkH = S(22 * sc);
}

static void CalcSize(int *w, int *h)
{
    int pad, cw, ch, hh, wh;
    Metrics(&pad, &cw, &ch, &hh, &wh);
    *w = 2 * pad + 7 * cw;
    *h = 2 * pad + hh + wh + 6 * ch; /* 月によって行数が変わっても大きさが変わらないよう、常に6週分 */
}

static int DateKey(void)
{
    SYSTEMTIME st;
    GetLocalTime(&st);
    return st.wYear * 10000 + st.wMonth * 100 + st.wDay;
}

/* 窓内の座標 (px, py) にある日付を返す。日付の欄の外なら FALSE (前月・翌月の日付も返す) */
static BOOL DayAt(int px, int py, int *oy, int *om, int *od)
{
    int pad, cw, ch, headH, wkH;
    Metrics(&pad, &cw, &ch, &headH, &wkH);
    int x0 = pad, gridTop = pad + headH + wkH;
    if (px < x0 || px >= x0 + 7 * cw || py < gridTop || py >= gridTop + 6 * ch)
        return FALSE;
    int i = ((py - gridTop) / ch) * 7 + (px - x0) / cw;
    int off = (DayOfWeek(g_viewY, g_viewM, 1) - g_ws + 7) % 7;
    int dim = DaysIn(g_viewY, g_viewM);
    int day = i - off + 1;
    if (day < 1)
    {
        *oy = g_viewM == 1 ? g_viewY - 1 : g_viewY;
        *om = g_viewM == 1 ? 12 : g_viewM - 1;
        *od = DaysIn(*oy, *om) + day;
    }
    else if (day > dim)
    {
        *oy = g_viewM == 12 ? g_viewY + 1 : g_viewY;
        *om = g_viewM == 12 ? 1 : g_viewM + 1;
        *od = day - dim;
    }
    else
    {
        *oy = g_viewY;
        *om = g_viewM;
        *od = day;
    }
    return TRUE;
}

/* メモの吹き出し (ツールチップ。マウスを重ねている間だけ出す) */
static void TipInfo(TOOLINFOW *ti)
{
    memset(ti, 0, sizeof(*ti));
    ti->cbSize = TTTOOLINFOW_V1_SIZE;
    ti->uFlags = TTF_TRACK | TTF_ABSOLUTE;
    ti->hwnd = g_hwnd;
    ti->uId = 1;
    ti->lpszText = g_tipText;
}

static void TipCreate(void)
{
    static BOOL icc;
    if (!icc)
    {
        INITCOMMONCONTROLSEX ic;
        ic.dwSize = sizeof(ic);
        ic.dwICC = ICC_WIN95_CLASSES;
        InitCommonControlsEx(&ic);
        icc = TRUE;
    }
    g_tipKey = 0;
    g_tip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, NULL, WS_POPUP | TTS_NOPREFIX | TTS_ALWAYSTIP, CW_USEDEFAULT,
                            CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, g_hwnd, NULL, g_hInst, NULL);
    if (!g_tip)
        return;
    TOOLINFOW ti;
    TipInfo(&ti);
    SendMessageW(g_tip, TTM_ADDTOOLW, 0, (LPARAM)&ti);
    SendMessageW(g_tip, TTM_SETMAXTIPWIDTH, 0, S(280));
}

static void TipHide(void)
{
    if (g_tip && g_tipKey)
    {
        TOOLINFOW ti;
        TipInfo(&ti);
        SendMessageW(g_tip, TTM_TRACKACTIVATE, FALSE, (LPARAM)&ti);
    }
    g_tipKey = 0;
}

static void HoverCheck(void)
{
    if (!g_hwnd || !g_tip)
        return;
    POINT pt;
    GetCursorPos(&pt);
    int key = 0, y = 0, m = 0, d = 0;
    const DayNote *n = NULL;
    if (!g_editing && WindowFromPoint(pt) == g_hwnd)
    {
        POINT c = pt;
        ScreenToClient(g_hwnd, &c);
        if (DayAt(c.x, c.y, &y, &m, &d))
        {
            key = y * 10000 + m * 100 + d;
            n = NoteGet(key);
        }
    }
    if (!n || !n->memo[0])
    {
        TipHide();
        return;
    }
    if (g_tipKey == key)
        return;
    _snwprintf(g_tipText, NOTE_MEMO_MAX + 40, L"%d月%d日\n%s", m, d, n->memo);
    g_tipText[NOTE_MEMO_MAX + 39] = 0;
    TOOLINFOW ti;
    TipInfo(&ti);
    SendMessageW(g_tip, TTM_UPDATETIPTEXTW, 0, (LPARAM)&ti);
    SendMessageW(g_tip, TTM_TRACKPOSITION, 0, MAKELPARAM(pt.x + S(14), pt.y + S(20)));
    SendMessageW(g_tip, TTM_TRACKACTIVATE, TRUE, (LPARAM)&ti);
    g_tipKey = key;
}

static void CalRender(void)
{
    if (!g_hwnd || !g_bits)
        return;
    memset(g_bits, 0, (size_t)g_W * g_H * 4);
    SYSTEMTIME now;
    GetLocalTime(&now);
    float sc = g_size / 100.0f;
    const CalPal *P = &kPal[g_var];
    BOOL plain = g_var == 1; /* 背景なし: 文字に影を付ける */

    if (g_var == 0)
        DrawBg(14.0f * g_dpi * sc, g_opa / 100.0f);
    else if (g_var == 1)
        HitFill();
    else
        DrawThemeBg(&kTh[g_var - 2], kTh[g_var - 2].rad * g_dpi * sc);

    int pad, cw, ch, headH, wkH;
    Metrics(&pad, &cw, &ch, &headH, &wkH);
    int x0 = pad, gridTop = pad + headH + wkH;

    /* ヘッダ: 前月 ‹ / 年月 / 翌月 › */
    wchar_t title[32];
    _snwprintf(title, 32, L"%d年%d月", g_viewY, g_viewM);
    title[31] = 0;
    float hy = pad + headH * 0.5f;
    DrawTextC(g_fHead, title, g_W * 0.5f, hy, P->head, 1.0f, plain);
    {
        float a = (float)S(5 * sc), th = fmaxf(1.5f, 2.0f * g_dpi * sc);
        float lx = x0 + cw * 0.5f, rx = g_W - pad - cw * 0.5f;
        DrawSeg(lx + a * 0.4f, hy - a, lx - a * 0.6f, hy, th, P->head, 0.85f);
        DrawSeg(lx - a * 0.6f, hy, lx + a * 0.4f, hy + a, th, P->head, 0.85f);
        DrawSeg(rx - a * 0.4f, hy - a, rx + a * 0.6f, hy, th, P->head, 0.85f);
        DrawSeg(rx + a * 0.6f, hy, rx - a * 0.4f, hy + a, th, P->head, 0.85f);
    }
    SetRect(&g_rPrev, x0, pad, x0 + cw, pad + headH);
    SetRect(&g_rNext, g_W - pad - cw, pad, g_W - pad, pad + headH);
    SetRect(&g_rTitle, x0 + cw, pad, g_W - pad - cw, pad + headH);

    /* 曜日 */
    for (int c = 0; c < 7; c++)
    {
        int wd = (g_ws + c) % 7;
        const float *col = wd == 0 ? P->sun : (wd == 6 ? P->sat : P->txt);
        DrawTextC(g_fWk, kWkName[wd], x0 + c * cw + cw * 0.5f, pad + headH + wkH * 0.5f, col, 0.78f, plain);
    }

    /* 日付 */
    int first = DayOfWeek(g_viewY, g_viewM, 1);
    int off = (first - g_ws + 7) % 7;
    int dim = DaysIn(g_viewY, g_viewM);
    int py = g_viewM == 1 ? g_viewY - 1 : g_viewY, pm = g_viewM == 1 ? 12 : g_viewM - 1;
    int pdim = DaysIn(py, pm);
    BOOL isNowMonth = g_viewY == now.wYear && g_viewM == now.wMonth;
    for (int i = 0; i < 42; i++)
    {
        int col = i % 7, row = i / 7;
        int day = i - off + 1;
        BOOL inMonth = day >= 1 && day <= dim;
        int shown = inMonth ? day : (day < 1 ? pdim + day : day - dim);
        float cx = x0 + col * cw + cw * 0.5f, cy = gridTop + row * ch + ch * 0.5f;
        int wd = (g_ws + col) % 7;
        const float *tc = P->txt;
        float a = 0.92f;
        if (!inMonth)
            a = 0.28f;
        else if (g_hol && HolidayName(g_viewY, g_viewM, day))
            tc = P->sun;
        else if (wd == 0)
            tc = P->sun;
        else if (wd == 6)
            tc = P->sat;
        BOOL isToday = inMonth && isNowMonth && day == now.wDay;
        {
            int ky = inMonth ? g_viewY : (day < 1 ? py : (g_viewM == 12 ? g_viewY + 1 : g_viewY));
            int km = inMonth ? g_viewM : (day < 1 ? pm : (g_viewM == 12 ? 1 : g_viewM + 1));
            const DayNote *nt = NoteGet(ky * 10000 + km * 100 + shown);
            if (nt && nt->col > 0)
            {
                float mg = (float)S(2 * sc);
                DrawRBox(cx - cw * 0.5f + mg, cy - ch * 0.5f + mg, cx + cw * 0.5f - mg, cy + ch * 0.5f - mg,
                         (float)S(7 * sc), kMark[nt->col - 1], inMonth ? 0.66f : 0.30f);
                if (!isToday)
                {
                    tc = kWhite;
                    a = inMonth ? 1.0f : 0.6f;
                }
            }
            if (nt && nt->memo[0]) /* メモのある日は、数字の下に小さな点 */
            {
                const float *dc = isToday ? P->todT : (nt->col > 0 ? kWhite : P->todF);
                DrawDisc(cx, cy + ch * 0.37f, fmaxf(1.4f, 1.8f * g_dpi * sc), dc, inMonth ? 0.95f : 0.4f, 0.0f);
            }
        }
        if (isToday)
        {
            float rad = fminf((float)cw, (float)ch) * 0.46f;
            DrawDisc(cx, cy, rad, P->todF, 0.95f, P->glow);
            tc = P->todT;
            a = 1.0f;
            wchar_t b[8];
            _snwprintf(b, 8, L"%d", shown);
            DrawTextC(g_fCell, b, cx, cy, tc, a, FALSE);
            continue;
        }
        wchar_t b[8];
        _snwprintf(b, 8, L"%d", shown);
        DrawTextC(g_fCell, b, cx, cy, tc, a, plain);
    }

    POINT src = {0, 0};
    SIZE sz = {g_W, g_H};
    BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(g_hwnd, NULL, NULL, &sz, g_dc, &src, 0, &bf, ULW_ALPHA);
}

static void GoToday(void)
{
    SYSTEMTIME st;
    GetLocalTime(&st);
    g_viewY = st.wYear;
    g_viewM = st.wMonth;
}

static void ShiftMonth(int d)
{
    g_viewM += d;
    while (g_viewM < 1)
    {
        g_viewM += 12;
        g_viewY--;
    }
    while (g_viewM > 12)
    {
        g_viewM -= 12;
        g_viewY++;
    }
    g_viewY = ClampI(g_viewY, 2000, 2099);
    CalRender();
}

/* ------------------------------------------------------------------ */
/* 最奥への配置: デスクトップ本体 (Progman / WorkerW) の直上                 */
/* ------------------------------------------------------------------ */
static BOOL ClassIs(HWND w, const wchar_t *name)
{
    wchar_t c[48];
    return GetClassNameW(w, c, 48) && wcscmp(c, name) == 0;
}

static BOOL IsDesktopHost(HWND w) { return ClassIs(w, L"Progman") || ClassIs(w, L"WorkerW"); }

/* 他のウィジェット (クラス名が Prom で始まる窓) は重なり順の判定で飛ばす */
static BOOL IsOurs(HWND w)
{
    wchar_t c[48];
    return GetClassNameW(w, c, 48) && wcsncmp(c, L"Prom", 4) == 0;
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
    if (!g_hwnd || AtDesktopLevel(g_hwnd))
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
    SetWindowPos(g_hwnd, after, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    g_placing = FALSE;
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
    return TRUE;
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
{
    POINT o = {0, 0};
    MONITORINFO mi;
    memset(&mi, 0, sizeof(mi));
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(MonitorFromPoint(o, MONITOR_DEFAULTTOPRIMARY), &mi);
    g_x = mi.rcWork.right - g_W - S(40); /* 右下 (時計は右上なので重ならない) */
    g_y = mi.rcWork.bottom - g_H - S(40);
}

static LRESULT CALLBACK CalProc(HWND h, UINT m, WPARAM w, LPARAM l);

static void CalCreate(void)
{
    if (g_hwnd || !g_on || !g_ready)
        return;
    RebuildFonts();
    CalcSize(&g_W, &g_H);
    if (g_x == POS_AUTO || g_y == POS_AUTO)
        AutoPos();
    ClampToWork();
    GoToday();
    g_hwnd = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_LAYERED, L"PromCalendarWnd", L"PromCalendar", WS_POPUP, g_x, g_y,
                             g_W, g_H, NULL, NULL, g_hInst, NULL);
    if (!g_hwnd)
        return;
    if (!MakeBuffers())
    {
        DestroyWindow(g_hwnd);
        return;
    }
    g_lastKey = DateKey();
    CalRender();
    ZPlace();
    ShowWindow(g_hwnd, SW_SHOWNOACTIVATE);
    ZPlace();
    SetTimer(g_hwnd, TIMER_TICK, 1000, NULL);
    SetTimer(g_hwnd, TIMER_Z, 1000, NULL);
    TipCreate();
    SetTimer(g_hwnd, TIMER_HOVER, 150, NULL);
}

static void CalDestroyWin(void)
{
    if (g_hwnd)
        DestroyWindow(g_hwnd);
    g_hwnd = NULL;
    g_tip = NULL;
    g_tipKey = 0;
    FreeBuffers();
}

/* 大きさが変わったとき: 窓の大きさごと作り直す (位置は左上を保つ) */
static void CalRelayout(void)
{
    if (!g_hwnd)
        return;
    FreeBuffers();
    RebuildFonts();
    CalcSize(&g_W, &g_H);
    SetWindowPos(g_hwnd, NULL, 0, 0, g_W, g_H, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    if (MakeBuffers())
        CalRender();
}

/* ------------------------------------------------------------------ */
/* 右クリックメニュー / ウィンドウ                                          */
/* ------------------------------------------------------------------ */
/* ------------------------------------------------------------------ */
/* この日の色・メモの編集ウィンドウ                                         */
/* ------------------------------------------------------------------ */
static BOOL InRect(const RECT *r, int x, int y); /* 下の CalProc の近くで定義 */

#define ID_EDIT 320
#define DB_DEL 20 /* ボタンの番号 (0〜8 は色の丸) */
#define DB_CANCEL 21
#define DB_SAVE 22
#define DLG_W 400 /* 編集ウィンドウの中身の大きさ (96dpi 基準) */
#define DLG_H 374

/* 配色はアプリ設定 (setting.c の PAL_LIGHT / PAL_DARK) と同じ値 */
typedef struct
{
    uint32_t bg, card, border, text, sub, accent, field, fieldHover, sep, danger;
} DlgPal;
static const DlgPal kDlgLight = {0xF3F4F7, 0xFFFFFF, 0xDFE3EA, 0x1B1D22, 0x6A707C, 0x3B6CF0, 0xF0F2F6, 0xE4E8EF, 0xECEEF3, 0xD13438};
static const DlgPal kDlgDark = {0x1C1D21, 0x27282D, 0x373940, 0xF2F3F5, 0x9CA1AD, 0x5B8CFF, 0x33353C, 0x3E414A, 0x31333A, 0xFF7B7B};

typedef struct
{
    int col;
    BOOL done, ok, del, dark;
    wchar_t title[48], sub[96];
    wchar_t memo[NOTE_MEMO_MAX + 1];
    const DlgPal *pal;
    HFONT fTitle, fBody, fSmall, fBtn;
    HWND edit;
    HBRUSH hbrField;
    HDC dc;
    HBITMAP bmp, oldBmp;
    uint32_t *bits;
    int w, h;
    RECT rSw[N_MARK + 1], rBtn[3], rField;
    int hover, press;
    BOOL tracking;
} EditCtx;

static void Cf(uint32_t c, float *o)
{
    o[0] = (float)((c >> 16) & 255);
    o[1] = (float)((c >> 8) & 255);
    o[2] = (float)(c & 255);
}

static uint32_t MixCol(uint32_t a, uint32_t b, float t)
{
    float r = ((a >> 16) & 255) * (1 - t) + ((b >> 16) & 255) * t;
    float g = ((a >> 8) & 255) * (1 - t) + ((b >> 8) & 255) * t;
    float bl = (a & 255) * (1 - t) + (b & 255) * t;
    return ((uint32_t)(r + 0.5f) << 16) | ((uint32_t)(g + 0.5f) << 8) | (uint32_t)(bl + 0.5f);
}

/* 角丸四角の枠線 (内側に太さ th) */
static void DrawRBoxStroke(float L, float T, float R, float B, float rad, float th, const float *c, float a)
{
    int x0 = ClampI((int)floorf(L - 1), 0, g_W), x1 = ClampI((int)ceilf(R + 1), 0, g_W);
    int y0 = ClampI((int)floorf(T - 1), 0, g_H), y1 = ClampI((int)ceilf(B + 1), 0, g_H);
    float hx = (R - L) * 0.5f, hy = (B - T) * 0.5f, mx = (L + R) * 0.5f, my = (T + B) * 0.5f;
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++)
        {
            float qx = fabsf(x + 0.5f - mx) - (hx - rad), qy = fabsf(y + 0.5f - my) - (hy - rad);
            float ox = fmaxf(qx, 0.0f), oy = fmaxf(qy, 0.0f);
            float d = sqrtf(ox * ox + oy * oy) + fminf(fmaxf(qx, qy), 0.0f) - rad;
            float cov = Clamp01(0.5f - fabsf(d + th * 0.5f) + th * 0.5f);
            if (cov > 0)
                BlendPx(x, y, c[0], c[1], c[2], cov * a);
        }
}

/* 円の輪 (選択中の色の印) */
static void DrawRing(float cx, float cy, float rad, float th, const float *c, float a)
{
    float R = rad + th;
    int x0 = ClampI((int)floorf(cx - R - 1), 0, g_W), x1 = ClampI((int)ceilf(cx + R + 1), 0, g_W);
    int y0 = ClampI((int)floorf(cy - R - 1), 0, g_H), y1 = ClampI((int)ceilf(cy + R + 1), 0, g_H);
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++)
        {
            float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
            float d = fabsf(sqrtf(dx * dx + dy * dy) - rad) - th * 0.5f;
            float cov = Clamp01(0.5f - d);
            if (cov > 0)
                BlendPx(x, y, c[0], c[1], c[2], cov * a);
        }
}

/* 左そろえ (x は左端) / 右そろえ (x は右端) の文字。cy は文字の縦中心 */
static void DrawTextL(HFONT f, const wchar_t *s, float x, float cy, const float *c, float a)
{
    Mask m = MakeMask(f, s, (int)wcslen(s));
    if (!m.p)
        return;
    BlitMask(&m, (int)(x + 0.5f) - 1, (int)(cy - (m.top + m.bot) * 0.5f + 0.5f), c, a);
    FreeMask(&m);
}

static void DrawTextR(HFONT f, const wchar_t *s, float x, float cy, const float *c, float a)
{
    Mask m = MakeMask(f, s, (int)wcslen(s));
    if (!m.p)
        return;
    BlitMask(&m, (int)(x + 0.5f) - m.w + 1, (int)(cy - (m.top + m.bot) * 0.5f + 0.5f), c, a);
    FreeMask(&m);
}

static void SetRectD(RECT *r, int x, int y, int w, int h) { SetRect(r, S((float)x), S((float)y), S((float)(x + w)), S((float)(y + h))); }

static void DlgLayout(EditCtx *c)
{
    for (int i = 0; i <= N_MARK; i++)
        SetRectD(&c->rSw[i], 34 + i * 36, 120, 32, 32);
    SetRectD(&c->rBtn[0], 20, 318, 112, 36);
    SetRectD(&c->rBtn[1], 180, 318, 96, 36);
    SetRectD(&c->rBtn[2], 284, 318, 96, 36);
    SetRectD(&c->rField, 36, 200, 328, 84);
}

static int DlgHit(const EditCtx *c, int x, int y)
{
    for (int i = 0; i <= N_MARK; i++)
        if (InRect(&c->rSw[i], x, y))
            return i;
    for (int i = 0; i < 3; i++)
        if (InRect(&c->rBtn[i], x, y))
            return DB_DEL + i;
    return -1;
}

static void DlgRender(EditCtx *c)
{
    if (!c->bits)
        return;
    uint32_t *sb = g_bits; /* 描画プリミティブは g_bits / g_W / g_H に描くので、この間だけ差し替える */
    int sw = g_W, sh = g_H;
    g_bits = c->bits;
    g_W = c->w;
    g_H = c->h;
    const DlgPal *P = c->pal;
    float cText[3], cSub[3], cAcc[3], cBorder[3], cCard[3], cField[3], cSep[3], cDanger[3];
    Cf(P->text, cText);
    Cf(P->sub, cSub);
    Cf(P->accent, cAcc);
    Cf(P->border, cBorder);
    Cf(P->card, cCard);
    Cf(P->field, cField);
    Cf(P->sep, cSep);
    Cf(P->danger, cDanger);
    uint32_t bgp = 0xFF000000u | P->bg;
    for (int i = 0; i < g_W * g_H; i++)
        g_bits[i] = bgp;
    float th1 = fmaxf(1.0f, g_dpi);

    /* 見出し */
    DrawTextL(c->fTitle, c->title, (float)S(24), (float)S(38), cText, 1.0f);
    DrawTextL(c->fSmall, c->sub, (float)S(24), (float)S(62), cSub, 1.0f);

    /* カード */
    DrawRBox((float)S(20), (float)S(84), (float)S(380), (float)S(298), (float)S(14), cCard, 1.0f);
    DrawRBoxStroke((float)S(20), (float)S(84), (float)S(380), (float)S(298), (float)S(14), th1, cBorder, 0.9f);

    DrawTextL(c->fSmall, L"色", (float)S(36), (float)S(104), cSub, 1.0f);
    for (int i = 0; i <= N_MARK; i++)
    {
        const RECT *r = &c->rSw[i];
        float cx = (r->left + r->right) * 0.5f, cy = (r->top + r->bottom) * 0.5f;
        float rad = (float)S(12.5f) + (c->hover == i ? (float)S(1.5f) : 0.0f);
        if (i == 0) /* 「なし」: 枠だけの丸に斜線 */
        {
            DrawDisc(cx, cy, rad, cField, 1.0f, 0.0f);
            DrawRing(cx, cy, rad - th1 * 0.5f, th1, cBorder, 1.0f);
            float k = rad * 0.55f;
            DrawSeg(cx - k, cy + k, cx + k, cy - k, fmaxf(1.5f, 1.8f * g_dpi), cDanger, 0.9f);
        }
        else
        {
            const float *mc = kMark[i - 1];
            DrawDisc(cx, cy, rad, mc, 1.0f, 0.0f);
            if (c->col == i) /* チェック */
            {
                float lum = 0.299f * mc[0] + 0.587f * mc[1] + 0.114f * mc[2];
                const float dark[3] = {30, 30, 34};
                const float *ck = lum > 190 ? dark : kWhite;
                float u = g_dpi, t2 = fmaxf(1.8f, 2.2f * g_dpi);
                DrawSeg(cx - 4.5f * u, cy + 0.2f * u, cx - 1.2f * u, cy + 3.6f * u, t2, ck, 1.0f);
                DrawSeg(cx - 1.2f * u, cy + 3.6f * u, cx + 4.8f * u, cy - 3.6f * u, t2, ck, 1.0f);
            }
        }
        if (c->col == i)
            DrawRing(cx, cy, (float)S(12.5f) + (float)S(3.5f), fmaxf(2.0f, 2.0f * g_dpi), cAcc, 1.0f);
    }

    DrawRBox((float)S(36), (float)S(166), (float)S(364), (float)S(166) + th1, 0.0f, cSep, 1.0f);

    /* メモ欄 */
    int len = c->edit ? GetWindowTextLengthW(c->edit) : 0;
    wchar_t cnt[24];
    _snwprintf(cnt, 24, L"%d / %d", len, NOTE_MEMO_MAX);
    cnt[23] = 0;
    DrawTextL(c->fSmall, L"メモ", (float)S(36), (float)S(184), cSub, 1.0f);
    DrawTextR(c->fSmall, cnt, (float)S(364), (float)S(184), len >= NOTE_MEMO_MAX ? cDanger : cSub, 1.0f);
    {
        BOOL focus = c->edit && GetFocus() == c->edit;
        const RECT *f = &c->rField;
        DrawRBox((float)f->left, (float)f->top, (float)f->right, (float)f->bottom, (float)S(10), cField, 1.0f);
        DrawRBoxStroke((float)f->left, (float)f->top, (float)f->right, (float)f->bottom, (float)S(10),
                       focus ? fmaxf(1.5f, 1.5f * g_dpi) : th1, focus ? cAcc : cBorder, focus ? 1.0f : 0.9f);
    }

    /* ボタン (アプリ設定のボタンと同じ見た目: 通常 / 注意(赤文字) / 主要(アクセント)) */
    static const wchar_t *const lb[3] = {L"この日を消す", L"キャンセル", L"保存"};
    for (int i = 0; i < 3; i++)
    {
        const RECT *r = &c->rBtn[i];
        BOOL hv = c->hover == DB_DEL + i;
        uint32_t fill = i == 2 ? (hv ? MixCol(P->accent, 0x000000, 0.14f) : P->accent) : (hv ? P->fieldHover : P->field);
        float cf[3], ct[3];
        Cf(fill, cf);
        if (i == 2)
            memcpy(ct, kWhite, sizeof(ct));
        else
            memcpy(ct, i == 0 ? cDanger : cText, sizeof(ct));
        DrawRBox((float)r->left, (float)r->top, (float)r->right, (float)r->bottom, (float)S(9), cf, 1.0f);
        if (i != 2)
            DrawRBoxStroke((float)r->left, (float)r->top, (float)r->right, (float)r->bottom, (float)S(9), th1, cBorder, 0.8f);
        DrawTextC(c->fBtn, lb[i], (r->left + r->right) * 0.5f, (r->top + r->bottom) * 0.5f, ct, 1.0f, FALSE);
    }
    g_bits = sb;
    g_W = sw;
    g_H = sh;
}

static void DlgRefresh(HWND h, EditCtx *c)
{
    DlgRender(c);
    InvalidateRect(h, NULL, FALSE);
}

static void DlgFire(HWND h, EditCtx *c, int id)
{
    if (id >= 0 && id <= N_MARK)
    {
        c->col = id;
        DlgRefresh(h, c);
        SetFocus(c->edit);
    }
    else if (id == DB_SAVE)
    {
        GetWindowTextW(c->edit, c->memo, NOTE_MEMO_MAX + 1);
        c->ok = TRUE;
        c->done = TRUE;
    }
    else if (id == DB_DEL)
    {
        c->del = TRUE;
        c->ok = TRUE;
        c->done = TRUE;
    }
    else if (id == DB_CANCEL)
        c->done = TRUE;
}

static LRESULT CALLBACK EditProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    EditCtx *c = (EditCtx *)GetWindowLongPtrW(h, GWLP_USERDATA);
    switch (m)
    {
    case WM_CREATE:
    {
        c = (EditCtx *)((CREATESTRUCTW *)l)->lpCreateParams;
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)c);
        c->w = S((float)DLG_W);
        c->h = S((float)DLG_H);
        c->hover = c->press = -1;
        HDC sdc = GetDC(NULL);
        c->dc = CreateCompatibleDC(sdc);
        ReleaseDC(NULL, sdc);
        BITMAPINFO bi;
        memset(&bi, 0, sizeof(bi));
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = c->w;
        bi.bmiHeader.biHeight = -c->h;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        c->bmp = CreateDIBSection(c->dc, &bi, DIB_RGB_COLORS, (void **)&c->bits, NULL, 0);
        if (!c->bmp || !c->bits)
            return -1;
        c->oldBmp = (HBITMAP)SelectObject(c->dc, c->bmp);
        c->hbrField = CreateSolidBrush(RGB((c->pal->field >> 16) & 255, (c->pal->field >> 8) & 255, c->pal->field & 255));
        DlgLayout(c);
        c->edit = CreateWindowExW(0, L"EDIT", c->memo, WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL, S(46), S(208), S(308),
                                  S(68), h, (HMENU)(INT_PTR)ID_EDIT, g_hInst, NULL);
        if (c->edit)
        {
            SendMessageW(c->edit, WM_SETFONT, (WPARAM)c->fBody, TRUE);
            SendMessageW(c->edit, EM_SETLIMITTEXT, NOTE_MEMO_MAX, 0);
        }
        DlgRender(c);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        if (c && c->dc)
            BitBlt(dc, ps.rcPaint.left, ps.rcPaint.top, ps.rcPaint.right - ps.rcPaint.left, ps.rcPaint.bottom - ps.rcPaint.top, c->dc,
                   ps.rcPaint.left, ps.rcPaint.top, SRCCOPY);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_CTLCOLOREDIT:
        if (c)
        {
            HDC dc = (HDC)w;
            SetTextColor(dc, RGB((c->pal->text >> 16) & 255, (c->pal->text >> 8) & 255, c->pal->text & 255));
            SetBkColor(dc, RGB((c->pal->field >> 16) & 255, (c->pal->field >> 8) & 255, c->pal->field & 255));
            return (LRESULT)c->hbrField;
        }
        break;
    case WM_COMMAND:
        if (c && LOWORD(w) == ID_EDIT && (HIWORD(w) == EN_CHANGE || HIWORD(w) == EN_SETFOCUS || HIWORD(w) == EN_KILLFOCUS))
            DlgRefresh(h, c);
        return 0;
    case WM_MOUSEMOVE:
        if (c)
        {
            int id = DlgHit(c, GET_X_LPARAM(l), GET_Y_LPARAM(l));
            if (!c->tracking)
            {
                TRACKMOUSEEVENT te = {sizeof(te), TME_LEAVE, h, 0};
                TrackMouseEvent(&te);
                c->tracking = TRUE;
            }
            if (id != c->hover)
            {
                c->hover = id;
                DlgRefresh(h, c);
            }
        }
        return 0;
    case WM_MOUSELEAVE:
        if (c)
        {
            c->tracking = FALSE;
            if (c->hover != -1)
            {
                c->hover = -1;
                DlgRefresh(h, c);
            }
        }
        return 0;
    case WM_SETCURSOR:
        if (c && LOWORD(l) == HTCLIENT)
        {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(h, &pt);
            if (DlgHit(c, pt.x, pt.y) >= 0)
            {
                SetCursor(LoadCursor(NULL, IDC_HAND));
                return TRUE;
            }
        }
        break;
    case WM_LBUTTONDOWN:
        if (c)
        {
            int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l);
            c->press = DlgHit(c, x, y);
            if (c->press >= 0)
                SetCapture(h);
            else if (InRect(&c->rField, x, y))
                SetFocus(c->edit);
        }
        return 0;
    case WM_LBUTTONUP:
        if (c)
        {
            int id = DlgHit(c, GET_X_LPARAM(l), GET_Y_LPARAM(l));
            if (GetCapture() == h)
                ReleaseCapture();
            if (id >= 0 && id == c->press)
                DlgFire(h, c, id);
            c->press = -1;
        }
        return 0;
    case WM_CLOSE:
        if (c)
            c->done = TRUE;
        return 0;
    case WM_DESTROY:
        if (c)
        {
            if (c->dc)
            {
                SelectObject(c->dc, c->oldBmp);
                DeleteDC(c->dc);
            }
            if (c->bmp)
                DeleteObject(c->bmp);
            if (c->hbrField)
                DeleteObject(c->hbrField);
            c->dc = NULL;
            c->bmp = NULL;
            c->hbrField = NULL;
            c->bits = NULL;
        }
        break;
    }
    return DefWindowProcW(h, m, w, l);
}

static HFONT DlgFont(int px, int weight, const wchar_t *face)
{
    return CreateFontW(-px, 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, face);
}

/* 編集ウィンドウを出して、閉じるまで待つ。保存 (または削除) なら TRUE */
static BOOL RunEditDialog(EditCtx *c)
{
    static BOOL reg;
    if (!reg)
    {
        WNDCLASSEXW wc;
        memset(&wc, 0, sizeof(wc));
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = EditProc;
        wc.hInstance = g_hInst;
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.lpszClassName = L"CalNoteEditWnd";
        RegisterClassExW(&wc);
        reg = TRUE;
    }
    /* フォントはアプリ設定と同じ (Windows のメッセージフォント) */
    NONCLIENTMETRICSW ncm;
    memset(&ncm, 0, sizeof(ncm));
    ncm.cbSize = sizeof(ncm);
    const wchar_t *face = L"Yu Gothic UI";
    if (SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0) && ncm.lfMessageFont.lfFaceName[0])
        face = ncm.lfMessageFont.lfFaceName;
    c->fTitle = DlgFont(S(21.0f), FW_BOLD, face);
    c->fBody = DlgFont(S(15.0f), FW_NORMAL, face);
    c->fSmall = DlgFont(S(12.0f), FW_NORMAL, face);
    c->fBtn = DlgFont(S(14.0f), FW_NORMAL, face);

    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN, ex = WS_EX_TOPMOST | WS_EX_TOOLWINDOW;
    RECT rc = {0, 0, S((float)DLG_W), S((float)DLG_H)};
    AdjustWindowRectEx(&rc, style, FALSE, ex);
    int ww = rc.right - rc.left, wh = rc.bottom - rc.top;
    MONITORINFO mi;
    memset(&mi, 0, sizeof(mi));
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTONEAREST), &mi);
    int x = (mi.rcWork.left + mi.rcWork.right - ww) / 2, y = (mi.rcWork.top + mi.rcWork.bottom - wh) / 2;
    HWND dlg = CreateWindowExW(ex, L"CalNoteEditWnd", L"メモ・色の編集", style, x, y, ww, wh, NULL, NULL, g_hInst, c);
    if (dlg)
    {
        BOOL dk = c->dark; /* タイトルバーもテーマに合わせる */
        DwmSetWindowAttribute(dlg, DWMWA_USE_IMMERSIVE_DARK_MODE, &dk, sizeof(dk));
        ShowWindow(dlg, SW_SHOW);
        SetForegroundWindow(dlg);
        SetFocus(c->edit);
        SendMessageW(c->edit, EM_SETSEL, 0, -1);
        MSG msg;
        while (!c->done)
        {
            BOOL r = GetMessageW(&msg, NULL, 0, 0);
            if (r <= 0)
            {
                if (r == 0)
                    PostQuitMessage((int)msg.wParam); /* アプリの終了要求は握りつぶさない */
                break;
            }
            if (msg.message == WM_KEYDOWN && (msg.hwnd == dlg || msg.hwnd == c->edit))
            {
                if (msg.wParam == VK_ESCAPE)
                {
                    c->done = TRUE;
                    continue;
                }
                if (msg.wParam == VK_RETURN && !(GetKeyState(VK_SHIFT) & 0x8000)) /* Enter で保存 (改行は入れない) */
                {
                    GetWindowTextW(c->edit, c->memo, NOTE_MEMO_MAX + 1);
                    c->ok = TRUE;
                    c->done = TRUE;
                    continue;
                }
                if (msg.wParam == 'A' && (GetKeyState(VK_CONTROL) & 0x8000) && msg.hwnd == c->edit)
                {
                    SendMessageW(c->edit, EM_SETSEL, 0, -1);
                    continue;
                }
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        DestroyWindow(dlg);
    }
    DeleteObject(c->fTitle);
    DeleteObject(c->fBody);
    DeleteObject(c->fSmall);
    DeleteObject(c->fBtn);
    return dlg ? c->ok : FALSE;
}

/* key (YYYYMMDD) の日の色・メモを編集する */
static void EditDay(int key)
{
    if (g_editing || key < 20000101 || key > 20991231)
        return;
    int y = key / 10000, m = key / 100 % 100, d = key % 100;
    const DayNote *n = NoteGet(key);
    EditCtx c;
    memset(&c, 0, sizeof(c));
    c.col = n ? n->col : 0;
    if (n)
        wcscpy(c.memo, n->memo);
    const wchar_t *hol = HolidayName(y, m, d);
    _snwprintf(c.title, 48, L"%d月%d日 (%s)", m, d, kWkName[DayOfWeek(y, m, d)]);
    c.title[47] = 0;
    _snwprintf(c.sub, 96, L"%d年%s%s", y, hol ? L"  ・  " : L"", hol ? hol : L"");
    c.sub[95] = 0;
    c.dark = Settings_IsDark();
    c.pal = c.dark ? &kDlgDark : &kDlgLight;
    TipHide();
    g_editing = TRUE;
    BOOL ok = RunEditDialog(&c);
    g_editing = FALSE;
    if (!ok)
        return;
    NoteSet(key, c.del ? 0 : c.col, c.del ? L"" : c.memo);
    TipHide();
    CalRender();
    Settings_RefreshCalendar();
}

static void ShowCalMenu(void)
{
    HMENU menu = CreatePopupMenu();
    int dayKey = 0;
    {
        POINT cp;
        GetCursorPos(&cp);
        ScreenToClient(g_hwnd, &cp);
        int dy, dm, dd;
        if (DayAt(cp.x, cp.y, &dy, &dm, &dd) && dy >= 2000 && dy <= 2099)
        {
            dayKey = dy * 10000 + dm * 100 + dd;
            const DayNote *dn = NoteGet(dayKey);
            wchar_t t[64];
            _snwprintf(t, 64, L"%d月%d日のメモ・色を編集…", dm, dd);
            t[63] = 0;
            AppendMenuW(menu, MF_STRING, MENU_EDIT, t);
            HMENU sub = CreatePopupMenu();
            int cur = dn ? dn->col : 0;
            AppendMenuW(sub, MF_STRING | (cur == 0 ? MF_CHECKED : 0), MENU_MARK, L"なし");
            for (int i = 0; i < N_MARK; i++)
                AppendMenuW(sub, MF_STRING | (cur == i + 1 ? MF_CHECKED : 0), MENU_MARK + 1 + i, kMarkName[i]);
            AppendMenuW(menu, MF_POPUP, (UINT_PTR)sub, L"この日に色を付ける");
            if (dn)
                AppendMenuW(menu, MF_STRING, MENU_NOTEDEL, L"この日の色・メモを消す");
            AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
        }
    }
    {
        HMENU sub = CreatePopupMenu();
        for (int i = 0; i < N_VAR; i++)
            AppendMenuW(sub, MF_STRING | (g_var == i ? MF_CHECKED : 0), MENU_VAR + i, kVarName[i]);
        AppendMenuW(menu, MF_POPUP, (UINT_PTR)sub, L"デザイン");
    }
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING | (g_ws == 0 ? MF_CHECKED : 0), MENU_WS_SUN, L"日曜日はじまり");
    AppendMenuW(menu, MF_STRING | (g_ws == 1 ? MF_CHECKED : 0), MENU_WS_MON, L"月曜日はじまり");
    AppendMenuW(menu, MF_STRING | (g_hol ? MF_CHECKED : 0), MENU_HOLIDAY, L"祝日を色分けする");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, MENU_TODAY, L"今月に戻る");
    AppendMenuW(menu, MF_STRING | (g_movable ? MF_CHECKED : 0), MENU_MOVABLE, L"ドラッグで移動できるようにする");
    AppendMenuW(menu, MF_STRING, MENU_HIDE, L"カレンダーを消す");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, MENU_SETTINGS, L"アプリ設定…");
    POINT pt;
    GetCursorPos(&pt);
    HWND h = g_hwnd;
    SetForegroundWindow(h);
    int cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, h, NULL);
    DestroyMenu(menu);
    PostMessageW(h, WM_NULL, 0, 0);
    if (dayKey && cmd == MENU_EDIT)
    {
        EditDay(dayKey);
        return;
    }
    if (dayKey && (cmd == MENU_NOTEDEL || (cmd >= MENU_MARK && cmd <= MENU_MARK + N_MARK)))
    {
        const DayNote *dn = NoteGet(dayKey);
        if (cmd == MENU_NOTEDEL)
            NoteSet(dayKey, 0, L"");
        else
            NoteSet(dayKey, cmd - MENU_MARK, dn ? dn->memo : L"");
        TipHide();
        CalRender();
        Settings_RefreshCalendar();
        return;
    }
    if (cmd >= MENU_VAR && cmd < MENU_VAR + N_VAR)
    {
        Calendar_SetVariant(cmd - MENU_VAR);
        Settings_RefreshCalendar();
        return;
    }
    switch (cmd)
    {
    case MENU_WS_SUN:
        Calendar_SetWeekStart(0);
        break;
    case MENU_WS_MON:
        Calendar_SetWeekStart(1);
        break;
    case MENU_HOLIDAY:
        Calendar_SetHolidays(!g_hol);
        break;
    case MENU_TODAY:
        GoToday();
        CalRender();
        return;
    case MENU_MOVABLE:
        Calendar_SetMovable(!g_movable);
        break;
    case MENU_HIDE:
        Calendar_SetEnabled(FALSE); /* 窓が破棄されるので、これ以降触らない */
        break;
    case MENU_SETTINGS:
        Settings_OpenPage(SETTINGS_PAGE_CALENDAR);
        return;
    default:
        return;
    }
    Settings_RefreshCalendar();
}

static BOOL InRect(const RECT *r, int x, int y) { return x >= r->left && x < r->right && y >= r->top && y < r->bottom; }

static LRESULT CALLBACK CalProc(HWND h, UINT m, WPARAM w, LPARAM l)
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
        /* ヘッダの ‹ › と年月だけはクリックできるように、ドラッグ移動の対象から外す */
        if (InRect(&g_rPrev, pt.x, pt.y) || InRect(&g_rNext, pt.x, pt.y) || InRect(&g_rTitle, pt.x, pt.y))
            return HTCLIENT;
        return HTCAPTION;
    }

    case WM_SETCURSOR:
        if (LOWORD(l) == HTCAPTION)
        {
            SetCursor(LoadCursor(NULL, IDC_SIZEALL));
            return TRUE;
        }
        {
            POINT pt;
            GetCursorPos(&pt);
            ScreenToClient(h, &pt);
            BOOL btn = InRect(&g_rPrev, pt.x, pt.y) || InRect(&g_rNext, pt.x, pt.y) || InRect(&g_rTitle, pt.x, pt.y);
            SetCursor(LoadCursor(NULL, btn ? IDC_HAND : IDC_ARROW));
        }
        return TRUE;

    case WM_LBUTTONDOWN:
    {
        int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l);
        if (InRect(&g_rPrev, x, y))
            ShiftMonth(-1);
        else if (InRect(&g_rNext, x, y))
            ShiftMonth(1);
        else if (InRect(&g_rTitle, x, y))
        {
            GoToday();
            CalRender();
        }
        return 0;
    }

    case WM_LBUTTONDBLCLK: /* ヘッダは素早い連打でも月を送れるように、日付はダブルクリックで編集 */
    {
        int x = GET_X_LPARAM(l), y = GET_Y_LPARAM(l), yy, mm, dd;
        if (InRect(&g_rPrev, x, y))
            ShiftMonth(-1);
        else if (InRect(&g_rNext, x, y))
            ShiftMonth(1);
        else if (InRect(&g_rTitle, x, y))
        {
            GoToday();
            CalRender();
        }
        else if (DayAt(x, y, &yy, &mm, &dd))
            EditDay(yy * 10000 + mm * 100 + dd);
        return 0;
    }

    case WM_NCLBUTTONDBLCLK: /* ドラッグ移動できる状態でも、日付のダブルクリックで編集 */
    {
        POINT pt;
        int yy, mm, dd;
        GetCursorPos(&pt);
        ScreenToClient(h, &pt);
        if (DayAt(pt.x, pt.y, &yy, &mm, &dd))
            EditDay(yy * 10000 + mm * 100 + dd);
        return 0;
    }

    case WM_MOUSEWHEEL:
        ShiftMonth(GET_WHEEL_DELTA_WPARAM(w) > 0 ? -1 : 1);
        return 0;

    case WM_EXITSIZEMOVE:
    { /* ドラッグ移動が終わったら位置を保存 */
        RECT rc;
        GetWindowRect(h, &rc);
        g_x = rc.left;
        g_y = rc.top;
        SaveCal();
        return 0;
    }

    case WM_TIMER:
        if (w == TIMER_TICK)
        {
            int k = DateKey();
            if (k != g_lastKey) /* 日付が変わったら今月に戻して描き直す */
            {
                g_lastKey = k;
                GoToday();
                CalRender();
            }
        }
        else if (w == TIMER_Z)
            ZPlace();
        else if (w == TIMER_HOVER)
            HoverCheck();
        return 0;

    case WM_NCRBUTTONDOWN:
        return 0;
    case WM_NCRBUTTONUP:
    case WM_RBUTTONUP:
    case WM_CONTEXTMENU:
        ShowCalMenu();
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_NCDESTROY:
        g_hwnd = NULL;
        g_tip = NULL;
        g_tipKey = 0;
        break;
    }
    return DefWindowProcW(h, m, w, l);
}

/* ------------------------------------------------------------------ */
/* 公開関数                                                              */
/* ------------------------------------------------------------------ */
BOOL Calendar_Enabled(void)
{
    EnsureLoaded();
    return g_on;
}

void Calendar_SetEnabled(BOOL on)
{
    EnsureLoaded();
    on = on ? TRUE : FALSE;
    if (on == g_on)
        return;
    g_on = on;
    SaveCal();
    if (!g_ready)
        return;
    if (on)
        CalCreate();
    else
        CalDestroyWin();
}

int Calendar_VariantCount(void) { return N_VAR; }

const wchar_t *Calendar_VariantName(int i) { return kVarName[ClampI(i, 0, N_VAR - 1)]; }

int Calendar_GetVariant(void)
{
    EnsureLoaded();
    return g_var;
}

void Calendar_SetVariant(int v)
{
    EnsureLoaded();
    v = ClampI(v, 0, N_VAR - 1);
    if (v == g_var)
        return;
    g_var = v;
    SaveCal();
    CalRender();
}

int Calendar_GetWeekStart(void)
{
    EnsureLoaded();
    return g_ws;
}

void Calendar_SetWeekStart(int ws)
{
    EnsureLoaded();
    ws = ClampI(ws, 0, 1);
    if (ws == g_ws)
        return;
    g_ws = ws;
    SaveCal();
    CalRender();
}

BOOL Calendar_GetHolidays(void)
{
    EnsureLoaded();
    return g_hol;
}

void Calendar_SetHolidays(BOOL on)
{
    EnsureLoaded();
    g_hol = on ? TRUE : FALSE;
    SaveCal();
    CalRender();
}

int Calendar_GetSize(void)
{
    EnsureLoaded();
    return g_size;
}

void Calendar_SetSize(int pct)
{
    EnsureLoaded();
    pct = ClampI(pct, 60, 200);
    if (pct == g_size)
        return;
    g_size = pct;
    SaveCal();
    CalRelayout();
}

int Calendar_GetOpacity(void)
{
    EnsureLoaded();
    return g_opa;
}

void Calendar_SetOpacity(int pct)
{
    EnsureLoaded();
    pct = ClampI(pct, 30, 100);
    if (pct == g_opa)
        return;
    g_opa = pct;
    SaveCal();
    CalRender();
}

BOOL Calendar_Movable(void)
{
    EnsureLoaded();
    return g_movable;
}

void Calendar_SetMovable(BOOL on)
{
    EnsureLoaded();
    g_movable = on ? TRUE : FALSE;
    SaveCal();
}

void Calendar_ResetPosition(void)
{
    EnsureLoaded();
    g_x = g_y = POS_AUTO;
    if (g_hwnd)
    {
        AutoPos();
        ClampToWork();
        SetWindowPos(g_hwnd, NULL, g_x, g_y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
    SaveCal();
}

int Calendar_NoteCount(void)
{
    EnsureLoaded();
    return g_nNotes;
}

void Calendar_ClearNotes(void)
{
    EnsureLoaded();
    g_nNotes = 0;
    NotesSave();
    TipHide();
    CalRender();
}

void Calendar_Init(HINSTANCE hInst)
{
    g_hInst = hInst;
    HDC scr = GetDC(NULL);
    g_dpi = GetDeviceCaps(scr, LOGPIXELSX) / 96.0f;
    ReleaseDC(NULL, scr);
    EnsureLoaded();
    g_mdc = CreateCompatibleDC(NULL);

    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = CalProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = L"PromCalendarWnd";
    RegisterClassExW(&wc);

    g_ready = TRUE;
    CalCreate();
    if (g_hwnd)
        SaveCal(); /* 自動配置した位置を記録 */
}

void Calendar_Shutdown(void)
{
    g_ready = FALSE;
    CalDestroyWin();
    FreeFonts();
    if (g_mdc)
        DeleteDC(g_mdc);
    g_mdc = NULL;
}