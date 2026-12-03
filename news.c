/*
 * news.c - PromDock のデスクトップ ニュースウィジェット (weather.c と同じ方式)
 *
 *   【第2段階】 第1段階 + 設定ページ:
 *     - 配信元を選べる (Google ニュース / Yahoo!ニュース / BBC / Guardian など。news.ini に自分の RSS も追加可) ※RSS を WinHTTP で別スレッド取得 (APIキー不要)
 *     - 見出しの件数 (3 / 5 / 7 / 10件)・大きさ・背景の濃さ
 *     - 15分ごとに自動更新 (失敗したら2分後に再試行)
 *     - ドラッグ移動 (ロック可)・位置のリセット・右クリックメニュー
 *   【第3段階】 見出しのクリックで記事を (既定のブラウザで) 開く / サムネイル画像
 *     - RSS の media:thumbnail / media:content / enclosure / 本文中の <img> から画像を探して表示 (WIC で読み込み)
 *       ※ 画像が付いていない配信元 (Google ニュース / Yahoo!ニュース など) は、これまで通り文字だけ
 *     - 見出しにマウスを乗せると薄くハイライト + 指カーソル
 *   【まだやらないこと】 デザイン違い / ディスクへのキャッシュ
 *
 *   news.ini (exe と同じフォルダ)
 *       [News]
 *       enabled=0
 *       source=0     (配信元の番号)
 *       count=1      (0:3件 1:5件 2:7件 3:10件)
 *       size=100     (%)
 *       opacity=78   (%)
 *       movable=1
 *       thumbnails=1 (サムネイル画像を出す)
 *       thumb_shape=0 (サムネイルの形 0:角丸 1:円 2:四角 3:スクイークル 4:六角形 5:横長)
 *       card_style=0 (カードの形 0:角丸 1:大きい角丸 2:四角 3:面取り 4:リーフ 5:枠線のみ 6:左アクセント 7:ヘッダ帯 8:ネオン 9:オーロラ 10:ノワール。8〜10 はドックと同じ配色)
 *       x=...  y=...
 *       custom_name=好きな名前       (任意) 自分で足す配信元の名前
 *       custom_url=https://.../rss   (任意) 自分で足す RSS の URL (https のみ)。一覧の最後に出る
 *
 * 外部 (promdock.c / setting.c) から呼ぶ関数:
 *     News_Init(hInst) / News_Shutdown()
 *     News_Enabled / _SetEnabled
 *     News_SourceCount / _SourceName / _GetSource / _SetSource
 *     News_GetCountIdx / _SetCountIdx
 *     News_GetSize / _SetSize, _GetOpacity / _SetOpacity
 *     News_Movable / _SetMovable / _ResetPosition
 *     News_GetThumbs / _SetThumbs, News_ThumbShapeCount / _ThumbShapeName / _GetThumbShape / _SetThumbShape
 *     News_CardStyleCount / _CardStyleName / _GetCardStyle / _SetCardStyle
 *     News_Refresh / News_Status
 *   ※ Settings_Init() は News_Init() より先に走るので、設定の変更は初期化前に呼ばれても安全。
 */
#define _CRT_SECURE_NO_WARNINGS
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include <windows.h>
#include <objbase.h>
#include <shellapi.h>
#include <wincodec.h>
#include <winhttp.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "windowscodecs.lib")
#endif

/* setting.c */
void Settings_RefreshNews(void);
void Settings_OpenPage(int page); /* 12: ニュースのページ */

void News_Init(HINSTANCE hInst);
void News_Shutdown(void);
BOOL News_Enabled(void);
void News_SetEnabled(BOOL on);
int News_SourceCount(void);
const wchar_t *News_SourceName(int i);
int News_GetSource(void);
void News_SetSource(int i);
int News_GetCountIdx(void);
void News_SetCountIdx(int i);
int News_GetSize(void);
void News_SetSize(int pct);
int News_GetOpacity(void);
void News_SetOpacity(int pct);
BOOL News_Movable(void);
void News_SetMovable(BOOL on);
void News_ResetPosition(void);
void News_Refresh(void);
void News_Status(wchar_t *out, int cch);
BOOL News_GetThumbs(void);
void News_SetThumbs(BOOL on);
int News_ThumbShapeCount(void);
const wchar_t *News_ThumbShapeName(int i);
int News_GetThumbShape(void);
void News_SetThumbShape(int i);
int News_CardStyleCount(void);
const wchar_t *News_CardStyleName(int i);
int News_GetCardStyle(void);
void News_SetCardStyle(int i);

/* ---- 配信元 (RSS)。足したいときはここに1行足すだけ ---- */
typedef struct
{
    const wchar_t *name, *host, *path;
} Source;

static const Source kSrc[] = {
    {L"Google ニュース (日本)", L"news.google.com", L"/rss?hl=ja&gl=JP&ceid=JP:ja"},
    {L"Yahoo!ニュース", L"news.yahoo.co.jp", L"/rss/topics/top-picks.xml"},
    {L"BBC ニュース (日本語)", L"feeds.bbci.co.uk", L"/japanese/rss.xml"},
    {L"BBC News (English)", L"feeds.bbci.co.uk", L"/news/rss.xml"},
    {L"The Guardian", L"www.theguardian.com", L"/world/rss"},
    {L"Al Jazeera", L"www.aljazeera.com", L"/xml/rss/all.xml"},
    {L"The New York Times", L"rss.nytimes.com", L"/services/xml/rss/nyt/World.xml"},
    {L"はてなブックマーク 人気", L"b.hatena.ne.jp", L"/hotentry.rss"},
};
#define N_SRC ((int)(sizeof(kSrc) / sizeof(kSrc[0])))

static const int kCounts[] = {3, 5, 7, 10};
#define N_COUNTS 4

#define MAX_ITEMS 10
#define TITLE_LEN 120
#define LINK_LEN 512
#define IMG_LEN 512
#define TH_PX 128 /* サムネイルを保持する大きさ (正方形)。表示時に縮小 */
#define TH_MAXBYTES (2 * 1024 * 1024)
#define TIMER_Z 2
#define TIMER_FETCH 3
#define TIMER_HOVER 4
#define WM_NEWS (WM_APP + 7)
#define WM_NEWSTHUMB (WM_APP + 8)
#define POS_AUTO 0x7fffffff
#define FETCH_OK_MS (15 * 60 * 1000)
#define FETCH_RETRY_MS (2 * 60 * 1000)
#define MENU_REFRESH 1
#define MENU_MOVABLE 2
#define MENU_HIDE 3
#define MENU_SETTINGS 4
#define MENU_THUMBS 5
#define MENU_SHAPE0 100
#define MENU_CARD0 200

/* カード (ウィジェット全体) の形とデザイン。足したいときは名前を足して DrawCard に分岐を足す */
static const wchar_t *const kCardName[] = {L"角丸", L"大きい角丸", L"四角", L"面取り",
                                           L"リーフ", L"枠線のみ", L"左アクセント", L"ヘッダ帯",
                                           L"ネオン", L"オーロラ", L"ノワール"};
#define N_CARDS ((int)(sizeof(kCardName) / sizeof(kCardName[0])))

/* サムネイルの形。足したいときは名前を足して ShapeDist / ThumbDims に分岐を足す */
static const wchar_t *const kShapeName[] = {L"角丸", L"円", L"四角", L"スクイークル", L"六角形", L"横長 (角丸)"};
#define N_SHAPES ((int)(sizeof(kShapeName) / sizeof(kShapeName[0])))
#define SHAPE_WIDE 5

static const wchar_t *const kFonts[] = {L"Hiragino Maru Gothic ProN", L"ヒラギノ丸ゴシック ProN", L"Kosugi Maru",
                                        L"M PLUS Rounded 1c", L"Yu Gothic UI", L"Meiryo UI", L"Segoe UI"};

typedef struct
{
    int n;
    wchar_t title[MAX_ITEMS][TITLE_LEN];
    wchar_t link[MAX_ITEMS][LINK_LEN]; /* 記事の URL (http / https のみ。空なら開けない) */
    wchar_t img[MAX_ITEMS][IMG_LEN];   /* サムネイル画像の URL (空なら画像なし) */
} NewsData;

typedef struct
{
    HWND hwnd;
    int ver;
    int n;
    int idx[MAX_ITEMS];
    wchar_t url[MAX_ITEMS][IMG_LEN];
} ThumbReq;

typedef struct
{
    int ver, idx;
    uint32_t px[TH_PX * TH_PX]; /* premultiplied BGRA。短い辺を合わせて中央を正方形に切り抜いたもの */
} ThumbRes;

typedef struct
{
    HWND hwnd;
    int gen;
    wchar_t host[256], path[1024];
} FetchReq;

typedef struct
{
    int gen;
    BOOL ok;
    NewsData d;
} FetchRes;

static HINSTANCE g_hInst;
static BOOL g_ready, g_loaded, g_on, g_movable = TRUE, g_placing, g_failed, g_fetching;
static int g_src, g_cnt = 1, g_size = 100, g_opa = 78;
static int g_x = POS_AUTO, g_y = POS_AUTO, g_W, g_H, g_gen;
static float g_dpi = 1.0f;
static wchar_t g_ini[MAX_PATH];
static HWND g_hwnd;
static HDC g_dc;
static HBITMAP g_dib, g_old;
static uint32_t *g_bits;
static HFONT g_fMid, g_fSm;
static NewsData g_data;
static wchar_t g_upd[8];
static BOOL g_thumbs = TRUE, g_thumbMode;
static int g_shape, g_card;
static int g_hover = -1, g_downRow = -1, g_ver; /* g_ver: 今の見出しデータの世代 (古いサムネイルを捨てる) */
static ThumbRes *g_th[MAX_ITEMS];

static int ClampI(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static float Clamp01(float x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }
static float U(float v) { return v * g_dpi * g_size / 100.0f; } /* 大きさ(%) を反映した 論理px -> デバイスpx */
static int Ui(float v) { return (int)(U(v) + 0.5f); }
static int S(float v) { return (int)(v * g_dpi + 0.5f); }

/* 記事の URL として開いてよいのは http / https だけ (RSS は外部から来る文字列なので) */
static BOOL LinkOk(const wchar_t *u) { return _wcsnicmp(u, L"http://", 7) == 0 || _wcsnicmp(u, L"https://", 8) == 0; }
static int ShownRows(void) { return ClampI(g_data.n, 0, kCounts[g_cnt]); }

/* 自分で足す配信元 (news.ini の custom_url) */
static BOOL g_cust;
static wchar_t g_cUrl[1024], g_cName[48], g_cHost[256], g_cPath[1024];

/* http(s)://host/path?query を host / path?query / ポート / https か に分ける。httpsOnly なら https の 443 番だけ */
static BOOL ParseUrlEx(const wchar_t *url, wchar_t *host, int hc, wchar_t *path, int pc, WORD *port, BOOL *secure,
                       BOOL httpsOnly)
{
    URL_COMPONENTS uc;
    memset(&uc, 0, sizeof(uc));
    uc.dwStructSize = sizeof(uc);
    uc.dwHostNameLength = (DWORD)-1;
    uc.dwUrlPathLength = (DWORD)-1;
    uc.dwExtraInfoLength = (DWORD)-1;
    if (!WinHttpCrackUrl(url, 0, 0, &uc))
        return FALSE;
    if (uc.nScheme != INTERNET_SCHEME_HTTPS && !(!httpsOnly && uc.nScheme == INTERNET_SCHEME_HTTP))
        return FALSE;
    if (httpsOnly && uc.nPort != 443)
        return FALSE;
    if (port)
        *port = uc.nPort;
    if (secure)
        *secure = uc.nScheme == INTERNET_SCHEME_HTTPS;
    if (uc.dwHostNameLength == 0 || (int)uc.dwHostNameLength >= hc || (int)(uc.dwUrlPathLength + uc.dwExtraInfoLength) >= pc - 1)
        return FALSE;
    wcsncpy(host, uc.lpszHostName, uc.dwHostNameLength);
    host[uc.dwHostNameLength] = 0;
    path[0] = 0;
    if (uc.dwUrlPathLength)
        wcsncat(path, uc.lpszUrlPath, uc.dwUrlPathLength);
    else
        wcscpy(path, L"/");
    if (uc.dwExtraInfoLength)
        wcsncat(path, uc.lpszExtraInfo, uc.dwExtraInfoLength);
    return TRUE;
}

static BOOL ParseUrl(const wchar_t *url, wchar_t *host, int hc, wchar_t *path, int pc)
{
    return ParseUrlEx(url, host, hc, path, pc, NULL, NULL, TRUE);
}

static int SrcCount(void) { return N_SRC + (g_cust ? 1 : 0); }

static void SrcGet(int i, const wchar_t **name, const wchar_t **host, const wchar_t **path)
{
    if (i >= 0 && i < N_SRC)
    {
        *name = kSrc[i].name;
        *host = kSrc[i].host;
        *path = kSrc[i].path;
    }
    else if (g_cust)
    {
        *name = g_cName[0] ? g_cName : L"カスタム";
        *host = g_cHost;
        *path = g_cPath;
    }
    else
    {
        *name = kSrc[0].name;
        *host = kSrc[0].host;
        *path = kSrc[0].path;
    }
}

static const wchar_t *SrcName(int i)
{
    const wchar_t *n, *h, *p;
    SrcGet(i, &n, &h, &p);
    return n;
}

/* ------------------------------------------------------------------ */
/* 保存 / 読み込み (news.ini)                                             */
/* ------------------------------------------------------------------ */
static void WInt(const wchar_t *key, int v)
{
    wchar_t t[24];
    _snwprintf(t, 24, L"%d", v);
    t[23] = 0;
    WritePrivateProfileStringW(L"News", key, t, g_ini);
}

static void SaveNews(void)
{
    WInt(L"enabled", g_on);
    WInt(L"source", g_src);
    WInt(L"count", g_cnt);
    WInt(L"size", g_size);
    WInt(L"opacity", g_opa);
    WInt(L"movable", g_movable);
    WInt(L"thumbnails", g_thumbs);
    WInt(L"thumb_shape", g_shape);
    WInt(L"card_style", g_card);
    WInt(L"x", g_x);
    WInt(L"y", g_y);
    WritePrivateProfileStringW(L"News", L"custom_name", g_cName, g_ini);
    WritePrivateProfileStringW(L"News", L"custom_url", g_cUrl, g_ini); /* 空でも書いて、場所を分かりやすくする */
}

static void EnsureLoaded(void)
{
    if (g_loaded)
        return;
    g_loaded = TRUE;
    HDC dc = GetDC(NULL);
    g_dpi = GetDeviceCaps(dc, LOGPIXELSX) / 96.0f;
    ReleaseDC(NULL, dc);
    GetModuleFileNameW(NULL, g_ini, MAX_PATH);
    wchar_t *slash = wcsrchr(g_ini, L'\\');
    if (slash)
        wcscpy(slash + 1, L"news.ini");
    else
        wcscpy(g_ini, L"news.ini");
    g_on = GetPrivateProfileIntW(L"News", L"enabled", 0, g_ini) != 0;
    GetPrivateProfileStringW(L"News", L"custom_url", L"", g_cUrl, 1024, g_ini);
    GetPrivateProfileStringW(L"News", L"custom_name", L"カスタム", g_cName, 48, g_ini);
    g_cust = g_cUrl[0] && ParseUrl(g_cUrl, g_cHost, 256, g_cPath, 1024);
    g_src = ClampI((int)GetPrivateProfileIntW(L"News", L"source", 0, g_ini), 0, SrcCount() - 1);
    g_cnt = ClampI((int)GetPrivateProfileIntW(L"News", L"count", 1, g_ini), 0, N_COUNTS - 1);
    g_size = ClampI((int)GetPrivateProfileIntW(L"News", L"size", 100, g_ini), 60, 200);
    g_opa = ClampI((int)GetPrivateProfileIntW(L"News", L"opacity", 78, g_ini), 30, 100);
    g_movable = GetPrivateProfileIntW(L"News", L"movable", 1, g_ini) != 0;
    g_thumbs = GetPrivateProfileIntW(L"News", L"thumbnails", 1, g_ini) != 0;
    g_shape = ClampI((int)GetPrivateProfileIntW(L"News", L"thumb_shape", 0, g_ini), 0, N_SHAPES - 1);
    g_card = ClampI((int)GetPrivateProfileIntW(L"News", L"card_style", 0, g_ini), 0, N_CARDS - 1);
    g_x = (int)GetPrivateProfileIntW(L"News", L"x", POS_AUTO, g_ini);
    g_y = (int)GetPrivateProfileIntW(L"News", L"y", POS_AUTO, g_ini);
}

/* ------------------------------------------------------------------ */
/* 取得 (WinHTTP)  ※ weather.c の HttpGet と同じ                          */
/* ------------------------------------------------------------------ */
static BOOL HttpGetEx(const wchar_t *host, WORD port, BOOL secure, const wchar_t *path, size_t maxBytes, char **out,
                      size_t *outLen)
{
    BOOL ok = FALSE;
    char *buf = NULL;
    size_t len = 0, cap = 0;
    HINTERNET s = WinHttpOpen(L"PromDock/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME,
                              WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s)
        return FALSE;
    WinHttpSetTimeouts(s, 5000, 5000, 8000, 10000);
    HINTERNET c = WinHttpConnect(s, host, port, 0);
    HINTERNET r = c ? WinHttpOpenRequest(c, L"GET", path, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                         secure ? WINHTTP_FLAG_SECURE : 0)
                    : NULL;
    if (r && WinHttpSendRequest(r, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
        WinHttpReceiveResponse(r, NULL))
    {
        DWORD code = 0, sz = sizeof(code);
        if (WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                WINHTTP_HEADER_NAME_BY_INDEX, &code, &sz, WINHTTP_NO_HEADER_INDEX) &&
            code == 200)
        {
            ok = TRUE;
            for (;;)
            {
                DWORD avail = 0, got = 0;
                if (!WinHttpQueryDataAvailable(r, &avail) || avail == 0)
                    break;
                if (len + avail > maxBytes)
                {
                    ok = FALSE;
                    break;
                }
                if (len + avail + 1 > cap)
                {
                    size_t nc = (len + avail + 1) * 2;
                    if (nc > maxBytes + 1)
                        nc = maxBytes + 1;
                    char *nb = (char *)realloc(buf, nc);
                    if (!nb)
                    {
                        ok = FALSE;
                        break;
                    }
                    buf = nb;
                    cap = nc;
                }
                if (!WinHttpReadData(r, buf + len, avail, &got) || got == 0)
                {
                    ok = FALSE;
                    break;
                }
                len += got;
            }
        }
    }
    if (r)
        WinHttpCloseHandle(r);
    if (c)
        WinHttpCloseHandle(c);
    WinHttpCloseHandle(s);
    if (!ok || !buf)
    {
        free(buf);
        return FALSE;
    }
    buf[len] = 0;
    *out = buf;
    if (outLen)
        *outLen = len;
    return TRUE;
}

static BOOL HttpGet(const wchar_t *host, const wchar_t *path, char **out)
{
    return HttpGetEx(host, INTERNET_DEFAULT_HTTPS_PORT, TRUE, path, 1024 * 1024, out, NULL);
}

/* ------------------------------------------------------------------ */
/* RSS の解析 (<item> の <title> だけを素朴に取り出す)                       */
/* ------------------------------------------------------------------ */
static void PutUtf8(char *tmp, int *n, int max, unsigned cp)
{
    if (cp < 0x80 && *n < max - 1)
        tmp[(*n)++] = (char)cp;
    else if (cp < 0x800 && *n < max - 2)
    {
        tmp[(*n)++] = (char)(0xC0 | (cp >> 6));
        tmp[(*n)++] = (char)(0x80 | (cp & 0x3F));
    }
    else if (cp < 0x10000 && *n < max - 3)
    {
        tmp[(*n)++] = (char)(0xE0 | (cp >> 12));
        tmp[(*n)++] = (char)(0x80 | ((cp >> 6) & 0x3F));
        tmp[(*n)++] = (char)(0x80 | (cp & 0x3F));
    }
    else if (cp < 0x110000 && *n < max - 4)
    {
        tmp[(*n)++] = (char)(0xF0 | (cp >> 18));
        tmp[(*n)++] = (char)(0x80 | ((cp >> 12) & 0x3F));
        tmp[(*n)++] = (char)(0x80 | ((cp >> 6) & 0x3F));
        tmp[(*n)++] = (char)(0x80 | (cp & 0x3F));
    }
}

/* UTF-8 の [s, e) を wchar に変換して out へ。<![CDATA[ ]]> と &amp; &#39; などを展開。
 * cch に収まらないとき: cutOk なら末尾を切る (見出し) / そうでなければ空にする (URL は切ると壊れるので) */
static void DecodeText(const char *s, const char *e, wchar_t *out, int cch, BOOL cutOk)
{
    char tmp[4096];
    wchar_t w[2048];
    int n = 0;
    while (s < e && (*s == ' ' || *s == '\r' || *s == '\n' || *s == '\t'))
        s++;
    if (e - s >= 9 && strncmp(s, "<![CDATA[", 9) == 0)
    {
        s += 9;
        const char *t = s;
        while (t + 2 < e && strncmp(t, "]]>", 3) != 0)
            t++;
        e = (t + 2 < e) ? t : e;
    }
    while (s < e && n < (int)sizeof(tmp) - 5)
    {
        if (*s == '&')
        {
            static const struct
            {
                const char *k;
                char c;
            } ent[] = {{"&amp;", '&'}, {"&lt;", '<'}, {"&gt;", '>'}, {"&quot;", '"'}, {"&apos;", '\''}, {"&#39;", '\''}, {"&nbsp;", ' '}};
            BOOL hit = FALSE;
            for (int i = 0; i < 7; i++)
            {
                size_t L = strlen(ent[i].k);
                if ((size_t)(e - s) >= L && strncmp(s, ent[i].k, L) == 0)
                {
                    tmp[n++] = ent[i].c;
                    s += L;
                    hit = TRUE;
                    break;
                }
            }
            if (!hit && e - s >= 4 && s[1] == '#') /* &#1234; / &#x1F600; */
            {
                const char *q = s + 2;
                int base = 10;
                if (*q == 'x' || *q == 'X')
                {
                    base = 16;
                    q++;
                }
                unsigned cp = 0;
                int digits = 0;
                while (q < e && digits < 8)
                {
                    int d = (*q >= '0' && *q <= '9')                 ? *q - '0'
                            : (base == 16 && *q >= 'a' && *q <= 'f') ? *q - 'a' + 10
                            : (base == 16 && *q >= 'A' && *q <= 'F') ? *q - 'A' + 10
                                                                     : -1;
                    if (d < 0)
                        break;
                    cp = cp * base + d;
                    q++;
                    digits++;
                }
                if (digits > 0 && q < e && *q == ';' && cp > 0)
                {
                    PutUtf8(tmp, &n, (int)sizeof(tmp), cp);
                    s = q + 1;
                    hit = TRUE;
                }
            }
            if (hit)
                continue;
        }
        char c = *s++;
        if (c == '\r' || c == '\n' || c == '\t')
            c = ' ';
        tmp[n++] = c;
    }
    tmp[n] = 0;
    int wn = MultiByteToWideChar(CP_UTF8, 0, tmp, -1, w, 2048);
    if (wn <= 0)
    {
        out[0] = 0;
        return;
    }
    int len = (int)wcslen(w);
    while (len > 0 && w[len - 1] == L' ')
        w[--len] = 0;
    if (len >= cch)
    {
        if (!cutOk)
        {
            out[0] = 0;
            return;
        }
        len = cch - 1;
        w[len] = 0;
    }
    wcsncpy(out, w, len);
    out[len] = 0;
}

/* [p, end) の中から needle を探す (end を超えて探さない) */
static const char *Find(const char *p, const char *end, const char *needle)
{
    size_t n = strlen(needle);
    for (; p + n <= end; p++)
        if (*p == needle[0] && memcmp(p, needle, n) == 0)
            return p;
    return NULL;
}

/* <tag a="v" b='v'> の中の name="value" を探す (tag は '<' の位置、tagEnd は '>' の位置) */
static BOOL AttrVal(const char *tag, const char *tagEnd, const char *name, const char **vs, const char **ve)
{
    size_t nl = strlen(name);
    for (const char *c = tag + 1; c + nl + 1 < tagEnd; c++)
    {
        if (!(c[-1] == ' ' || c[-1] == '\t' || c[-1] == '\r' || c[-1] == '\n'))
            continue;
        if (memcmp(c, name, nl) != 0 || c[nl] != '=')
            continue;
        const char *v = c + nl + 1;
        if (*v != '"' && *v != '\'')
            continue;
        char q = *v++;
        const char *e = v;
        while (e < tagEnd && *e != q)
            e++;
        if (e >= tagEnd || e == v)
            return FALSE;
        *vs = v;
        *ve = e;
        return TRUE;
    }
    return FALSE;
}

static BOOL EndsWithI(const char *s, const char *e, const char *ext)
{
    size_t n = strlen(ext);
    if ((size_t)(e - s) < n)
        return FALSE;
    for (size_t i = 0; i < n; i++)
        if (tolower((unsigned char)s[(e - s) - n + i]) != ext[i])
            return FALSE;
    return TRUE;
}

static BOOL LooksLikeImage(const char *vs, const char *ve)
{
    const char *q = vs;
    while (q < ve && *q != '?' && *q != '#')
        q++;
    return EndsWithI(vs, q, ".jpg") || EndsWithI(vs, q, ".jpeg") || EndsWithI(vs, q, ".png") ||
           EndsWithI(vs, q, ".gif") || EndsWithI(vs, q, ".webp") || EndsWithI(vs, q, ".bmp");
}

/* <media:thumbnail> / <media:content> / <enclosure> のうち、画像のものの url を探す */
static BOOL TagImage(const char *p, const char *end, const char *tagName, BOOL acceptUnknown, const char **vs,
                     const char **ve)
{
    const char *q = p;
    while ((q = Find(q, end, tagName)) != NULL)
    {
        const char *gt = Find(q, end, ">");
        if (!gt)
            return FALSE;
        const char *us, *ue, *a, *b;
        if (AttrVal(q, gt, "url", &us, &ue))
        {
            BOOL img;
            if (AttrVal(q, gt, "medium", &a, &b))
                img = (b - a == 5 && strncmp(a, "image", 5) == 0);
            else if (AttrVal(q, gt, "type", &a, &b))
                img = (b - a >= 6 && strncmp(a, "image/", 6) == 0);
            else
                img = acceptUnknown || LooksLikeImage(us, ue);
            if (img)
            {
                *vs = us;
                *ve = ue;
                return TRUE;
            }
        }
        q = gt;
    }
    return FALSE;
}

/* 本文 (description / content:encoded。<img ...> そのものでも &lt;img ...&gt; でも) の最初の <img src> */
static BOOL ImgFromHtml(const char *p, const char *end, const char **vs, const char **ve)
{
    const char *q = Find(p, end, "<img");
    if (!q)
        q = Find(p, end, "&lt;img");
    if (!q)
        return FALSE;
    const char *lim = (q + 800 < end) ? q + 800 : end;
    const char *s = Find(q, lim, "src=");
    if (!s)
        return FALSE;
    s += 4;
    if (s < lim && (*s == '"' || *s == '\''))
    {
        char c = *s++;
        *vs = s;
        while (s < lim && *s != c)
            s++;
        *ve = s;
        return s < lim && *ve > *vs;
    }
    if (lim - s >= 6 && strncmp(s, "&quot;", 6) == 0)
    {
        s += 6;
        const char *e = Find(s, lim, "&quot;");
        if (!e || e == s)
            return FALSE;
        *vs = s;
        *ve = e;
        return TRUE;
    }
    return FALSE;
}

static void ParseImage(const char *p, const char *end, wchar_t *out)
{
    const char *vs = NULL, *ve = NULL;
    out[0] = 0;
    if (!TagImage(p, end, "<media:thumbnail", TRUE, &vs, &ve) && !TagImage(p, end, "<media:content", FALSE, &vs, &ve) &&
        !TagImage(p, end, "<enclosure", FALSE, &vs, &ve) && !ImgFromHtml(p, end, &vs, &ve))
        return;
    wchar_t t[IMG_LEN + 8];
    DecodeText(vs, ve, t, IMG_LEN, FALSE);
    if (t[0] == L'/' && t[1] == L'/') /* //host/path.jpg */
    {
        memmove(t + 6, t, (wcslen(t) + 1) * sizeof(wchar_t));
        memcpy(t, L"https:", 6 * sizeof(wchar_t));
    }
    if (LinkOk(t) && wcslen(t) < IMG_LEN)
        wcscpy(out, t);
}

static void ParseLink(const char *p, const char *end, wchar_t *out)
{
    out[0] = 0;
    const char *a = Find(p, end, "<link>");
    if (a)
    {
        a += 6;
        const char *b = Find(a, end, "</link>");
        if (b)
            DecodeText(a, b, out, LINK_LEN, FALSE);
        if (LinkOk(out))
            return;
        out[0] = 0;
    }
    a = Find(p, end, "<guid"); /* link が無い配信元は guid が URL のことがある */
    if (a)
    {
        const char *gt = Find(a, end, ">");
        const char *b = gt ? Find(gt + 1, end, "</guid>") : NULL;
        if (b)
        {
            DecodeText(gt + 1, b, out, LINK_LEN, FALSE);
            if (!LinkOk(out))
                out[0] = 0;
        }
    }
}

static BOOL ParseRss(const char *xml, NewsData *d)
{
    memset(d, 0, sizeof(*d));
    const char *p = xml;
    while (d->n < MAX_ITEMS && (p = strstr(p, "<item")) != NULL)
    {
        const char *end = strstr(p, "</item>");
        if (!end)
            break;
        const char *t0 = Find(p, end, "<title>");
        if (t0)
        {
            t0 += 7;
            const char *t1 = Find(t0, end, "</title>");
            if (t1)
            {
                int k = d->n;
                DecodeText(t0, t1, d->title[k], TITLE_LEN, TRUE);
                if (d->title[k][0])
                {
                    ParseLink(p, end, d->link[k]);
                    ParseImage(p, end, d->img[k]);
                    d->n++;
                }
            }
        }
        p = end + 7;
    }
    return d->n > 0;
}

static DWORD WINAPI FetchThread(LPVOID arg)
{
    FetchReq *rq = (FetchReq *)arg;
    FetchRes *rs = (FetchRes *)calloc(1, sizeof(FetchRes));
    if (rs)
    {
        rs->gen = rq->gen;
        char *body = NULL;
        if (HttpGet(rq->host, rq->path, &body))
        {
            rs->ok = ParseRss(body, &rs->d);
            free(body);
        }
        if (!PostMessageW(rq->hwnd, WM_NEWS, 0, (LPARAM)rs))
            free(rs);
    }
    free(rq);
    return 0;
}

static void StartFetch(void)
{
    if (!g_hwnd)
        return;
    FetchReq *rq = (FetchReq *)malloc(sizeof(FetchReq));
    if (!rq)
        return;
    rq->hwnd = g_hwnd;
    rq->gen = g_gen;
    {
        const wchar_t *n, *h, *p;
        SrcGet(g_src, &n, &h, &p);
        wcsncpy(rq->host, h, 255);
        rq->host[255] = 0;
        wcsncpy(rq->path, p, 1023);
        rq->path[1023] = 0;
    }
    HANDLE th = CreateThread(NULL, 0, FetchThread, rq, 0, NULL);
    if (th)
    {
        CloseHandle(th);
        g_fetching = TRUE;
    }
    else
        free(rq);
    Settings_RefreshNews();
}

/* ------------------------------------------------------------------ */
/* サムネイル (WIC で JPEG / PNG / GIF などを読み、短い辺を TH_PX に合わせて中央を切り抜く)   */
/* ------------------------------------------------------------------ */
static const GUID kClsidWicFactory = {0xcacaf262, 0x9370, 0x4615, {0xa1, 0x3b, 0x9f, 0x55, 0x39, 0xda, 0x4c, 0x0a}};
static const GUID kIidWicFactory = {0xec5ec8a9, 0xc395, 0x4314, {0x9c, 0x77, 0x54, 0xd7, 0xa9, 0x35, 0xff, 0x70}};
static const GUID kWicPBGRA = {0x6fddc324, 0x4e03, 0x4bfe, {0xb1, 0x85, 0x3d, 0x77, 0x76, 0x8d, 0xc9, 0x10}};

static BOOL DecodeThumb(const BYTE *data, size_t len, uint32_t *out)
{
    BOOL ok = FALSE;
    HGLOBAL hg = GlobalAlloc(GMEM_MOVEABLE, len);
    if (!hg)
        return FALSE;
    void *dst = GlobalLock(hg);
    if (!dst)
    {
        GlobalFree(hg);
        return FALSE;
    }
    memcpy(dst, data, len);
    GlobalUnlock(hg);
    IStream *st = NULL;
    if (FAILED(CreateStreamOnHGlobal(hg, TRUE, &st))) /* TRUE: 解放は stream が持つ */
    {
        GlobalFree(hg);
        return FALSE;
    }
    IWICImagingFactory *fac = NULL;
    IWICBitmapDecoder *dec = NULL;
    IWICBitmapFrameDecode *fr = NULL;
    IWICBitmapScaler *sca = NULL;
    IWICFormatConverter *cv = NULL;
    UINT w = 0, h = 0;
    if (SUCCEEDED(CoCreateInstance(&kClsidWicFactory, NULL, CLSCTX_INPROC_SERVER, &kIidWicFactory, (void **)&fac)) &&
        SUCCEEDED(IWICImagingFactory_CreateDecoderFromStream(fac, st, NULL, WICDecodeMetadataCacheOnDemand, &dec)) &&
        SUCCEEDED(IWICBitmapDecoder_GetFrame(dec, 0, &fr)) && SUCCEEDED(IWICBitmapFrameDecode_GetSize(fr, &w, &h)) &&
        w >= 24 && h >= 24 && w <= 8192 && h <= 8192) /* 小さすぎる (トラッキング用 1px など) / 巨大すぎるものは除く */
    {
        float sc = fmaxf((float)TH_PX / w, (float)TH_PX / h);
        UINT nw = (UINT)(w * sc + 0.5f), nh = (UINT)(h * sc + 0.5f);
        if (nw < TH_PX)
            nw = TH_PX;
        if (nh < TH_PX)
            nh = TH_PX;
        if (SUCCEEDED(IWICImagingFactory_CreateBitmapScaler(fac, &sca)) &&
            SUCCEEDED(IWICBitmapScaler_Initialize(sca, (IWICBitmapSource *)fr, nw, nh,
                                                  WICBitmapInterpolationModeFant)) &&
            SUCCEEDED(IWICImagingFactory_CreateFormatConverter(fac, &cv)) &&
            SUCCEEDED(IWICFormatConverter_Initialize(cv, (IWICBitmapSource *)sca, &kWicPBGRA, WICBitmapDitherTypeNone,
                                                     NULL, 0.0, WICBitmapPaletteTypeCustom)))
        {
            WICRect rc;
            rc.X = (INT)((nw - TH_PX) / 2);
            rc.Y = (INT)((nh - TH_PX) / 2);
            rc.Width = TH_PX;
            rc.Height = TH_PX;
            ok = SUCCEEDED(IWICFormatConverter_CopyPixels(cv, &rc, TH_PX * 4, TH_PX * TH_PX * 4, (BYTE *)out));
        }
    }
    if (cv)
        IWICFormatConverter_Release(cv);
    if (sca)
        IWICBitmapScaler_Release(sca);
    if (fr)
        IWICBitmapFrameDecode_Release(fr);
    if (dec)
        IWICBitmapDecoder_Release(dec);
    if (fac)
        IWICImagingFactory_Release(fac);
    IStream_Release(st);
    return ok;
}

static DWORD WINAPI ThumbThread(LPVOID arg)
{
    ThumbReq *rq = (ThumbReq *)arg;
    HRESULT hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    for (int i = 0; i < rq->n; i++)
    {
        wchar_t host[256], path[1024];
        WORD port = 0;
        BOOL sec = FALSE;
        char *body = NULL;
        size_t len = 0;
        if (!ParseUrlEx(rq->url[i], host, 256, path, 1024, &port, &sec, FALSE))
            continue;
        if (!HttpGetEx(host, port, sec, path, TH_MAXBYTES, &body, &len))
            continue;
        ThumbRes *rs = (ThumbRes *)calloc(1, sizeof(ThumbRes));
        if (rs && DecodeThumb((const BYTE *)body, len, rs->px))
        {
            rs->ver = rq->ver;
            rs->idx = rq->idx[i];
            if (!PostMessageW(rq->hwnd, WM_NEWSTHUMB, 0, (LPARAM)rs)) /* 窓が無くなった */
            {
                free(rs);
                free(body);
                break;
            }
        }
        else
            free(rs);
        free(body);
    }
    if (SUCCEEDED(hr))
        CoUninitialize();
    free(rq);
    return 0;
}

/* まだ画像を持っていない見出しの分だけ、別スレッドで順に取得する (取れた順に WM_NEWSTHUMB で届く) */
static void StartThumbs(void)
{
    if (!g_hwnd || !g_thumbs)
        return;
    ThumbReq *rq = (ThumbReq *)malloc(sizeof(ThumbReq));
    if (!rq)
        return;
    rq->hwnd = g_hwnd;
    rq->ver = g_ver;
    rq->n = 0;
    int lim = ShownRows();
    for (int i = 0; i < lim; i++)
        if (g_data.img[i][0] && !g_th[i])
        {
            wcscpy(rq->url[rq->n], g_data.img[i]);
            rq->idx[rq->n++] = i;
        }
    if (rq->n == 0)
    {
        free(rq);
        return;
    }
    HANDLE th = CreateThread(NULL, 0, ThumbThread, rq, 0, NULL);
    if (th)
        CloseHandle(th);
    else
        free(rq);
}

static void FreeThumbs(void)
{
    for (int i = 0; i < MAX_ITEMS; i++)
    {
        free(g_th[i]);
        g_th[i] = NULL;
    }
}

/* 新しい見出しに入れ替える。同じ画像 URL のサムネイルは持ち越す (15分ごとの更新で画像を取り直さない) */
static void AdoptData(const NewsData *nd)
{
    ThumbRes *keep[MAX_ITEMS];
    memset(keep, 0, sizeof(keep));
    for (int i = 0; i < nd->n; i++)
    {
        if (!nd->img[i][0])
            continue;
        for (int j = 0; j < g_data.n; j++)
            if (g_th[j] && wcscmp(g_data.img[j], nd->img[i]) == 0)
            {
                keep[i] = g_th[j];
                g_th[j] = NULL;
                break;
            }
    }
    FreeThumbs();
    memcpy(g_th, keep, sizeof(keep));
    g_data = *nd;
    g_ver++;
    g_hover = -1;
}

/* ------------------------------------------------------------------ */
/* 文字 (GDI で白文字マスクを作って合成。weather.c と同じ)                    */
/* ------------------------------------------------------------------ */
typedef struct
{
    uint8_t *p;
    int w, h;
} Mask;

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
    for (int i = 0; i < (int)(sizeof(kFonts) / sizeof(kFonts[0])); i++)
    {
        LOGFONTW lf;
        memset(&lf, 0, sizeof(lf));
        lf.lfCharSet = DEFAULT_CHARSET;
        wcsncpy(lf.lfFaceName, kFonts[i], LF_FACESIZE - 1);
        BOOL ok = FALSE;
        EnumFontFamiliesExW(dc, &lf, (FONTENUMPROCW)FontFoundProc, (LPARAM)&ok, 0);
        if (ok)
        {
            found = kFonts[i];
            break;
        }
    }
    ReleaseDC(NULL, dc);
    return found;
}

static HFONT MkFont(int px, int weight, const wchar_t *name)
{
    return CreateFontW(-px, 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, name);
}

static void FreeFonts(void)
{
    if (g_fMid)
        DeleteObject(g_fMid);
    if (g_fSm)
        DeleteObject(g_fSm);
    g_fMid = g_fSm = NULL;
}

static void RebuildFonts(void)
{
    FreeFonts();
    const wchar_t *name = PickFontName();
    g_fMid = MkFont(Ui(14), FW_NORMAL, name);
    g_fSm = MkFont(Ui(12), FW_NORMAL, name);
}

static Mask MakeMask(HFONT font, const wchar_t *s, int n)
{
    Mask m = {NULL, 0, 0};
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
        }
        SelectObject(dc, ob);
    }
    if (bm)
        DeleteObject(bm);
    SelectObject(dc, of);
    DeleteDC(dc);
    return m;
}

/* 幅 maxw に収まるように末尾を … で切る */
static void FitText(HFONT f, const wchar_t *s, int maxw, wchar_t *out, int cch)
{
    HDC dc = CreateCompatibleDC(NULL);
    HFONT of = (HFONT)SelectObject(dc, f);
    int len = (int)wcslen(s), fit = 0;
    SIZE sz;
    wcsncpy(out, s, cch - 1);
    out[cch - 1] = 0;
    GetTextExtentExPointW(dc, s, len, maxw, &fit, NULL, &sz);
    if (fit < len)
    {
        GetTextExtentExPointW(dc, s, len, maxw - Ui(16), &fit, NULL, &sz); /* … の分を空ける */
        if (fit < 1)
            fit = 1;
        if (fit > cch - 2)
            fit = cch - 2;
        wcsncpy(out, s, fit);
        out[fit] = L'…';
        out[fit + 1] = 0;
    }
    SelectObject(dc, of);
    DeleteDC(dc);
}

/* ------------------------------------------------------------------ */
/* 描画 (premultiplied BGRA)                                             */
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

/* 角ごとに半径を変えられる角丸四角の符号付き距離 (左上, 右上, 右下, 左下) */
static float Rect4Dist(float px, float py, float W, float H, float rtl, float rtr, float rbr, float rbl)
{
    float cx = W * 0.5f, cy = H * 0.5f, x = px - cx, y = py - cy;
    float r = x > 0 ? (y > 0 ? rbr : rtr) : (y > 0 ? rbl : rtl);
    float qx = fabsf(x) - cx + r, qy = fabsf(y) - cy + r;
    float ox = fmaxf(qx, 0), oy = fmaxf(qy, 0);
    return fminf(fmaxf(qx, qy), 0) + sqrtf(ox * ox + oy * oy) - r;
}

/* カード全体を g_card の形で塗る */
static void DrawCard(float alpha, int headH)
{
    float W = (float)g_W, H = (float)g_H, hw = W * 0.5f, hh = H * 0.5f;
    for (int y = 0; y < g_H; y++)
        for (int x = 0; x < g_W; x++)
        {
            float px = x + 0.5f, py = y + 0.5f, d;
            switch (g_card)
            {
            case 1: /* 大きい角丸 */
                d = Rect4Dist(px, py, W, H, U(28), U(28), U(28), U(28));
                break;
            case 2: /* 四角 */
                d = Rect4Dist(px, py, W, H, 0, 0, 0, 0);
                break;
            case 3: /* 面取り (四隅を斜めに切る) */
            {
                float c = U(16);
                float dr = Rect4Dist(px, py, W, H, 0, 0, 0, 0);
                float dd = (fabsf(px - hw) + fabsf(py - hh) - (hw + hh - c)) * 0.70711f;
                d = fmaxf(dr, dd);
                break;
            }
            case 4: /* リーフ (左上と右下だけ大きく丸い) */
                d = Rect4Dist(px, py, W, H, U(30), U(4), U(30), U(4));
                break;
            case 8: /* ネオン */
                d = Rect4Dist(px, py, W, H, U(16), U(16), U(16), U(16));
                break;
            case 10: /* ノワール (ほぼ直角に近い角丸) */
                d = Rect4Dist(px, py, W, H, U(6), U(6), U(6), U(6));
                break;
            default: /* 0:角丸 / 5,6,7,9 は角丸の上に飾りを足す */
                d = Rect4Dist(px, py, W, H, U(14), U(14), U(14), U(14));
                break;
            }
            float cov = Clamp01(0.5f - d);
            if (cov <= 0)
                continue;
            if (g_card >= 8) /* ドックと同じ配色のデザイン (ネオン / オーロラ / ノワール) */
            {
                float in = -d;                               /* 縁からの内側への距離 */
                float t = Clamp01((px / W + py / H) * 0.5f); /* 左上 0 -> 右下 1 */
                if (g_card == 8)                             /* ネオン: 濃い紺 + マゼンタ→シアンの発光する枠線 */
                {
                    float bw = U(1.6f);
                    float ring = Clamp01(0.5f - (fabsf(in - bw * 0.5f) - bw * 0.5f));
                    float glow = expf(-in / U(6.0f)) * 0.30f;
                    float cr = 255 + (64 - 255) * t, cg = 64 + (220 - 64) * t, cb = 200 + (255 - 200) * t;
                    BlendPx(x, y, 12, 10, 26, Clamp01(alpha + 0.08f) * cov);
                    BlendPx(x, y, 150, 90, 255, glow * cov);
                    BlendPx(x, y, cr, cg, cb, ring * cov);
                }
                else if (g_card == 9) /* オーロラ: 紫→ピンクのグラデーション + 上側の光沢 + 白い縁 */
                {
                    float bw = U(1.0f);
                    float ring = Clamp01(0.5f - (fabsf(in - bw * 0.5f) - bw * 0.5f));
                    float gloss = Clamp01(1.0f - py / (H * 0.55f)) * 0.16f;
                    float cr = 110 + (255 - 110) * t, cg = 90 + (110 - 90) * t, cb = 255 + (180 - 255) * t;
                    BlendPx(x, y, cr, cg, cb, Clamp01(alpha * 0.9f + 0.05f) * cov);
                    BlendPx(x, y, 255, 255, 255, gloss * cov);
                    BlendPx(x, y, 255, 255, 255, 0.40f * ring * cov);
                }
                else /* ノワール: ほぼ黒 + シャンパンゴールドの細い縁 + 見出し下の細線 */
                {
                    float bw = U(1.0f);
                    float ring = Clamp01(0.5f - (fabsf(in - bw * 0.5f) - bw * 0.5f));
                    BlendPx(x, y, 8, 8, 9, Clamp01(alpha + 0.12f) * cov);
                    BlendPx(x, y, 214, 182, 122, 0.70f * ring * cov);
                    if (y == headH - 1 && px > U(16) && px < W - U(16))
                        BlendPx(x, y, 214, 182, 122, 0.28f * cov);
                }
                continue;
            }
            if (g_card == 5) /* 枠線のみ: 中は薄く、縁を明るい線で */
            {
                float bw = U(1.6f);
                float ring = Clamp01(0.5f - (fabsf(d + bw * 0.5f) - bw * 0.5f));
                BlendPx(x, y, 28, 28, 32, alpha * 0.45f * cov);
                BlendPx(x, y, 170, 200, 255, 0.80f * ring);
                continue;
            }
            BlendPx(x, y, 28, 28, 32, alpha * cov);
            if (g_card == 6 && px < U(4)) /* 左アクセント: 左端に色の帯 */
                BlendPx(x, y, 90, 160, 255, cov);
            else if (g_card == 7 && y < headH) /* ヘッダ帯: 見出し部分を少し明るく */
                BlendPx(x, y, 255, 255, 255, 0.07f * cov);
        }
}

/* anchor 0:左 / 2:右。y は文字の縦中心 */
static void Txt(HFONT f, const wchar_t *s, int x, int y, int anchor, float a)
{
    Mask m = MakeMask(f, s, (int)wcslen(s));
    if (!m.p)
        return;
    int dx = anchor == 2 ? x - m.w : x, dy = y - m.h / 2;
    for (int j = 0; j < m.h; j++)
        for (int i = 0; i < m.w; i++)
        {
            float c = m.p[j * m.w + i] / 255.0f;
            if (c > 0)
                BlendPx(dx + i, dy + j, 250, 250, 252, a * c);
        }
    free(m.p);
}

#define PAD 16
#define HEAD_H 36
#define LINE_H 26
#define CARD_W 380
#define ROW_TH 56    /* サムネイルがあるときの 1 件の高さ */
#define THUMB 42     /* サムネイルの一辺 (論理px) */
#define CARD_W_T 430 /* サムネイルがあるときのカード幅 */

static int Rows(void)
{
    int n = ShownRows();
    return n > 0 ? n : 1;
}

/* 表示する見出しのどれかに画像があれば、サムネイル付きのレイアウトにする */
static void UpdateMode(void)
{
    BOOL any = FALSE;
    if (g_thumbs)
        for (int i = 0; i < ShownRows(); i++)
            if (g_data.img[i][0])
                any = TRUE;
    g_thumbMode = any;
}

static int RowH(void) { return g_thumbMode ? ROW_TH : LINE_H; }
static int RowY(int i) { return Ui((float)(HEAD_H + i * RowH())); }

static int LayoutKey(void)
{
    UpdateMode();
    return (g_thumbMode ? 1000 : 0) + Rows();
}

static void CalcSize(void)
{
    UpdateMode();
    g_W = Ui((float)(g_thumbMode ? CARD_W_T : CARD_W));
    g_H = Ui((float)(HEAD_H + Rows() * RowH() + PAD - 4));
}

/* クライアント座標 (x, y) にある、開ける見出しの番号。無ければ -1 */
static int HitRow(int x, int y)
{
    int n = ShownRows();
    if (x < 0 || x >= g_W)
        return -1;
    for (int i = 0; i < n; i++)
        if (y >= RowY(i) && y < RowY(i + 1))
            return LinkOk(g_data.link[i]) ? i : -1;
    return -1;
}

static void OpenArticle(int i)
{
    if (i < 0 || i >= ShownRows() || !LinkOk(g_data.link[i]))
        return;
    ShellExecuteW(NULL, L"open", g_data.link[i], NULL, NULL, SW_SHOWNORMAL);
}

static void FillRR(int L, int T, int R, int B, float rad, float r, float g, float b, float alpha)
{
    for (int y = T; y < B; y++)
        for (int x = L; x < R; x++)
        {
            float cov = Clamp01(0.5f - RRectDist(x + 0.5f - L, y + 0.5f - T, 0, 0, (float)(R - L), (float)(B - T), rad));
            if (cov > 0)
                BlendPx(x, y, r, g, b, alpha * cov);
        }
}

/* 六角形 (上下が平らで左右が尖る。r は中心から辺までの距離) の符号付き距離 */
static float HexDist(float px, float py, float r)
{
    const float kx = -0.866025f, ky = 0.5f, kz = 0.577350f;
    px = fabsf(px);
    py = fabsf(py);
    float m = fminf(kx * px + ky * py, 0.0f) * 2.0f;
    px -= m * kx;
    py -= m * ky;
    px -= fminf(fmaxf(px, -kz * r), kz * r);
    py -= r;
    float len = sqrtf(px * px + py * py);
    return py >= 0 ? len : -len;
}

/* 形ごとの符号付き距離 (負が内側)。w x h の箱の中の (px, py) */
static float ShapeDist(int s, float px, float py, float w, float h)
{
    float cx = w * 0.5f, cy = h * 0.5f, mn = fminf(w, h);
    switch (s)
    {
    case 1: /* 円 */
        return RRectDist(px, py, 0, 0, w, h, mn * 0.5f);
    case 2: /* 四角 */
        return RRectDist(px, py, 0, 0, w, h, 0);
    case 3: /* スクイークル (超楕円 n=4) */
    {
        float nx = (px - cx) / cx, ny = (py - cy) / cy;
        float g = powf(powf(fabsf(nx), 4.0f) + powf(fabsf(ny), 4.0f), 0.25f);
        return (g - 1.0f) * mn * 0.5f;
    }
    case 4: /* 六角形 (尖った角が箱の左右に接する) */
        return HexDist(px - cx, py - cy, mn * 0.5f * 0.866025f);
    default: /* 0:角丸 / 5:横長 (箱が横長なだけで角丸) */
        return RRectDist(px, py, 0, 0, w, h, U(7));
    }
}

static void ThumbDims(int *dw, int *dh)
{
    if (g_shape == SHAPE_WIDE)
    {
        *dw = Ui(THUMB * 1.5f);
        *dh = Ui(THUMB * 0.86f);
    }
    else
        *dw = *dh = Ui(THUMB);
}

/* サムネイル (TH_PX 四方) を dw x dh の選んだ形で描く。縦横比が違うときは中央を切り抜く。
 * 縮小は面積平均。画像が無い / 取得中は薄い同じ形の塗り */
static void DrawThumb(int i, int x0, int y0, int dw, int dh)
{
    const ThumbRes *t = g_th[i];
    float fw = TH_PX, fh = TH_PX;
    if (dw > dh)
        fh = TH_PX * (float)dh / dw;
    else if (dh > dw)
        fw = TH_PX * (float)dw / dh;
    float ox = (TH_PX - fw) * 0.5f, oy = (TH_PX - fh) * 0.5f, scx = fw / dw, scy = fh / dh;
    for (int py = 0; py < dh; py++)
        for (int px = 0; px < dw; px++)
        {
            float cov = Clamp01(0.5f - ShapeDist(g_shape, px + 0.5f, py + 0.5f, (float)dw, (float)dh));
            if (cov <= 0)
                continue;
            if (!t)
            {
                BlendPx(x0 + px, y0 + py, 255, 255, 255, 0.08f * cov);
                continue;
            }
            int sx0 = (int)(ox + px * scx), sx1 = (int)ceilf(ox + (px + 1) * scx);
            int sy0 = (int)(oy + py * scy), sy1 = (int)ceilf(oy + (py + 1) * scy);
            sx1 = ClampI(sx1, sx0 + 1, TH_PX);
            sy1 = ClampI(sy1, sy0 + 1, TH_PX);
            sx0 = ClampI(sx0, 0, sx1 - 1);
            sy0 = ClampI(sy0, 0, sy1 - 1);
            float sa = 0, sr = 0, sg = 0, sb = 0;
            int cnt = 0;
            for (int yy = sy0; yy < sy1; yy++)
                for (int xx = sx0; xx < sx1; xx++)
                {
                    uint32_t v = t->px[yy * TH_PX + xx];
                    sa += (float)((v >> 24) & 255);
                    sr += (float)((v >> 16) & 255);
                    sg += (float)((v >> 8) & 255);
                    sb += (float)(v & 255);
                    cnt++;
                }
            float a = sa / cnt / 255.0f;
            if (a <= 0.001f)
                continue;
            float r = fminf(sr / cnt / a, 255.0f), g = fminf(sg / cnt / a, 255.0f), b = fminf(sb / cnt / a, 255.0f);
            BlendPx(x0 + px, y0 + py, r, g, b, a * cov);
        }
}

/* 2行に折り返す (1行目は maxw で切り、残りは FitText で … 付き)。英語は空白で折る */
static void Wrap2(HFONT f, const wchar_t *s, int maxw, wchar_t *l1, wchar_t *l2, int cch)
{
    HDC dc = CreateCompatibleDC(NULL);
    HFONT of = (HFONT)SelectObject(dc, f);
    int len = (int)wcslen(s), fit = 0;
    SIZE sz;
    l2[0] = 0;
    GetTextExtentExPointW(dc, s, len, maxw, &fit, NULL, &sz);
    SelectObject(dc, of);
    DeleteDC(dc);
    if (fit >= len)
    {
        wcsncpy(l1, s, cch - 1);
        l1[cch - 1] = 0;
        return;
    }
    if (fit < 1)
        fit = 1;
    int br = fit;
    for (int k = fit; k > fit - 14 && k > 1; k--)
        if (s[k] == L' ')
        {
            br = k;
            break;
        }
    wcsncpy(l1, s, br);
    l1[br] = 0;
    const wchar_t *rest = s + br;
    while (*rest == L' ')
        rest++;
    FitText(f, rest, maxw, l2, cch);
}

static void NewsRender(void)
{
    if (!g_hwnd || !g_bits)
        return;
    memset(g_bits, 0, (size_t)g_W * g_H * 4);
    DrawCard(g_opa / 100.0f, Ui((float)HEAD_H));

    Txt(g_fSm, SrcName(g_src), Ui(PAD), Ui(HEAD_H / 2 + 2), 0, 0.60f);
    if (g_upd[0])
        Txt(g_fSm, g_upd, g_W - Ui(PAD), Ui(HEAD_H / 2 + 2), 2, 0.45f);

    int shown = ShownRows();
    if (shown == 0)
    {
        Txt(g_fMid, g_failed ? L"取得できませんでした" : L"取得中…", Ui(PAD), Ui(HEAD_H + LINE_H / 2), 0, 0.70f);
    }
    else
    {
        for (int i = 0; i < shown; i++)
        {
            int y0 = RowY(i), y1 = RowY(i + 1), cy = (y0 + y1) / 2;
            BOOL hov = (i == g_hover && LinkOk(g_data.link[i]));
            float ta = hov ? 1.0f : 0.92f;
            if (hov)
                FillRR(Ui(6), y0 + Ui(1), g_W - Ui(6), y1 - Ui(1), U(8), 255, 255, 255, 0.10f);
            if (g_thumbMode)
            {
                int dw, dh;
                ThumbDims(&dw, &dh);
                int x0 = Ui(PAD) + dw + Ui(12), maxw = g_W - x0 - Ui(PAD);
                wchar_t l1[TITLE_LEN + 2], l2[TITLE_LEN + 2];
                DrawThumb(i, Ui(PAD), cy - dh / 2, dw, dh);
                Wrap2(g_fMid, g_data.title[i], maxw, l1, l2, TITLE_LEN + 2);
                if (l2[0])
                {
                    Txt(g_fMid, l1, x0, cy - Ui(10), 0, ta);
                    Txt(g_fMid, l2, x0, cy + Ui(10), 0, ta);
                }
                else
                    Txt(g_fMid, l1, x0, cy, 0, ta);
            }
            else
            {
                wchar_t line[TITLE_LEN + 2];
                FitText(g_fMid, g_data.title[i], g_W - Ui(PAD) * 2, line, TITLE_LEN + 2);
                Txt(g_fMid, line, Ui(PAD), cy, 0, ta);
            }
        }
    }
    POINT src = {0, 0};
    SIZE sz = {g_W, g_H};
    BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(g_hwnd, NULL, NULL, &sz, g_dc, &src, 0, &bf, ULW_ALPHA);
}

/* マウスが乗っている見出しを更新する (離れたことはタイマーで見つける。ドラッグ移動できる窓は WM_MOUSELEAVE が来ないため) */
static void SetHover(HWND h, int i)
{
    if (i == g_hover)
        return;
    g_hover = i;
    NewsRender();
    if (i >= 0)
        SetTimer(h, TIMER_HOVER, 100, NULL);
    else
        KillTimer(h, TIMER_HOVER);
}

/* ------------------------------------------------------------------ */
/* 最奥への配置 (weather.c と同じ)                                         */
/* ------------------------------------------------------------------ */
static BOOL ClassIs(HWND w, const wchar_t *name)
{
    wchar_t c[32];
    return GetClassNameW(w, c, 32) && wcscmp(c, name) == 0;
}
static BOOL IsDesktopHost(HWND w) { return ClassIs(w, L"Progman") || ClassIs(w, L"WorkerW"); }
static BOOL IsOurs(HWND w)
{
    return ClassIs(w, L"PromNewsWnd") || ClassIs(w, L"PromWeatherWnd") || ClassIs(w, L"PromClockWnd") ||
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
/* 作成 / 破棄                                                            */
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
    g_x = ClampI(g_x, mi.rcWork.left - g_W + 40, mi.rcWork.right - 40);
    g_y = ClampI(g_y, mi.rcWork.top - g_H + 40, mi.rcWork.bottom - 40);
}

static void AutoPos(void)
{
    POINT o = {0, 0};
    MONITORINFO mi;
    memset(&mi, 0, sizeof(mi));
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(MonitorFromPoint(o, MONITOR_DEFAULTTOPRIMARY), &mi);
    g_x = mi.rcWork.left + S(40);
    g_y = mi.rcWork.top + S(300); /* 天気(左上)の下あたり */
}

static LRESULT CALLBACK NewsProc(HWND h, UINT m, WPARAM w, LPARAM l);

/* 大きさ・件数・配信元が変わったとき: フォントと窓ごと作り直す (位置は左上を保つ) */
static void NewsRelayout(void)
{
    if (!g_hwnd)
        return;
    g_hover = -1;
    FreeBuffers();
    RebuildFonts();
    CalcSize();
    SetWindowPos(g_hwnd, NULL, 0, 0, g_W, g_H, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    if (MakeBuffers())
        NewsRender();
}

static void NewsCreate(void)
{
    if (g_hwnd || !g_on || !g_ready)
        return;
    RebuildFonts();
    CalcSize();
    if (g_x == POS_AUTO || g_y == POS_AUTO)
        AutoPos();
    ClampToWork();
    g_hwnd = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_LAYERED, L"PromNewsWnd", L"PromNews", WS_POPUP, g_x, g_y, g_W,
                             g_H, NULL, NULL, g_hInst, NULL);
    if (!g_hwnd)
        return;
    if (!MakeBuffers())
    {
        DestroyWindow(g_hwnd);
        return;
    }
    NewsRender();
    ZPlace();
    ShowWindow(g_hwnd, SW_SHOWNOACTIVATE);
    ZPlace();
    SetTimer(g_hwnd, TIMER_Z, 1000, NULL);
    SetTimer(g_hwnd, TIMER_FETCH, FETCH_OK_MS, NULL);
    StartFetch();
}

static void NewsDestroyWin(void)
{
    if (g_hwnd)
        DestroyWindow(g_hwnd);
    g_hwnd = NULL;
    g_fetching = FALSE;
    g_hover = -1;
    FreeBuffers();
}

static void ShowNewsMenu(void)
{
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING, MENU_REFRESH, L"今すぐ更新");
    AppendMenuW(m, MF_STRING | (g_movable ? MF_CHECKED : 0), MENU_MOVABLE, L"ドラッグ移動");
    AppendMenuW(m, MF_STRING | (g_thumbs ? MF_CHECKED : 0), MENU_THUMBS, L"サムネイルを表示");
    HMENU sub = CreatePopupMenu();
    for (int i = 0; i < N_SHAPES; i++)
        AppendMenuW(sub, MF_STRING | (i == g_shape ? MF_CHECKED : 0), (UINT_PTR)(MENU_SHAPE0 + i), kShapeName[i]);
    AppendMenuW(m, MF_POPUP, (UINT_PTR)sub, L"サムネイルの形");
    HMENU sub2 = CreatePopupMenu();
    for (int i = 0; i < N_CARDS; i++)
        AppendMenuW(sub2, MF_STRING | (i == g_card ? MF_CHECKED : 0), (UINT_PTR)(MENU_CARD0 + i), kCardName[i]);
    AppendMenuW(m, MF_POPUP, (UINT_PTR)sub2, L"カードのデザイン");
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING, MENU_HIDE, L"ニュースを消す");
    AppendMenuW(m, MF_STRING, MENU_SETTINGS, L"アプリ設定…");
    POINT pt;
    GetCursorPos(&pt);
    SetForegroundWindow(g_hwnd);
    int cmd = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, g_hwnd, NULL);
    DestroyMenu(m); /* サブメニューも一緒に破棄される */
    if (cmd >= MENU_CARD0 && cmd < MENU_CARD0 + N_CARDS)
    {
        News_SetCardStyle(cmd - MENU_CARD0);
        return;
    }
    if (cmd >= MENU_SHAPE0 && cmd < MENU_SHAPE0 + N_SHAPES)
    {
        News_SetThumbShape(cmd - MENU_SHAPE0);
        return;
    }
    switch (cmd)
    {
    case MENU_THUMBS:
        News_SetThumbs(!g_thumbs);
        break;
    case MENU_REFRESH:
        News_Refresh();
        break;
    case MENU_MOVABLE:
        News_SetMovable(!g_movable);
        break;
    case MENU_HIDE:
        News_SetEnabled(FALSE); /* 窓が破棄されるので、これ以降触らない */
        break;
    case MENU_SETTINGS:
        Settings_OpenPage(12);
        break;
    }
}

static LRESULT CALLBACK NewsProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m)
    {
    case WM_WINDOWPOSCHANGING:
        if (!g_placing)
            ((WINDOWPOS *)l)->flags |= SWP_NOZORDER;
        return 0;
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_NCHITTEST:
        return g_movable ? HTCAPTION : HTCLIENT;
    case WM_SETCURSOR:
    {
        POINT p;
        GetCursorPos(&p);
        ScreenToClient(h, &p);
        int row = HitRow(p.x, p.y);
        SetHover(h, row);
        SetCursor(LoadCursor(NULL, row >= 0 ? IDC_HAND : (LOWORD(l) == HTCAPTION ? IDC_SIZEALL : IDC_ARROW)));
        return TRUE;
    }
    case WM_NCLBUTTONDOWN:
        if (w == HTCAPTION) /* ドラッグ移動できるとき: ほぼ動かさずに離したら「クリック」とみなして記事を開く */
        {
            POINT p0, p1;
            GetCursorPos(&p0);
            LRESULT r = DefWindowProcW(h, m, w, l); /* 離すまで戻らない */
            if (!g_hwnd)
                return r;
            GetCursorPos(&p1);
            if (abs(p1.x - p0.x) <= 3 && abs(p1.y - p0.y) <= 3)
            {
                ScreenToClient(h, &p0);
                OpenArticle(HitRow(p0.x, p0.y));
            }
            return r;
        }
        break;
    case WM_NCLBUTTONDBLCLK:
        return 0;
    case WM_LBUTTONDOWN: /* ドラッグ移動オフのとき */
        g_downRow = HitRow((short)LOWORD(l), (short)HIWORD(l));
        return 0;
    case WM_LBUTTONUP:
    {
        int row = HitRow((short)LOWORD(l), (short)HIWORD(l));
        if (row >= 0 && row == g_downRow)
            OpenArticle(row);
        g_downRow = -1;
        return 0;
    }
    case WM_EXITSIZEMOVE:
    {
        RECT rc;
        GetWindowRect(h, &rc);
        g_x = rc.left;
        g_y = rc.top;
        SaveNews();
        return 0;
    }
    case WM_NEWS:
    {
        FetchRes *rs = (FetchRes *)l;
        if (rs)
        {
            if (rs->gen == g_gen) /* 配信元を変える前の古い結果は捨てる */
            {
                int oldKey = LayoutKey();
                g_fetching = FALSE;
                if (rs->ok)
                {
                    AdoptData(&rs->d);
                    g_failed = FALSE;
                    SYSTEMTIME st;
                    GetLocalTime(&st);
                    _snwprintf(g_upd, 8, L"%02d:%02d", st.wHour, st.wMinute);
                    SetTimer(h, TIMER_FETCH, FETCH_OK_MS, NULL);
                }
                else
                {
                    g_failed = TRUE; /* 前回の見出しはそのまま残す */
                    SetTimer(h, TIMER_FETCH, FETCH_RETRY_MS, NULL);
                }
                if (LayoutKey() != oldKey)
                    NewsRelayout();
                else
                    NewsRender();
                if (rs->ok)
                    StartThumbs();
                Settings_RefreshNews();
            }
            free(rs);
        }
        return 0;
    }
    case WM_NEWSTHUMB:
    {
        ThumbRes *rs = (ThumbRes *)l;
        if (rs)
        {
            if (rs->ver == g_ver && rs->idx >= 0 && rs->idx < g_data.n && !g_th[rs->idx])
            {
                g_th[rs->idx] = rs; /* 所有権を移す (free は FreeThumbs) */
                NewsRender();
            }
            else
                free(rs);
        }
        return 0;
    }
    case WM_TIMER:
        if (w == TIMER_FETCH)
        {
            SetTimer(h, TIMER_FETCH, FETCH_OK_MS, NULL);
            StartFetch();
        }
        else if (w == TIMER_Z)
            ZPlace();
        else if (w == TIMER_HOVER)
        {
            POINT p;
            GetCursorPos(&p);
            if (WindowFromPoint(p) != h)
                SetHover(h, -1);
        }
        return 0;
    case WM_NCRBUTTONDOWN:
        return 0;
    case WM_NCRBUTTONUP:
    case WM_CONTEXTMENU:
        ShowNewsMenu();
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_NCDESTROY:
        g_hwnd = NULL;
        break;
    }
    return DefWindowProcW(h, m, w, l);
}

/* ------------------------------------------------------------------ */
/* 公開関数                                                              */
/* ------------------------------------------------------------------ */
BOOL News_Enabled(void)
{
    EnsureLoaded();
    return g_on;
}

void News_SetEnabled(BOOL on)
{
    EnsureLoaded();
    on = on ? TRUE : FALSE;
    if (on == g_on)
        return;
    g_on = on;
    SaveNews();
    if (!g_ready)
        return;
    if (on)
        NewsCreate();
    else
        NewsDestroyWin();
    Settings_RefreshNews();
}

int News_SourceCount(void)
{
    EnsureLoaded();
    return SrcCount();
}

const wchar_t *News_SourceName(int i)
{
    EnsureLoaded();
    return (i >= 0 && i < SrcCount()) ? SrcName(i) : L"";
}

int News_GetSource(void)
{
    EnsureLoaded();
    return g_src;
}

void News_SetSource(int i)
{
    EnsureLoaded();
    i = ClampI(i, 0, SrcCount() - 1);
    if (i == g_src)
        return;
    g_src = i;
    g_gen++; /* 取得中の古い結果を捨てる */
    g_ver++;
    g_hover = -1;
    FreeThumbs();
    memset(&g_data, 0, sizeof(g_data));
    g_upd[0] = 0;
    g_failed = FALSE;
    SaveNews();
    if (g_hwnd)
    {
        NewsRelayout();
        SetTimer(g_hwnd, TIMER_FETCH, FETCH_OK_MS, NULL);
        StartFetch();
    }
    Settings_RefreshNews();
}

int News_GetCountIdx(void)
{
    EnsureLoaded();
    return g_cnt;
}

void News_SetCountIdx(int i)
{
    EnsureLoaded();
    i = ClampI(i, 0, N_COUNTS - 1);
    if (i == g_cnt)
        return;
    g_cnt = i;
    SaveNews();
    NewsRelayout();
    StartThumbs(); /* 件数を増やしたとき、新しく見える分の画像を取る */
}

BOOL News_GetThumbs(void)
{
    EnsureLoaded();
    return g_thumbs;
}

void News_SetThumbs(BOOL on)
{
    EnsureLoaded();
    on = on ? TRUE : FALSE;
    if (on == g_thumbs)
        return;
    g_thumbs = on;
    SaveNews();
    if (g_hwnd)
    {
        NewsRelayout();
        StartThumbs();
    }
}

int News_ThumbShapeCount(void) { return N_SHAPES; }

const wchar_t *News_ThumbShapeName(int i) { return (i >= 0 && i < N_SHAPES) ? kShapeName[i] : L""; }

int News_GetThumbShape(void)
{
    EnsureLoaded();
    return g_shape;
}

void News_SetThumbShape(int i)
{
    EnsureLoaded();
    i = ClampI(i, 0, N_SHAPES - 1);
    if (i == g_shape)
        return;
    g_shape = i;
    SaveNews();
    NewsRender(); /* 窓の大きさは変わらないので描き直すだけ */
}

int News_CardStyleCount(void) { return N_CARDS; }

const wchar_t *News_CardStyleName(int i) { return (i >= 0 && i < N_CARDS) ? kCardName[i] : L""; }

int News_GetCardStyle(void)
{
    EnsureLoaded();
    return g_card;
}

void News_SetCardStyle(int i)
{
    EnsureLoaded();
    i = ClampI(i, 0, N_CARDS - 1);
    if (i == g_card)
        return;
    g_card = i;
    SaveNews();
    NewsRender(); /* 窓の大きさは変わらないので描き直すだけ */
}

int News_GetSize(void)
{
    EnsureLoaded();
    return g_size;
}

void News_SetSize(int pct)
{
    EnsureLoaded();
    pct = ClampI(pct, 60, 200);
    if (pct == g_size)
        return;
    g_size = pct;
    SaveNews();
    NewsRelayout();
}

int News_GetOpacity(void)
{
    EnsureLoaded();
    return g_opa;
}

void News_SetOpacity(int pct)
{
    EnsureLoaded();
    pct = ClampI(pct, 30, 100);
    if (pct == g_opa)
        return;
    g_opa = pct;
    SaveNews();
    NewsRender();
}

BOOL News_Movable(void)
{
    EnsureLoaded();
    return g_movable;
}

void News_SetMovable(BOOL on)
{
    EnsureLoaded();
    g_movable = on ? TRUE : FALSE;
    SaveNews();
    Settings_RefreshNews();
}

void News_ResetPosition(void)
{
    EnsureLoaded();
    g_x = g_y = POS_AUTO;
    if (g_hwnd)
    {
        AutoPos();
        ClampToWork();
        SetWindowPos(g_hwnd, NULL, g_x, g_y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
    SaveNews();
}

void News_Refresh(void)
{
    EnsureLoaded();
    if (!g_hwnd)
        return;
    g_failed = FALSE;
    StartFetch();
    NewsRender();
}

/* 設定ページに出す、取得の状況 */
void News_Status(wchar_t *out, int cch)
{
    EnsureLoaded();
    if (!g_on)
        _snwprintf(out, cch, L"ニュースの表示がオフです");
    else if (g_data.n > 0 && g_failed)
        _snwprintf(out, cch, L"更新に失敗しました (最終更新 %s)", g_upd[0] ? g_upd : L"-");
    else if (g_data.n > 0)
        _snwprintf(out, cch, L"最終更新 %s%s", g_upd[0] ? g_upd : L"-", g_fetching ? L"  ·  更新中…" : L"");
    else if (g_failed)
        _snwprintf(out, cch, L"取得できませんでした。ネットワーク接続を確認してください");
    else
        _snwprintf(out, cch, L"取得中…");
    out[cch - 1] = 0;
}

void News_Init(HINSTANCE hInst)
{
    g_hInst = hInst;
    EnsureLoaded();

    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = NewsProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = L"PromNewsWnd";
    RegisterClassExW(&wc);

    g_ready = TRUE;
    NewsCreate();
    if (g_hwnd)
        SaveNews();
}

void News_Shutdown(void)
{
    g_ready = FALSE;
    NewsDestroyWin();
    FreeThumbs();
    FreeFonts();
}