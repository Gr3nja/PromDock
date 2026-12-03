/*
 * currency.c - PromDock のデスクトップ仮想通貨レート ウィジェット (promdock.c ほかと同じ exe にビルド)
 *
 *     cl ... /Febuild\PromDock.exe promdock.c ... weather.c currency.c ... /link /SUBSYSTEM:WINDOWS
 *
 * 機能:
 *   - デスクトップに半透明の仮想通貨レートを置く
 *       データは CoinGecko の公開API (https://www.coingecko.com / 無料・APIキー不要) から WinHTTP で取得
 *       価格・24時間の増減率・24時間の高値/安値・7日間のチャート (スパークライン) が1回のリクエストで取れる
 *       取得は別スレッド。5分ごとに自動更新 (失敗したら2分後に再試行)。前回の結果は currency.ini にキャッシュ
 *       ※ 無料枠は回数制限があるので、更新間隔を短くしないこと (手動の「今すぐ更新」も15秒に1回まで)
 *   - 通貨: BTC / ETH / XRP / SOL / DOGE / ADA / BNB / LTC / AVAX / DOT / LINK / TRX から複数選択
 *           ＋ CoinGecko の検索で好きな通貨を追加できる (最大 30 通貨。追加分は currency.ini の custom_N に保存)
 *   - チャートの期間: 1日 / 7日 / 1か月 / 1年 / 5年 / 全期間
 *   - ウィジェットは最大 8 個まで同時に出せる。デザイン・テーマ・表示する通貨・メイン通貨・期間・上昇下降の色・
 *     大きさ・背景の濃さ・位置・ドラッグ可否は、ウィジェットごとに別々 (通貨の一覧・換算先・取得したレートは共通)
 *     設定ページで「編集するウィジェット」を選んで変える。右クリックしたウィジェットも編集対象になる
 *       1日・1か月・1年 = CoinGecko の market_chart (無料枠は過去365日まで)
 *       5年・全期間     = CryptoCompare の histoday (通貨記号で検索。無料枠で取れない通貨は「取得できません」)
 *       7日 = 価格取得と同じリクエストで取れる (追加の通信なし)。それ以外は表示中の通貨だけ追加で取得する
 *           1通貨だけ見せるデザインでは「メイン通貨」を表示
 *   - 換算先: 円 (JPY) / ドル (USD)
 *   - 上昇・下降の色: 緑↑赤↓ / 赤↑緑↓ (日本の株式アプリ風)
 *   - デザイン (variant) = 並べ方:
 *       0:カード / 1:リスト / 2:ウォッチ (リスト+チャート) / 3:チャート (大) / 4:ストリップ (横並び) /
 *       5:ミニ / 6:細字 (大・背景なし) / 7:ボード (複数・背景なし)
 *   - テーマ (theme) = 背景の配色 (0〜5 のデザインに適用):
 *       0:スタンダード / 1:ネオン / 2:オーロラ / 3:ノワール  (3つは weather.c / ドックと同じ配色)
 *   - 最奥 (壁紙のすぐ上) に置く。ドラッグ移動可 (ロック可)、位置は自動保存
 *   - 右クリック: デザイン / テーマ / 通貨 / メイン通貨 / 換算 / 色 / 今すぐ更新 / ドラッグ移動 / 消す
 *   - 設定は exe と同じフォルダの currency.ini に保存
 *       [Currency]
 *       enabled=1
 *       variant=0     (0〜7)
 *       theme=0       (0〜3)
 *       coins=15      (表示する通貨のビット: bit0=BTC bit1=ETH bit2=XRP bit3=SOL ... 追加した通貨は 12 番以降)
 *       range=1       (チャートの期間 0:1日 1:7日 2:1か月 3:1年 4:5年 5:全期間)
 *     ※ ウィジェットごとの設定は [W0] [W1] ... [W7] に入る (上のキーはその中身)。[Currency] には enabled(全体のオン/オフ)・vs・widgets(個数)・
 *       custom_N・キャッシュが入る。以前の版の [Currency] の値は、1つ目のウィジェットの初期値として読み込む
 *       custom_n=2    custom_0=pepe|PEPE|Pepe   (検索して追加した通貨: id|記号|名前)
 *       main=0        (メイン通貨の番号)
 *       vs=0          (0:JPY / 1:USD)
 *       updown=0      (0:上昇=緑 / 1:上昇=赤)
 *       size=100      (%)
 *       opacity=78    (%)
 *       movable=1
 *       x=...  y=...
 *
 * 外部 (promdock.c / setting.c) から呼ぶ関数:
 *     Currency_Init(hInst) / Currency_Shutdown()
 *     Currency_Enabled / _SetEnabled
 *     Currency_VariantCount / _VariantName / _GetVariant / _SetVariant
 *     Currency_ThemeCount / _ThemeName / _GetTheme / _SetTheme
 *     Currency_CoinCount / _CoinName / _CoinFullName / _CoinSelected / _SetCoinSelected / _GetMain / _SetMain
 *     Currency_GetVs / _SetVs, Currency_GetUpDown / _SetUpDown
 *     Currency_GetSize / _SetSize, _GetOpacity / _SetOpacity
 *     Currency_Movable / _SetMovable / _ResetPosition
 *     Currency_RangeCount / _RangeName / _GetRange / _SetRange
 *     Currency_SearchAdd (検索ダイアログ) / Currency_CoinIsCustom / Currency_RemoveCoin
 *     Currency_Refresh / Currency_Status
 *   ※ Settings_Init() は Currency_Init() より先に走るので、設定の変更は初期化前に呼ばれても安全。
 *   ※ 設定ページは setting.c の「通貨」ページ (Settings_OpenPage(11))。右クリックメニューからも開ける。
 */
#define _CRT_SECURE_NO_WARNINGS
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include <windows.h>
#include <winhttp.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "winhttp.lib")
#endif

/* setting.c */
void Settings_RefreshCurrency(void);
void Settings_OpenPage(int page); /* 11: 通貨のページ */

/* このファイルが公開する関数 */
void Currency_Init(HINSTANCE hInst);
void Currency_Shutdown(void);
BOOL Currency_Enabled(void);
void Currency_SetEnabled(BOOL on);
int Currency_VariantCount(void);
const wchar_t *Currency_VariantName(int i);
int Currency_GetVariant(void);
void Currency_SetVariant(int v);
int Currency_ThemeCount(void);
const wchar_t *Currency_ThemeName(int i);
int Currency_GetTheme(void);
void Currency_SetTheme(int t);
int Currency_CoinCount(void);
const wchar_t *Currency_CoinName(int i);
const wchar_t *Currency_CoinFullName(int i);
BOOL Currency_CoinSelected(int i);
void Currency_SetCoinSelected(int i, BOOL on);
int Currency_GetMain(void);
void Currency_SetMain(int i);
int Currency_GetVs(void);
void Currency_SetVs(int vs);
int Currency_GetUpDown(void);
void Currency_SetUpDown(int ud);
int Currency_GetSize(void);
void Currency_SetSize(int pct);
int Currency_GetOpacity(void);
void Currency_SetOpacity(int pct);
BOOL Currency_Movable(void);
void Currency_SetMovable(BOOL on);
void Currency_ResetPosition(void);
int Currency_RangeCount(void);
const wchar_t *Currency_RangeName(int i);
int Currency_GetRange(void);
void Currency_SetRange(int r);
BOOL Currency_CoinIsCustom(int i);
BOOL Currency_RemoveCoin(int i);
int Currency_SearchAdd(HWND owner);
int Currency_WidgetCount(void);
int Currency_GetSelected(void);
void Currency_SetSelected(int i);
int Currency_AddWidget(void);
BOOL Currency_RemoveWidget(void);
BOOL Currency_WidgetOn(void);
void Currency_SetWidgetOn(BOOL on);
void Currency_Refresh(void);
void Currency_Status(wchar_t *out, int cch);

/* 使うフォントの優先順 (weather.c / clock.c と同じ) */
static const wchar_t *const CC_FONTS[] = {L"Hiragino Maru Gothic ProN", L"ヒラギノ丸ゴシック ProN", L"Kosugi Maru",
                                          L"M PLUS Rounded 1c", L"Yu Gothic UI", L"Meiryo UI", L"Segoe UI"};
#define TIMER_Z 2     /* 最奥の位置を保つための見張り */
#define TIMER_FETCH 3 /* 自動更新 */
#define TIMER_JOBS 4  /* チャートの追加取得 (期間・通貨を変えた直後に少し待ってからまとめて取る) */
#define WM_CURRENCY (WM_APP + 2)
#define POS_AUTO 0x7fffffff
#define FETCH_OK_MS (5 * 60 * 1000)
#define FETCH_RETRY_MS (2 * 60 * 1000)
#define FETCH_MIN_GAP_MS 15000 /* 手動更新の最短間隔 */
#define PI_F 3.14159265f

#define N_VARIANTS 8
#define V_CARD 0
#define V_LIST 1
#define V_WATCH 2
#define V_CHART 3
#define V_STRIP 4
#define V_MINI 5
#define V_THIN 6  /* 背景なし */
#define V_BOARD 7 /* 背景なし */
#define N_THEMES 4

#define MENU_VS_JPY 1
#define MENU_VS_USD 2
#define MENU_REFRESH 3
#define MENU_MOVABLE 4
#define MENU_HIDE 5
#define MENU_UD_GREEN 6
#define MENU_UD_RED 7
#define MENU_SETTINGS 8
#define MENU_SEARCH 9
#define MENU_WADD 10
#define MENU_WDEL 11
#define MENU_RANGE 500 /* 500+番号: チャートの期間 */
#define MENU_VAR 100   /* 100+番号: デザイン */
#define MENU_THEME 200 /* 200+番号: テーマ */
#define MENU_COIN 300  /* 300+番号: 通貨の表示 ON/OFF */
#define MENU_MAIN 400  /* 400+番号: メイン通貨 */

/* ------------------------------------------------------------------ */
/* 通貨の一覧                                                            */
/* ------------------------------------------------------------------ */
typedef struct
{
    wchar_t sym[16], name[48];
    char id[64];     /* CoinGecko の id */
    uint8_t r, g, b; /* バッジの色 */
    BOOL custom;     /* 検索して追加した通貨 */
} Coin;

typedef struct
{
    const wchar_t *sym, *name;
    const char *id;
    uint8_t r, g, b;
} BaseCoin;

static const BaseCoin kBase[] = {
    {L"BTC", L"Bitcoin", "bitcoin", 247, 147, 26},
    {L"ETH", L"Ethereum", "ethereum", 98, 126, 234},
    {L"XRP", L"XRP", "ripple", 52, 120, 190},
    {L"SOL", L"Solana", "solana", 153, 69, 255},
    {L"DOGE", L"Dogecoin", "dogecoin", 194, 166, 51},
    {L"ADA", L"Cardano", "cardano", 52, 104, 209},
    {L"BNB", L"BNB", "binancecoin", 243, 186, 47},
    {L"LTC", L"Litecoin", "litecoin", 120, 140, 170},
    {L"AVAX", L"Avalanche", "avalanche-2", 232, 65, 66},
    {L"DOT", L"Polkadot", "polkadot", 230, 0, 122},
    {L"LINK", L"Chainlink", "chainlink", 42, 90, 218},
    {L"TRX", L"TRON", "tron", 239, 0, 39},
};
#define N_BASE ((int)(sizeof(kBase) / sizeof(kBase[0])))
#define MAX_COINS 30 /* 標準 12 + 追加 18 (表示のビットを int に収めるため 31 未満) */

static Coin g_coins[MAX_COINS];
static int g_nCoins;
#define kCoins g_coins
#define N_COINS g_nCoins
#define ALL_MASK ((int)((1u << g_nCoins) - 1))
#define DEF_MASK 0x0F /* BTC ETH XRP SOL */

static const wchar_t *const kVsName[2] = {L"JPY", L"USD"};
static const wchar_t *const kVsKey[2] = {L"jpy", L"usd"};
static const char *const kVsApi[2] = {"jpy", "usd"};

/* ------------------------------------------------------------------ */
/* 状態                                                                  */
/* ------------------------------------------------------------------ */
typedef struct
{
    uint8_t *p; /* 白文字のアルファマスク */
    int w, h;
} Mask;

#define MAXSP 56 /* チャートの点の数 (取得した点を間引く) */
typedef struct
{
    BOOL valid;
    double price, chg, hi, lo; /* chg: 24時間の増減率 (%) */
} CoinData;

/* チャートの期間 */
#define N_RANGES 6
#define R_1D 0
#define R_7D 1
#define R_1M 2
#define R_1Y 3
#define R_5Y 4
#define R_ALL 5
static const wchar_t *const kRangeName[N_RANGES] = {L"1日", L"7日", L"1か月", L"1年", L"5年", L"全期間"};
static const wchar_t *const kRangeLbl[N_RANGES] = {L"1日間", L"7日間", L"1か月間", L"1年間", L"5年間", L"全期間"};

typedef struct
{
    int n;
    float sp[MAXSP];
    DWORD tick; /* 取得した時刻 (GetTickCount)。0 = キャッシュから読んだだけ */
    BOOL fail;  /* 最後の取得に失敗した */
} Chart;

static HINSTANCE g_hInst;
static BOOL g_ready, g_loaded;
static wchar_t g_ini[MAX_PATH];
static float g_dpi = 1.0f;

/* ウィジェット 1 つぶんの状態。最大 8 個を同時に出せる */
#define MAX_WIDGETS 8
typedef struct
{
    BOOL on, movable, placing;
    int var, theme, mask, main, ud, size, opa, x, y, range;
    HWND hwnd;
    HDC dc;
    HBITMAP dib, old;
    uint32_t *bits;
    int cw, chh; /* 窓の大きさ */
    HFONT fBig, fMid, fMidB, fSm, fSmB;
} Widget;

static Widget g_wd[MAX_WIDGETS];
static int g_nW = 1;          /* ウィジェットの数 */
static Widget *CW = &g_wd[0]; /* いま操作している (描いている) ウィジェット。入り口ごとに必ず設定する */
static int g_sel;             /* 設定ページで編集しているウィジェット */
static BOOL g_master = TRUE;  /* 全体のオン/オフ */
static int g_vs;              /* 換算先 (全ウィジェット共通) */
static HWND g_ctl;            /* 取得結果とタイマーを受ける、表示のない窓 */

/* 以降の描画・設定のコードは、これらを通して「いま操作中のウィジェット」を読み書きする */
#define g_on (CW->on)
#define g_movable (CW->movable)
#define g_placing (CW->placing)
#define g_var (CW->var)
#define g_theme (CW->theme)
#define g_mask (CW->mask)
#define g_main (CW->main)
#define g_ud (CW->ud)
#define g_size (CW->size)
#define g_opa (CW->opa)
#define g_x (CW->x)
#define g_y (CW->y)
#define g_range (CW->range)
#define g_hwnd (CW->hwnd)
#define g_dc (CW->dc)
#define g_dib (CW->dib)
#define g_old (CW->old)
#define g_bits (CW->bits)
#define g_W (CW->cw)
#define g_H (CW->chh)
#define g_fBig (CW->fBig)
#define g_fMid (CW->fMid)
#define g_fMidB (CW->fMidB)
#define g_fSm (CW->fSm)
#define g_fSmB (CW->fSmB)

static void InitWidget(Widget *w)
{
    memset(w, 0, sizeof(*w));
    w->on = TRUE;
    w->movable = TRUE;
    w->mask = DEF_MASK;
    w->size = 100;
    w->opa = 78;
    w->x = w->y = POS_AUTO;
    w->range = R_7D;
}

static CoinData g_coin[MAX_COINS];
static Chart g_ch[MAX_COINS][N_RANGES];
static wchar_t g_upd[8]; /* 最終更新 "HH:MM" */
static int g_gen;        /* 換算先を変えるたびに増やす (古い取得結果を捨てるため) */
static int g_inflight;
static BOOL g_failed;
static DWORD g_lastHttp, g_lastFetchTick;

/* 文字色 (背景を描くときに決まる) */
static float g_tc[3] = {248, 248, 250}, g_ac[3] = {214, 184, 132}, g_dc3[3] = {238, 238, 240};

static int ClampI(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static float Clamp01(float x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }
static float Lerpf(float a, float b, float t) { return a + (b - a) * t; }
static int S(float v) { return (int)(v * g_dpi + 0.5f); }
static float U(float v) { return v * g_dpi * g_size / 100.0f; } /* 大きさ(%) を反映した 論理px -> デバイスpx */
static int Ui(float v) { return (int)(U(v) + 0.5f); }

/* 表示する通貨の番号を順に集める (何も選ばれていなければメイン通貨)。返り値は個数 */
static int DispList(int *idx, int maxn)
{
    int n = 0;
    for (int i = 0; i < N_COINS && n < maxn; i++)
        if ((g_mask >> i) & 1)
            idx[n++] = i;
    if (n == 0)
        idx[n++] = g_main;
    return n;
}

static BOOL AnyWin(void)
{
    for (int k = 0; k < g_nW; k++)
        if (g_wd[k].hwnd)
            return TRUE;
    return FALSE;
}

/* 取得する通貨: 出ているウィジェット全部が使う通貨の合計 */
static int FetchMask(void)
{
    int m = 0;
    for (int k = 0; k < g_nW; k++)
        if (g_wd[k].hwnd)
            m |= g_wd[k].mask | (1 << g_wd[k].main);
    return m & ALL_MASK;
}

static int RowsMax(int var)
{
    switch (var)
    {
    case V_LIST:
    case V_WATCH:
        return 5;
    case V_STRIP:
        return 4;
    case V_BOARD:
        return 6;
    }
    return 1;
}

/* ------------------------------------------------------------------ */
/* 保存 / 読み込み (currency.ini)                                         */
/* ------------------------------------------------------------------ */
static void WSec(int i, wchar_t *sec) { _snwprintf(sec, 8, L"W%d", i); }

static void SaveWidget(const Widget *w)
{
    wchar_t sec[8], v[48];
    WSec((int)(w - g_wd), sec);
#define PUTW(key, val)                                  \
    do                                                  \
    {                                                   \
        _snwprintf(v, 48, L"%d", (int)(val));           \
        WritePrivateProfileStringW(sec, key, v, g_ini); \
    } while (0)
    PUTW(L"enabled", w->on);
    PUTW(L"variant", w->var);
    PUTW(L"theme", w->theme);
    PUTW(L"coins", w->mask);
    PUTW(L"main", w->main);
    PUTW(L"updown", w->ud);
    PUTW(L"size", w->size);
    PUTW(L"opacity", w->opa);
    PUTW(L"range", w->range);
    PUTW(L"movable", w->movable);
    PUTW(L"x", w->x);
    PUTW(L"y", w->y);
#undef PUTW
}

static void SaveGlobal(void)
{
    wchar_t v[48];
    _snwprintf(v, 48, L"%d", (int)g_master);
    WritePrivateProfileStringW(L"Currency", L"enabled", v, g_ini);
    _snwprintf(v, 48, L"%d", g_vs);
    WritePrivateProfileStringW(L"Currency", L"vs", v, g_ini);
    _snwprintf(v, 48, L"%d", g_nW);
    WritePrivateProfileStringW(L"Currency", L"widgets", v, g_ini);
}

/* いま操作中のウィジェットと、全体の設定を保存 */
static void SaveCurrency(void)
{
    SaveGlobal();
    SaveWidget(CW);
}

/* 全ウィジェットを保存し直す (個数が変わったとき。使われなくなった節は消す) */
static void SaveAllWidgets(void)
{
    SaveGlobal();
    for (int i = 0; i < g_nW; i++)
        SaveWidget(&g_wd[i]);
    for (int i = g_nW; i < MAX_WIDGETS; i++)
    {
        wchar_t sec[8];
        WSec(i, sec);
        WritePrivateProfileStringW(sec, NULL, NULL, g_ini);
    }
}

static BOOL NextNum(const wchar_t **p, double *v)
{
    wchar_t *e;
    double x = wcstod(*p, &e);
    if (e == *p)
        return FALSE;
    *v = x;
    *p = e;
    if (**p == L',')
        (*p)++;
    return TRUE;
}

/* ---- 通貨の一覧 (標準 + 検索で追加した通貨) ---- */
static BOOL IdOk(const char *id)
{
    size_t n = strlen(id);
    if (n == 0 || n > 60)
        return FALSE;
    for (; *id; id++)
    {
        char ch = *id;
        if (!((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '-' || ch == '_' || ch == '.'))
            return FALSE;
    }
    return TRUE;
}

/* "shiba-inu" -> "Shiba Inu" */
static void PrettyName(const char *id, wchar_t *out, int cch)
{
    int o = 0;
    BOOL up = TRUE;
    for (; *id && o < cch - 1; id++)
    {
        char ch = *id;
        if (ch == '-' || ch == '_')
        {
            out[o++] = L' ';
            up = TRUE;
            continue;
        }
        out[o++] = (wchar_t)((up && ch >= 'a' && ch <= 'z') ? ch - 32 : ch);
        up = FALSE;
    }
    out[o] = 0;
}

static void CustomColor(const char *id, uint8_t *r, uint8_t *g, uint8_t *b)
{
    unsigned h = 2166136261u;
    for (const char *p = id; *p; p++)
        h = (h ^ (unsigned char)*p) * 16777619u;
    float hue = (float)(h % 360) / 60.0f, s = 0.55f, v = 0.88f;
    int i = (int)hue;
    float f = hue - i, p = v * (1 - s), q = v * (1 - s * f), t = v * (1 - s * (1 - f));
    float R, G, B;
    switch (i % 6)
    {
    case 0:
        R = v, G = t, B = p;
        break;
    case 1:
        R = q, G = v, B = p;
        break;
    case 2:
        R = p, G = v, B = t;
        break;
    case 3:
        R = p, G = q, B = v;
        break;
    case 4:
        R = t, G = p, B = v;
        break;
    default:
        R = v, G = p, B = q;
        break;
    }
    *r = (uint8_t)(R * 255), *g = (uint8_t)(G * 255), *b = (uint8_t)(B * 255);
}

/* ini は ANSI で保存されるので、記号と名前は ASCII の範囲だけ使う (外れたら id から作る) */
static BOOL AsciiOk(const wchar_t *s)
{
    for (; *s; s++)
        if (*s < 0x20 || *s > 0x7e || *s == L'|')
            return FALSE;
    return TRUE;
}

static int AppendCoin(const char *id, const wchar_t *sym, const wchar_t *name, BOOL custom)
{
    if (g_nCoins >= MAX_COINS)
        return -1;
    Coin *k = &g_coins[g_nCoins];
    memset(k, 0, sizeof(*k));
    strncpy(k->id, id, 63);
    if (sym && sym[0] && AsciiOk(sym))
        wcsncpy(k->sym, sym, 15);
    else
    {
        PrettyName(id, k->sym, 7);
    }
    for (wchar_t *p = k->sym; *p; p++)
        if (*p >= L'a' && *p <= L'z')
            *p = (wchar_t)(*p - 32);
    if (name && name[0] && AsciiOk(name))
        wcsncpy(k->name, name, 47);
    else
        PrettyName(id, k->name, 47);
    CustomColor(id, &k->r, &k->g, &k->b);
    k->custom = custom;
    return g_nCoins++;
}

static void SaveCoinList(void)
{
    wchar_t key[24], v[160];
    int nc = g_nCoins - N_BASE;
    _snwprintf(v, 24, L"%d", nc);
    WritePrivateProfileStringW(L"Currency", L"custom_n", v, g_ini);
    for (int k = 0; k < MAX_COINS - N_BASE; k++)
    {
        _snwprintf(key, 24, L"custom_%d", k);
        if (k < nc)
        {
            const Coin *c = &g_coins[N_BASE + k];
            _snwprintf(v, 160, L"%hs|%s|%s", c->id, c->sym, c->name);
            v[159] = 0;
            WritePrivateProfileStringW(L"Currency", key, v, g_ini);
        }
        else
            WritePrivateProfileStringW(L"Currency", key, NULL, g_ini);
    }
}

static void LoadCoins(void)
{
    g_nCoins = 0;
    for (int i = 0; i < N_BASE; i++)
    {
        Coin *k = &g_coins[g_nCoins++];
        memset(k, 0, sizeof(*k));
        wcsncpy(k->sym, kBase[i].sym, 15);
        wcsncpy(k->name, kBase[i].name, 47);
        strncpy(k->id, kBase[i].id, 63);
        k->r = kBase[i].r, k->g = kBase[i].g, k->b = kBase[i].b;
    }
    int nc = (int)GetPrivateProfileIntW(L"Currency", L"custom_n", 0, g_ini);
    nc = ClampI(nc, 0, MAX_COINS - N_BASE);
    for (int k = 0; k < nc; k++)
    {
        wchar_t key[24], v[160];
        _snwprintf(key, 24, L"custom_%d", k);
        GetPrivateProfileStringW(L"Currency", key, L"", v, 160, g_ini);
        wchar_t *p1 = wcschr(v, L'|');
        if (!p1)
            continue;
        *p1++ = 0;
        wchar_t *p2 = wcschr(p1, L'|');
        if (!p2)
            continue;
        *p2++ = 0;
        char id[64];
        int n = 0;
        for (const wchar_t *q = v; *q && n < 63; q++)
            id[n++] = *q < 0x80 ? (char)*q : '?';
        id[n] = 0;
        BOOL dup = FALSE;
        for (int i = 0; i < g_nCoins; i++)
            dup = dup || strcmp(g_coins[i].id, id) == 0;
        if (IdOk(id) && !dup)
            AppendCoin(id, p1, p2, TRUE);
    }
}

static void CacheKey(wchar_t *key, int cch, const wchar_t *kind, int vs, int r, const char *id)
{
    _snwprintf(key, cch, L"%s_%s_%d_%hs", kind, kVsKey[vs], r, id);
    key[cch - 1] = 0;
}

/* 価格の取得結果のキャッシュ (起動直後でも前回のレートをすぐに出すため)。換算先と通貨 id ごとに別のキー */
static void SaveCoinCache(int i)
{
    const CoinData *d = &g_coin[i];
    if (!d->valid)
        return;
    wchar_t key[128], buf[160];
    _snwprintf(buf, 160, L"%.8g,%.4f,%.8g,%.8g", d->price, d->chg, d->hi, d->lo);
    buf[159] = 0;
    CacheKey(key, 128, L"cache", g_vs, 0, g_coins[i].id);
    WritePrivateProfileStringW(L"Currency", key, buf, g_ini);
}

static void SaveChartCache(int i, int r)
{
    const Chart *c = &g_ch[i][r];
    if (c->n < 2)
        return;
    wchar_t key[128], buf[1024];
    int o = _snwprintf(buf, 1024, L"%d", c->n);
    for (int k = 0; k < c->n && o > 0 && o < 1000; k++)
        o += _snwprintf(buf + o, 1024 - o, L",%.8g", (double)c->sp[k]);
    buf[1023] = 0;
    CacheKey(key, 128, L"chart", g_vs, r, g_coins[i].id);
    WritePrivateProfileStringW(L"Currency", key, buf, g_ini);
}

static void SaveUpdCache(void)
{
    wchar_t key[40];
    _snwprintf(key, 40, L"cache_upd_%s", kVsKey[g_vs]);
    WritePrivateProfileStringW(L"Currency", key, g_upd, g_ini);
}

static void LoadCache(void)
{
    wchar_t key[128], buf[1024];
    for (int i = 0; i < g_nCoins; i++)
    {
        CacheKey(key, 128, L"cache", g_vs, 0, g_coins[i].id);
        GetPrivateProfileStringW(L"Currency", key, L"", buf, 1024, g_ini);
        if (buf[0])
        {
            const wchar_t *p = buf;
            double a[4];
            BOOL ok = TRUE;
            for (int k = 0; k < 4 && ok; k++)
                ok = NextNum(&p, &a[k]);
            if (ok && a[0] > 0)
            {
                CoinData d;
                memset(&d, 0, sizeof(d));
                d.price = a[0], d.chg = a[1], d.hi = a[2], d.lo = a[3];
                d.valid = TRUE;
                g_coin[i] = d;
            }
        }
        for (int r = 0; r < N_RANGES; r++)
        {
            CacheKey(key, 128, L"chart", g_vs, r, g_coins[i].id);
            GetPrivateProfileStringW(L"Currency", key, L"", buf, 1024, g_ini);
            if (!buf[0])
                continue;
            const wchar_t *p = buf;
            double nn;
            if (!NextNum(&p, &nn) || nn < 2 || nn > MAXSP)
                continue;
            Chart c;
            memset(&c, 0, sizeof(c));
            c.n = (int)nn;
            for (int k = 0; k < c.n; k++)
            {
                double s;
                if (!NextNum(&p, &s))
                {
                    c.n = 0;
                    break;
                }
                c.sp[k] = (float)s;
            }
            if (c.n >= 2)
                g_ch[i][r] = c;
        }
    }
    _snwprintf(key, 40, L"cache_upd_%s", kVsKey[g_vs]);
    GetPrivateProfileStringW(L"Currency", key, L"", g_upd, 8, g_ini);
}

/* [Wn] の値を読む。1つ目のウィジェットは、以前の版の [Currency] の値も初期値として使う */
static BOOL WGet(int i, const wchar_t *key, int *out)
{
    wchar_t sec[8], b[32];
    WSec(i, sec);
    GetPrivateProfileStringW(sec, key, L"\x01", b, 32, g_ini);
    if (b[0] == 1 && i == 0)
        GetPrivateProfileStringW(L"Currency", key, L"\x01", b, 32, g_ini);
    if (b[0] == 1 || !b[0])
        return FALSE;
    *out = _wtoi(b);
    return TRUE;
}

static void LoadWidget(int i)
{
    Widget *w = &g_wd[i];
    wchar_t sec[8];
    int v;
    WSec(i, sec);
    InitWidget(w);
    w->on = GetPrivateProfileIntW(sec, L"enabled", 1, g_ini) != 0;
    if (WGet(i, L"variant", &v))
        w->var = ClampI(v, 0, N_VARIANTS - 1);
    if (WGet(i, L"theme", &v))
        w->theme = ClampI(v, 0, N_THEMES - 1);
    if (WGet(i, L"coins", &v))
        w->mask = v & ALL_MASK;
    if (WGet(i, L"main", &v))
        w->main = ClampI(v, 0, N_COINS - 1);
    if (WGet(i, L"updown", &v))
        w->ud = v ? 1 : 0;
    if (WGet(i, L"size", &v))
        w->size = ClampI(v, 60, 200);
    if (WGet(i, L"opacity", &v))
        w->opa = ClampI(v, 30, 100);
    if (WGet(i, L"range", &v))
        w->range = ClampI(v, 0, N_RANGES - 1);
    if (WGet(i, L"movable", &v))
        w->movable = v != 0;
    if (WGet(i, L"x", &v))
        w->x = v;
    if (WGet(i, L"y", &v))
        w->y = v;
}

static void EnsureLoaded(void)
{
    if (g_loaded)
        return;
    g_loaded = TRUE;
    HDC scr = GetDC(NULL);
    g_dpi = GetDeviceCaps(scr, LOGPIXELSX) / 96.0f;
    ReleaseDC(NULL, scr);

    GetModuleFileNameW(NULL, g_ini, MAX_PATH);
    wchar_t *slash = wcsrchr(g_ini, L'\\');
    if (slash)
        wcscpy(slash + 1, L"currency.ini");
    else
        wcscpy(g_ini, L"currency.ini");

    /* 初回から表示する (enabled の初期値は 1) */
    LoadCoins();
    g_master = GetPrivateProfileIntW(L"Currency", L"enabled", 1, g_ini) != 0;
    g_vs = GetPrivateProfileIntW(L"Currency", L"vs", 0, g_ini) ? 1 : 0;
    g_nW = ClampI((int)GetPrivateProfileIntW(L"Currency", L"widgets", 1, g_ini), 1, MAX_WIDGETS);
    for (int i = 0; i < g_nW; i++)
        LoadWidget(i);
    CW = &g_wd[0];
    LoadCache();
}

/* 公開関数の入り口: 設定ページで選んでいるウィジェットを操作対象にする */
static void Sel(void)
{
    EnsureLoaded();
    CW = &g_wd[g_sel];
}

/* ------------------------------------------------------------------ */
/* レートの取得 (WinHTTP + CoinGecko)                                      */
/* ------------------------------------------------------------------ */
/* HTTPS GET。成功したら本文 (NUL 終端) を malloc して返す。status には HTTP ステータスを返す */
static BOOL HttpGet(const wchar_t *host, const wchar_t *path, char **out, DWORD *status)
{
    BOOL ok = FALSE;
    char *buf = NULL;
    size_t len = 0, cap = 0;
    *status = 0;
    HINTERNET s = WinHttpOpen(L"PromDock/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME,
                              WINHTTP_NO_PROXY_BYPASS, 0);
    if (!s)
        return FALSE;
    WinHttpSetTimeouts(s, 5000, 5000, 8000, 12000);
    HINTERNET c = WinHttpConnect(s, host, INTERNET_DEFAULT_HTTPS_PORT, 0);
    HINTERNET r = c ? WinHttpOpenRequest(c, L"GET", path, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                         WINHTTP_FLAG_SECURE)
                    : NULL;
    if (r && WinHttpSendRequest(r, L"Accept: application/json\r\n", (DWORD)-1, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
        WinHttpReceiveResponse(r, NULL))
    {
        DWORD code = 0, sz = sizeof(code);
        if (WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                WINHTTP_HEADER_NAME_BY_INDEX, &code, &sz, WINHTTP_NO_HEADER_INDEX))
        {
            *status = code;
            if (code == 200)
            {
                ok = TRUE;
                for (;;)
                {
                    DWORD avail = 0, got = 0;
                    if (!WinHttpQueryDataAvailable(r, &avail) || avail == 0)
                        break;
                    if (len + avail + 1 > cap)
                    {
                        size_t nc = (len + avail + 1) * 2;
                        if (nc > 8 * 1024 * 1024)
                        {
                            ok = FALSE;
                            break;
                        }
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
    return TRUE;
}

/* "key": の次の数値 (sec 以降で最初に現れるもの) */
static BOOL NumAfter(const char *sec, const char *key, double *v)
{
    char pat[64];
    _snprintf(pat, 64, "\"%s\":", key);
    pat[63] = 0;
    const char *q = strstr(sec, pat);
    if (!q)
        return FALSE;
    q += strlen(pat);
    if (strncmp(q, "null", 4) == 0)
        return FALSE;
    *v = strtod(q, NULL);
    return TRUE;
}

/* "key":[1,2,3] の配列 */
static int ArrAfter(const char *sec, const char *key, double *out, int max)
{
    char pat[64];
    _snprintf(pat, 64, "\"%s\":[", key);
    pat[63] = 0;
    const char *q = strstr(sec, pat);
    if (!q)
        return 0;
    q += strlen(pat);
    int n = 0;
    while (*q && *q != ']' && n < max)
    {
        char *e;
        if (strncmp(q, "null", 4) == 0)
        {
            q += 4; /* 欠損は捨てる */
        }
        else
        {
            double v = strtod(q, &e);
            if (e == q)
                break;
            out[n++] = v;
            q = e;
        }
        if (*q == ',')
            q++;
    }
    return n;
}

/*
 * coins/markets の返す JSON 配列から、mask に含まれる通貨を取り出す。
 *   [{"id":"bitcoin",...,"current_price":..., "high_24h":..., "low_24h":..., "price_change_percentage_24h":...,
 *     "sparkline_in_7d":{"price":[...]}}, {"id":"ethereum", ...}]
 * 通貨ごとに「"id":"xxx" から次の {"id":" の手前まで」を切り出して調べる (js は書き換える)。
 * ids は取得を始めた時点の通貨 id の写し (取得中に一覧が変わっても安全にするため)。
 */
static int Thin(const double *v, int n, float *out)
{
    if (n < 2)
        return 0;
    int m = n < MAXSP ? n : MAXSP;
    for (int k = 0; k < m; k++)
        out[k] = (float)v[(int)((double)k * (n - 1) / (m - 1) + 0.5)];
    return m;
}

static int ParseMarkets(char *js, int mask, int ncoin, char ids[][64], CoinData *out, Chart *spk)
{
    int got = 0;
    double tmp[256]; /* 取得スレッドが同時に走ることがあるので static にしない */
    for (int i = 0; i < ncoin; i++)
    {
        if (!((mask >> i) & 1))
            continue;
        char pat[96];
        _snprintf(pat, 96, "\"id\":\"%s\"", ids[i]);
        pat[95] = 0;
        char *p = strstr(js, pat);
        if (!p)
            continue;
        char *end = strstr(p + 1, "{\"id\":\"");
        char saved = 0;
        if (end)
        {
            saved = *end;
            *end = 0;
        }
        CoinData d;
        memset(&d, 0, sizeof(d));
        double v;
        if (NumAfter(p, "current_price", &d.price) && d.price > 0)
        {
            d.chg = NumAfter(p, "price_change_percentage_24h", &v) ? v : 0.0;
            d.hi = NumAfter(p, "high_24h", &v) ? v : d.price;
            d.lo = NumAfter(p, "low_24h", &v) ? v : d.price;
            int n = ArrAfter(p, "price", tmp, 256);
            spk[i].n = Thin(tmp, n, spk[i].sp);
            d.valid = TRUE;
            out[i] = d;
            got |= 1 << i;
        }
        if (end)
            *end = saved;
    }
    return got;
}

/* market_chart の {"prices":[[時刻,価格],[時刻,価格],...]} から価格だけを取り出す */
static int ParsePrices(const char *js, double *out, int max)
{
    const char *q = strstr(js, "\"prices\":[");
    if (!q)
        return 0;
    q += 10;
    int n = 0;
    while (*q && n < max)
    {
        while (*q == ' ' || *q == ',')
            q++;
        if (*q != '[')
            break;
        q++;
        char *e;
        strtod(q, &e); /* 時刻 */
        if (e == q)
            break;
        q = e;
        if (*q == ',')
            q++;
        if (strncmp(q, "null", 4) == 0)
            q += 4;
        else
        {
            double v = strtod(q, &e);
            if (e == q)
                break;
            if (v > 0)
                out[n++] = v;
            q = e;
        }
        while (*q && *q != ']')
            q++;
        if (*q == ']')
            q++;
    }
    return n;
}

/* CryptoCompare の histoday: "close":価格 を順に集める (上場前の 0 は捨てる) */
static int ParseCloses(const char *js, double *out, int max)
{
    if (strstr(js, "\"Response\":\"Error\""))
        return 0;
    int n = 0;
    const char *q = js;
    while (n < max && (q = strstr(q, "\"close\":")) != NULL)
    {
        q += 8;
        double v = strtod(q, NULL);
        if (v > 0)
            out[n++] = v;
    }
    return n;
}

#define MAXPTS 16384
#define MAXJOB 12

/* 期間ごとのチャートを取る。1日・1か月・1年 = CoinGecko、5年・全期間 = CryptoCompare */
static BOOL FetchChart(const char *id, const wchar_t *sym, int vs, int range, Chart *out, DWORD *http)
{
    double *tmp = (double *)malloc(sizeof(double) * MAXPTS);
    if (!tmp)
        return FALSE;
    wchar_t path[300];
    char *body = NULL;
    int n = 0;
    if (range == R_5Y || range == R_ALL)
    {
        wchar_t s[20];
        int o = 0;
        for (const wchar_t *p = sym; *p && o < 16; p++)
            if ((*p >= L'A' && *p <= L'Z') || (*p >= L'0' && *p <= L'9'))
                s[o++] = *p;
        s[o] = 0;
        if (o == 0)
        {
            free(tmp);
            return FALSE;
        }
        if (range == R_5Y)
            _snwprintf(path, 300, L"/data/v2/histoday?fsym=%s&tsym=%s&limit=1825", s, kVsName[vs]);
        else /* 全期間: 4日ごとにまとめて、2000点 = 約22年ぶん */
            _snwprintf(path, 300, L"/data/v2/histoday?fsym=%s&tsym=%s&limit=2000&aggregate=4", s, kVsName[vs]);
        path[299] = 0;
        if (HttpGet(L"min-api.cryptocompare.com", path, &body, http))
        {
            n = ParseCloses(body, tmp, MAXPTS);
            free(body);
        }
    }
    else
    {
        int days = range == R_1D ? 1 : (range == R_1M ? 30 : 365);
        _snwprintf(path, 300, L"/api/v3/coins/%hs/market_chart?vs_currency=%hs&days=%d", id, kVsApi[vs], days);
        path[299] = 0;
        if (HttpGet(L"api.coingecko.com", path, &body, http))
        {
            n = ParsePrices(body, tmp, MAXPTS);
            free(body);
        }
    }
    memset(out, 0, sizeof(*out));
    out->n = Thin(tmp, n, out->sp);
    out->tick = GetTickCount();
    free(tmp);
    return out->n >= 2;
}

typedef struct
{
    HWND hwnd;
    int gen, mask, vs, ncoin;
    BOOL markets; /* 価格 (coins/markets) も取る */
    char id[MAX_COINS][64];
    wchar_t sym[MAX_COINS][16];
    int njob, jobCoin[MAXJOB], jobRange[MAXJOB];
} FetchReq;

typedef struct
{
    int gen, got;
    BOOL noMarkets;
    DWORD http;
    wchar_t upd[8];
    CoinData d[MAX_COINS];
    Chart spk[MAX_COINS]; /* 7日 (markets の sparkline) */
    int njob, jobCoin[MAXJOB], jobRange[MAXJOB];
    BOOL jobOk[MAXJOB];
    Chart jobChart[MAXJOB];
} FetchRes;

static DWORD WINAPI FetchThread(LPVOID p)
{
    FetchReq *rq = (FetchReq *)p;
    FetchRes *rs = (FetchRes *)calloc(1, sizeof(FetchRes));
    if (rs)
    {
        rs->gen = rq->gen;
        rs->noMarkets = !rq->markets;
        if (rq->markets)
        {
            wchar_t path[1500], ids[1100];
            int o = 0;
            for (int i = 0; i < rq->ncoin; i++)
            {
                if (!((rq->mask >> i) & 1))
                    continue;
                if (o > 0)
                    ids[o++] = L',';
                for (const char *c = rq->id[i]; *c && o < 1080; c++)
                    ids[o++] = (wchar_t)*c;
            }
            ids[o] = 0;
            wchar_t vs[8];
            for (int i = 0; i < 4; i++)
                vs[i] = (wchar_t)kVsApi[rq->vs][i]; /* "jpy" + NUL */
            _snwprintf(path, 1500,
                       L"/api/v3/coins/markets?vs_currency=%s&ids=%s&order=market_cap_desc&per_page=50&page=1"
                       L"&sparkline=true&price_change_percentage=24h",
                       vs, ids);
            path[1499] = 0;
            char *body = NULL;
            if (HttpGet(L"api.coingecko.com", path, &body, &rs->http))
            {
                rs->got = ParseMarkets(body, rq->mask, rq->ncoin, rq->id, rs->d, rs->spk);
                free(body);
            }
        }
        BOOL limited = rs->http == 429;
        for (int j = 0; j < rq->njob && !limited; j++)
        {
            if (j > 0 || rq->markets)
                Sleep(500); /* 無料枠の回数制限に引っかからないよう、間隔をあける */
            DWORD h = 0;
            int c = rq->jobCoin[j], r = rq->jobRange[j];
            rs->jobCoin[rs->njob] = c;
            rs->jobRange[rs->njob] = r;
            rs->jobOk[rs->njob] = FetchChart(rq->id[c], rq->sym[c], rq->vs, r, &rs->jobChart[rs->njob], &h);
            rs->njob++;
            limited = h == 429;
        }
        SYSTEMTIME st;
        GetLocalTime(&st);
        _snwprintf(rs->upd, 8, L"%02d:%02d", st.wHour, st.wMinute);
        rs->upd[7] = 0;
        if (!PostMessageW(rq->hwnd, WM_CURRENCY, 0, (LPARAM)rs))
            free(rs);
    }
    free(rq);
    return 0;
}

/* いま画面に出ている通貨 (チャートを取る対象) */
static int DisplayedCoins(int *idx)
{
    switch (g_var)
    {
    case V_CARD:
    case V_CHART:
    case V_MINI:
    case V_THIN:
        idx[0] = g_main;
        return 1;
    }
    return DispList(idx, RowsMax(g_var));
}

static BOOL NeedsChart(int var) { return var == V_CARD || var == V_WATCH || var == V_CHART; }

/* チャートが古い (または未取得) か。5分 / 30分 / 6時間 で取り直す */
static BOOL ChartStale(int coin, int r)
{
    const Chart *c = &g_ch[coin][r];
    if (c->fail && c->tick && (GetTickCount() - c->tick) < 60000u)
        return FALSE; /* 失敗した直後は、1分あけて取り直す (連続で叩かない) */
    if (c->n < 2 || c->tick == 0)
        return TRUE;
    DWORD ttl = r == R_1D ? 270000u : (r == R_1M ? 30u * 60000u : 6u * 3600000u);
    return (GetTickCount() - c->tick) > ttl;
}

/* 7日は価格の取得で一緒に取れるので、追加の取得が要るのは他の期間だけ。出ている全ウィジェットぶんをまとめる */
static int PlanJobs(int *jc, int *jr)
{
    int nj = 0;
    Widget *sv = CW;
    for (int k = 0; k < g_nW; k++)
    {
        if (!g_wd[k].hwnd)
            continue;
        CW = &g_wd[k];
        if (g_range == R_7D || !NeedsChart(g_var))
            continue;
        int idx[8];
        int n = DisplayedCoins(idx);
        for (int i = 0; i < n && nj < MAXJOB; i++)
        {
            BOOL dup = FALSE;
            for (int j = 0; j < nj; j++)
                dup = dup || (jc[j] == idx[i] && jr[j] == g_range);
            if (!dup && ChartStale(idx[i], g_range))
            {
                jc[nj] = idx[i];
                jr[nj] = g_range;
                nj++;
            }
        }
    }
    CW = sv;
    return nj;
}

static void StartFetchEx(BOOL markets)
{
    if (!g_ctl || !AnyWin())
        return;
    FetchReq *rq = (FetchReq *)calloc(1, sizeof(FetchReq));
    if (!rq)
        return;
    rq->hwnd = g_ctl;
    rq->gen = g_gen;
    rq->mask = FetchMask();
    rq->vs = g_vs;
    rq->ncoin = g_nCoins;
    rq->markets = markets;
    for (int i = 0; i < g_nCoins; i++)
    {
        strncpy(rq->id[i], g_coins[i].id, 63);
        wcsncpy(rq->sym[i], g_coins[i].sym, 15);
    }
    rq->njob = PlanJobs(rq->jobCoin, rq->jobRange);
    if (!markets && rq->njob == 0)
    {
        free(rq);
        return;
    }
    HANDLE th = CreateThread(NULL, 0, FetchThread, rq, 0, NULL);
    if (th)
    {
        CloseHandle(th);
        g_inflight++;
        if (markets)
            g_lastFetchTick = GetTickCount();
    }
    else
        free(rq);
}

static void StartFetch(void) { StartFetchEx(TRUE); }

/* 期間・通貨・デザインを変えた直後は、少し待ってからチャートをまとめて取る (連打しても通信が増えないように) */
static void ScheduleJobs(void)
{
    if (g_ctl)
        SetTimer(g_ctl, TIMER_JOBS, 700, NULL);
}

/* ------------------------------------------------------------------ */
/* フォント / 文字 (GDI で白文字をマスクに描いて合成。weather.c と同じ方式)       */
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
    for (int i = 0; i < (int)(sizeof(CC_FONTS) / sizeof(CC_FONTS[0])); i++)
    {
        LOGFONTW lf;
        memset(&lf, 0, sizeof(lf));
        lf.lfCharSet = DEFAULT_CHARSET;
        wcsncpy(lf.lfFaceName, CC_FONTS[i], LF_FACESIZE - 1);
        BOOL ok = FALSE;
        EnumFontFamiliesExW(dc, &lf, (FONTENUMPROCW)FontFoundProc, (LPARAM)&ok, 0);
        if (ok)
        {
            found = CC_FONTS[i];
            break;
        }
    }
    ReleaseDC(NULL, dc);
    return found;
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

static void FreeMask(Mask *m)
{
    free(m->p);
    m->p = NULL;
    m->w = m->h = 0;
}

static int TextW(HFONT f, const wchar_t *s)
{
    HDC dc = CreateCompatibleDC(NULL);
    HFONT of = (HFONT)SelectObject(dc, f);
    SIZE sz = {0, 0};
    GetTextExtentPoint32W(dc, s, (int)wcslen(s), &sz);
    SelectObject(dc, of);
    DeleteDC(dc);
    return sz.cx;
}

static void FreeFonts(void)
{
    HFONT *f[5] = {&g_fBig, &g_fMid, &g_fMidB, &g_fSm, &g_fSmB};
    for (int i = 0; i < 5; i++)
    {
        if (*f[i])
            DeleteObject(*f[i]);
        *f[i] = NULL;
    }
}

static HFONT MkFont(int px, int weight, const wchar_t *name)
{
    return CreateFontW(-px, 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, name);
}

/* 大きさ・デザインが変わったとき: フォントを作り直す */
static void RebuildFonts(void)
{
    FreeFonts();
    const wchar_t *name = PickFontName();
    static const float kBig[N_VARIANTS] = {34, 30, 30, 36, 30, 30, 52, 30};
    g_fBig = MkFont(Ui(kBig[g_var]), FW_LIGHT, name);
    g_fMid = MkFont(Ui(14.0f), FW_NORMAL, name);
    g_fMidB = MkFont(Ui(14.0f), FW_SEMIBOLD, name);
    g_fSm = MkFont(Ui(12.0f), FW_NORMAL, name);
    g_fSmB = MkFont(Ui(12.0f), FW_SEMIBOLD, name);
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

/* 背景: 枠線・グラデーションなしの単色チャコール半透明 */
static void DrawBgC(float rad, float alpha, float cr, float cg, float cb)
{
    for (int y = 0; y < g_H; y++)
        for (int x = 0; x < g_W; x++)
        {
            float cov = Clamp01(0.5f - RRectDist(x + 0.5f, y + 0.5f, 0, 0, (float)g_W, (float)g_H, rad));
            if (cov > 0)
                BlendPx(x, y, cr, cg, cb, alpha * cov);
        }
}

/* ------------------------------------------------------------------ */
/* ドックと同じ配色のテーマ (ネオン / オーロラ / ノワール)                     */
/*   塗り・枠線は weather.c / clock.c / sysmon.c と共通の値                   */
/* ------------------------------------------------------------------ */
typedef struct
{
    float f0[4], f1[4];           /* 塗り (r,g,b,a): f0 = 左上(または上) / f1 = 右下(または下) */
    BOOL diag;                    /* TRUE: 斜めにグラデーション / FALSE: 上→下 */
    float b0[4], b1[4];           /* 枠線の色 */
    float bw, shine, glow, rad;   /* 枠線の太さ / 上半分の光沢 / 枠線の内側の発光 / 角丸 (論理px) */
    float txt[3], acc[3], dat[3]; /* 価格 / 見出し / 補足 の文字色 */
} CcTheme;

static const CcTheme kTh[3] = {
    /* 1: ネオン */
    {{12, 10, 26, 0.86f}, {12, 10, 26, 0.86f}, TRUE, {255, 64, 200, 1.0f}, {64, 220, 255, 1.0f}, 1.6f, 0.05f, 0.30f, 16.0f, {228, 248, 255}, {90, 245, 255}, {150, 225, 255}},
    /* 2: オーロラ */
    {{110, 90, 255, 0.62f}, {255, 110, 180, 0.62f}, TRUE, {255, 255, 255, 0.40f}, {255, 255, 255, 0.40f}, 1.0f, 0.18f, 0.0f, 20.0f, {255, 255, 255}, {255, 242, 214}, {255, 255, 255}},
    /* 3: ノワール */
    {{6, 6, 7, 0.95f}, {14, 14, 15, 0.95f}, FALSE, {196, 164, 104, 0.35f}, {222, 190, 130, 0.85f}, 1.0f, 0.0f, 0.0f, 5.0f, {240, 230, 210}, {222, 190, 130}, {222, 190, 130}},
};
static const wchar_t *const kThemeNames[N_THEMES] = {L"スタンダード", L"ネオン", L"オーロラ", L"ノワール"};
static const wchar_t *const kVarNames[N_VARIANTS] = {L"カード", L"リスト", L"ウォッチ (リスト + チャート)", L"チャート (大)",
                                                     L"ストリップ (横並び)", L"ミニ", L"細字 (大・背景なし)", L"ボード (複数・背景なし)"};

/* 窓全体をテーマで塗る。「背景の濃さ」は塗りの濃さに掛かる (78% が基準) */
static void DrawThemeBg(const CcTheme *T, float rad)
{
    float mul = g_opa / 78.0f;
    float bw = fmaxf(1.0f, U(T->bw)), gr = U(10.0f);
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
                float k = Clamp01(1.0f + d / gr); /* d は内側で負。縁に近いほど 1 */
                BlendPx(x, y, cr, cg, cb, T->glow * k * k * cov);
            }
            float bd = Clamp01(0.5f - (fabsf(d + bw * 0.5f) - bw * 0.5f));
            if (bd > 0)
                BlendPx(x, y, cr, cg, cb, ca * bd);
        }
}

/* 背景ありのデザイン: テーマに合わせて背景を塗り、文字色を決める */
static void BgStd(float stdRad)
{
    if (g_theme > 0)
    {
        const CcTheme *T = &kTh[g_theme - 1];
        for (int i = 0; i < 3; i++)
        {
            g_tc[i] = T->txt[i];
            g_ac[i] = T->acc[i];
            g_dc3[i] = T->dat[i];
        }
        DrawThemeBg(T, fminf(T->rad * U(1.0f), fminf((float)g_W, (float)g_H) * 0.5f));
    }
    else
    {
        static const float tc[3] = {248, 248, 250}, ac[3] = {214, 184, 132}, dc[3] = {238, 238, 240};
        for (int i = 0; i < 3; i++)
        {
            g_tc[i] = tc[i];
            g_ac[i] = ac[i];
            g_dc3[i] = dc[i];
        }
        DrawBgC(fminf(stdRad, fminf((float)g_W, (float)g_H) * 0.5f), g_opa / 100.0f, 28, 28, 32);
    }
}

/* 背景なしのデザイン: 全面をつかめるように、ほぼ透明 (alpha=1) で全体を塗る */
static void BgNone(void)
{
    for (int i = 0; i < g_W * g_H; i++)
        g_bits[i] = 0x01000000u;
    for (int i = 0; i < 3; i++)
        g_tc[i] = g_ac[i] = g_dc3[i] = 250;
}

static float SegDist(float px, float py, float ax, float ay, float bx, float by)
{
    float vx = bx - ax, vy = by - ay, wx = px - ax, wy = py - ay;
    float len2 = vx * vx + vy * vy;
    float t = len2 > 1e-6f ? Clamp01((wx * vx + wy * vy) / len2) : 0.0f;
    float dx = px - (ax + vx * t), dy = py - (ay + vy * t);
    return sqrtf(dx * dx + dy * dy);
}

static void DrawSeg(float ax, float ay, float bx, float by, float th, float r, float g, float bl, float a)
{
    int x0 = ClampI((int)floorf(fminf(ax, bx) - th - 1), 0, g_W), x1 = ClampI((int)ceilf(fmaxf(ax, bx) + th + 1), 0, g_W);
    int y0 = ClampI((int)floorf(fminf(ay, by) - th - 1), 0, g_H), y1 = ClampI((int)ceilf(fmaxf(ay, by) + th + 1), 0, g_H);
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++)
        {
            float cov = Clamp01(0.5f - (SegDist(x + 0.5f, y + 0.5f, ax, ay, bx, by) - th * 0.5f));
            if (cov > 0)
                BlendPx(x, y, r, g, bl, cov * a);
        }
}

static void DrawDot(float cx, float cy, float rad, float r, float g, float bl, float a)
{
    int x0 = ClampI((int)floorf(cx - rad - 1), 0, g_W), x1 = ClampI((int)ceilf(cx + rad + 1), 0, g_W);
    int y0 = ClampI((int)floorf(cy - rad - 1), 0, g_H), y1 = ClampI((int)ceilf(cy + rad + 1), 0, g_H);
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++)
        {
            float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
            float cov = Clamp01(0.5f - (sqrtf(dx * dx + dy * dy) - rad));
            if (cov > 0)
                BlendPx(x, y, r, g, bl, cov * a);
        }
}

/* 上下の三角 (増減の矢印)。s は外接円の半径くらい */
static void DrawTri(float cx, float cy, float s, BOOL up, float r, float g, float bl, float a)
{
    float px[3], py[3];
    if (up)
    {
        px[0] = cx;
        py[0] = cy - s;
        px[1] = cx + s;
        py[1] = cy + s * 0.75f;
        px[2] = cx - s;
        py[2] = cy + s * 0.75f;
    }
    else
    {
        px[0] = cx;
        py[0] = cy + s;
        px[1] = cx - s;
        py[1] = cy - s * 0.75f;
        px[2] = cx + s;
        py[2] = cy - s * 0.75f;
    }
    float area = (px[1] - px[0]) * (py[2] - py[0]) - (py[1] - py[0]) * (px[2] - px[0]);
    float sg = area > 0 ? 1.0f : -1.0f;
    int x0 = ClampI((int)floorf(cx - s - 1), 0, g_W), x1 = ClampI((int)ceilf(cx + s + 1), 0, g_W);
    int y0 = ClampI((int)floorf(cy - s - 1), 0, g_H), y1 = ClampI((int)ceilf(cy + s + 1), 0, g_H);
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++)
        {
            float qx = x + 0.5f, qy = y + 0.5f, d = 1e9f;
            for (int e = 0; e < 3; e++)
            {
                int j = (e + 1) % 3;
                float ex = px[j] - px[e], ey = py[j] - py[e];
                float len = sqrtf(ex * ex + ey * ey);
                float dist = sg * (ex * (qy - py[e]) - ey * (qx - px[e])) / len;
                d = fminf(d, dist);
            }
            float cov = Clamp01(0.5f + d);
            if (cov > 0)
                BlendPx(x, y, r, g, bl, cov * a);
        }
}

static void BlitMask(const Mask *m, int dx, int dy, float r, float g, float bl, float alpha)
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
                BlendPx(px, py, r, g, bl, v / 255.0f * alpha);
        }
    }
}

/* 文字を描く。x は anchor (0:左 1:中央 2:右) の基準、y は縦の中心。shadow は背景のないデザイン用の影 */
static void Txt(HFONT f, const wchar_t *s, float x, float y, int anchor, const float *c, float a, BOOL shadow)
{
    Mask m = MakeMask(f, s, (int)wcslen(s));
    if (!m.p)
        return;
    int dx = (int)(anchor == 1 ? x - m.w * 0.5f : (anchor == 2 ? x - m.w : x) + 0.5f);
    int dy = (int)(y - m.h * 0.5f + 0.5f);
    if (shadow)
        BlitMask(&m, dx, dy + (int)fmaxf(1.0f, 1.5f * g_dpi), 0, 0, 0, a * 0.40f);
    BlitMask(&m, dx, dy, c[0], c[1], c[2], a);
    FreeMask(&m);
}

/* ------------------------------------------------------------------ */
/* 数字の整形                                                            */
/* ------------------------------------------------------------------ */
static void FmtNum(double v, int dec, wchar_t *out, int cch)
{
    wchar_t t[64];
    _snwprintf(t, 64, L"%.*f", dec, v);
    t[63] = 0;
    wchar_t *dot = wcschr(t, L'.');
    int ilen = dot ? (int)(dot - t) : (int)wcslen(t);
    int neg = t[0] == L'-';
    int o = 0;
    for (int i = 0; i < ilen && o < cch - 1; i++)
    {
        if (i > neg && (ilen - i) % 3 == 0)
            out[o++] = L',';
        if (o < cch - 1)
            out[o++] = t[i];
    }
    if (dot)
        for (const wchar_t *q = dot; *q && o < cch - 1; q++)
            out[o++] = *q;
    out[o] = 0;
}

/* 価格。compact: 狭い場所用 (円は 万 / 億、ドルは K) */
static void FmtPrice(double p, BOOL compact, wchar_t *out, int cch)
{
    wchar_t n[64];
    const wchar_t *sym = g_vs ? L"$" : L"¥";
    if (compact && !g_vs && p >= 1e8)
    {
        _snwprintf(n, 64, L"%.2f", p / 1e8);
        _snwprintf(out, cch, L"%s%s億", sym, n);
    }
    else if (compact && !g_vs && p >= 1e6)
    {
        FmtNum(p / 1e4, 0, n, 64);
        _snwprintf(out, cch, L"%s%s万", sym, n);
    }
    else if (compact && g_vs && p >= 1e5)
        _snwprintf(out, cch, L"%s%.1fK", sym, p / 1e3);
    else
    {
        int dec;
        if (!g_vs)
            dec = p >= 1000 ? 0 : (p >= 100 ? 1 : (p >= 10 ? 2 : (p >= 1 ? 3 : 4)));
        else
            dec = p >= 1000 ? 0 : (p >= 1 ? 2 : (p >= 0.1 ? 4 : 6));
        FmtNum(p, dec, n, 64);
        _snwprintf(out, cch, L"%s%s", sym, n);
    }
    out[cch - 1] = 0;
}

/* avail (px) に収まる書き方を選ぶ: まず通常、だめなら compact */
static void PriceFit(HFONT f, double p, float avail, wchar_t *out, int cch)
{
    FmtPrice(p, FALSE, out, cch);
    if ((float)TextW(f, out) > avail)
        FmtPrice(p, TRUE, out, cch);
}

static BOOL IsFlat(double c) { return fabs(c) < 0.005; }

/* 増減の色: 上昇 / 下降 / 変化なし */
static void ChgCol(double c, float *col)
{
    static const float green[3] = {74, 222, 128}, red[3] = {255, 99, 99}, gray[3] = {180, 180, 188};
    const float *s;
    if (IsFlat(c))
        s = gray;
    else if ((c > 0) == (g_ud == 0))
        s = green;
    else
        s = red;
    col[0] = s[0];
    col[1] = s[1];
    col[2] = s[2];
}

/* 「▲ 1.23%」を右端 xr に合わせて描く。返り値は左端のx */
static float ChgRight(HFONT f, double c, float xr, float y, BOOL shadow, float a)
{
    wchar_t t[24];
    _snwprintf(t, 24, L"%.2f%%", fabs(c));
    t[23] = 0;
    Mask m = MakeMask(f, t, (int)wcslen(t));
    if (!m.p)
        return xr;
    float col[3];
    ChgCol(c, col);
    int dx = (int)(xr - m.w + 0.5f), dy = (int)(y - m.h * 0.5f + 0.5f);
    if (shadow)
        BlitMask(&m, dx, dy + (int)fmaxf(1.0f, 1.5f * g_dpi), 0, 0, 0, a * 0.40f);
    BlitMask(&m, dx, dy, col[0], col[1], col[2], a);
    float s = m.h * 0.17f, tx = dx - s * 1.2f;
    if (IsFlat(c))
        DrawSeg(tx - s, y, tx + s, y, fmaxf(1.5f, s * 0.7f), col[0], col[1], col[2], a);
    else
        DrawTri(tx, y, s, c > 0, col[0], col[1], col[2], a);
    FreeMask(&m);
    return tx - s;
}

/* ------------------------------------------------------------------ */
/* 部品: コインのバッジ / スパークライン                                     */
/* ------------------------------------------------------------------ */
static void Badge(float cx, float cy, float rad, int coin)
{
    const Coin *K = &kCoins[coin];
    DrawDot(cx, cy, rad, K->r, K->g, K->b, 1.0f);
    wchar_t one[2] = {K->sym[0], 0};
    static const float white[3] = {255, 255, 255};
    Txt(rad >= U(11.0f) ? g_fMidB : g_fSmB, one, cx, cy, 1, white, 0.96f, FALSE);
}

/* 選んだ期間の値動きの色 (最後が最初より上なら上昇色) */
static void TrendCol(int coin, float *col)
{
    const Chart *d = &g_ch[coin][g_range];
    double c = d->n >= 2 ? (double)d->sp[d->n - 1] - (double)d->sp[0] : g_coin[coin].chg;
    ChgCol(c, col);
}

static void DrawSpark(float x, float y, float w, float h, int coin, float lineTh)
{
    const Chart *d = &g_ch[coin][g_range];
    int n = d->n;
    if (n < 2)
    {
        if (w > U(150.0f)) /* 大きなチャートだけ、状況を文字で出す */
            Txt(g_fSm, d->fail ? L"チャートを取得できません" : L"チャート取得中…", x + w * 0.5f, y + h * 0.5f, 1, g_dc3, 0.5f, FALSE);
        return;
    }
    if (w < 4 || h < 4)
        return;
    const float *v = d->sp;
    float mn = v[0], mx = v[0];
    for (int i = 1; i < n; i++)
    {
        if (v[i] < mn)
            mn = v[i];
        if (v[i] > mx)
            mx = v[i];
    }
    float rng = mx - mn;
    float pad = lineTh;
    float col[3];
    TrendCol(coin, col);
    float ys[MAXSP];
    for (int i = 0; i < n; i++)
    {
        float f = rng > 1e-12f ? (v[i] - mn) / rng : 0.5f;
        ys[i] = y + pad + (h - 2 * pad) * (1.0f - f);
    }
    /* 線の下をうっすら塗る */
    int xa = ClampI((int)floorf(x), 0, g_W), xb = ClampI((int)ceilf(x + w), 0, g_W);
    for (int px = xa; px < xb; px++)
    {
        float t = (px + 0.5f - x) / w * (n - 1);
        if (t < 0 || t > n - 1)
            continue;
        int i = (int)t;
        if (i > n - 2)
            i = n - 2;
        float yl = Lerpf(ys[i], ys[i + 1], t - i), yb = y + h;
        if (yb - yl < 1)
            continue;
        for (int py = (int)yl; py < (int)yb; py++)
        {
            float k = 1.0f - (py + 0.5f - yl) / (yb - yl);
            if (k > 0)
                BlendPx(px, py, col[0], col[1], col[2], 0.28f * k * k);
        }
    }
    for (int i = 0; i < n - 1; i++)
        DrawSeg(x + w * i / (n - 1), ys[i], x + w * (i + 1) / (n - 1), ys[i + 1], lineTh, col[0], col[1], col[2], 1.0f);
    DrawDot(x + w, ys[n - 1], lineTh * 1.6f, col[0], col[1], col[2], 1.0f);
}

/* 選んだ期間の増減率 (%) */
static double ChartChg(int coin)
{
    const Chart *d = &g_ch[coin][g_range];
    if (d->n >= 2 && d->sp[0] > 0)
        return ((double)d->sp[d->n - 1] / (double)d->sp[0] - 1.0) * 100.0;
    return 0.0;
}

/* ------------------------------------------------------------------ */
/* デザイン                                                              */
/* ------------------------------------------------------------------ */
static void CalcSize(int *w, int *h)
{
    int idx[8];
    int n;
    switch (g_var)
    {
    case V_LIST:
        n = DispList(idx, RowsMax(V_LIST));
        *w = Ui(250);
        *h = Ui(34.0f + n * 44.0f + 10.0f);
        break;
    case V_WATCH:
        n = DispList(idx, RowsMax(V_WATCH));
        *w = Ui(350);
        *h = Ui(34.0f + n * 44.0f + 10.0f);
        break;
    case V_CHART:
        *w = Ui(340);
        *h = Ui(214);
        break;
    case V_STRIP:
        n = DispList(idx, RowsMax(V_STRIP));
        *w = Ui(24.0f + n * 122.0f);
        *h = Ui(58);
        break;
    case V_MINI:
        *w = Ui(215);
        *h = Ui(56);
        break;
    case V_THIN:
        *w = Ui(300);
        *h = Ui(112);
        break;
    case V_BOARD:
        n = DispList(idx, RowsMax(V_BOARD));
        *w = Ui(270);
        *h = Ui(n * 34.0f + 14.0f);
        break;
    default: /* V_CARD */
        *w = Ui(250);
        *h = Ui(154);
        break;
    }
}

static BOOL AnyData(const int *idx, int n)
{
    for (int i = 0; i < n; i++)
        if (g_coin[idx[i]].valid)
            return TRUE;
    return FALSE;
}

static void MsgNoData(float y, BOOL shadow)
{
    Txt(g_fMid, g_failed ? L"取得できません" : L"取得中…", g_W * 0.5f, y, 1, g_dc3, 0.8f, shadow);
}

/* 名前の列 (バッジ + 通貨記号 + 名前) */
static void CoinHead(int coin, float cx, float cy, float rad, BOOL shadow)
{
    Badge(cx, cy, rad, coin);
    float tx = cx + rad + U(10);
    Txt(g_fMidB, kCoins[coin].sym, tx, cy - U(8), 0, g_tc, 0.97f, shadow);
    Txt(g_fSm, kCoins[coin].name, tx, cy + U(9), 0, g_dc3, 0.58f, shadow);
}

/* 0: カード (メイン通貨を1つ) */
static void RenderCard(void)
{
    BgStd(U(16));
    const CoinData *D = &g_coin[g_main];
    CoinHead(g_main, U(28), U(30), U(12), FALSE);
    if (!D->valid)
    {
        MsgNoData(U(96), FALSE);
        return;
    }
    ChgRight(g_fMidB, D->chg, g_W - U(16), U(30), FALSE, 0.96f);
    wchar_t t[64];
    PriceFit(g_fBig, D->price, g_W - U(32), t, 64);
    Txt(g_fBig, t, U(16), U(72), 0, g_tc, 0.97f, FALSE);
    DrawSpark(U(16), U(96), g_W - U(32), U(36), g_main, fmaxf(1.5f, U(1.6f)));
    Txt(g_fSm, kRangeLbl[g_range], U(16), U(142), 0, g_dc3, 0.5f, FALSE);
    if (g_ch[g_main][g_range].n >= 2)
    {
        wchar_t c[32];
        _snwprintf(c, 32, L"%+.1f%%", ChartChg(g_main));
        c[31] = 0;
        float col[3];
        TrendCol(g_main, col);
        Txt(g_fSm, c, g_W - U(16), U(142), 2, col, 0.85f, FALSE);
    }
}

/* ヘッダ: 「仮想通貨 · JPY」と最終更新 */
static void Header(void)
{
    wchar_t t[48];
    _snwprintf(t, 48, L"仮想通貨 · %s", kVsName[g_vs]);
    t[47] = 0;
    Txt(g_fSm, t, U(16), U(18), 0, g_ac, 0.92f, FALSE);
    if (g_upd[0])
        Txt(g_fSm, g_upd, g_W - U(16), U(18), 2, g_dc3, 0.5f, FALSE);
}

/* 1: リスト / 2: ウォッチ (チャート付き) */
static void RenderRows(BOOL spark)
{
    BgStd(U(16));
    Header();
    int idx[8];
    int n = DispList(idx, RowsMax(spark ? V_WATCH : V_LIST));
    if (!AnyData(idx, n))
    {
        MsgNoData(g_H * 0.5f + U(10), FALSE);
        return;
    }
    for (int r = 0; r < n; r++)
    {
        int ci = idx[r];
        const CoinData *D = &g_coin[ci];
        float cy = U(34.0f + r * 44.0f + 22.0f);
        CoinHead(ci, U(28), cy, U(12), FALSE);
        if (r < n - 1)
            DrawSeg(U(16), cy + U(22), g_W - U(16), cy + U(22), fmaxf(1.0f, g_dpi), 255, 255, 255, 0.08f);
        if (!D->valid)
        {
            Txt(g_fMid, L"—", g_W - U(16), cy - U(8), 2, g_dc3, 0.5f, FALSE);
            continue;
        }
        wchar_t t[64];
        PriceFit(g_fMidB, D->price, U(spark ? 120.0f : 130.0f), t, 64);
        Txt(g_fMidB, t, g_W - U(16), cy - U(8), 2, g_tc, 0.97f, FALSE);
        ChgRight(g_fSm, D->chg, g_W - U(16), cy + U(9), FALSE, 0.96f);
        if (spark)
            DrawSpark(U(124), cy - U(13), U(92), U(26), ci, fmaxf(1.4f, U(1.4f)));
    }
}

/* 3: チャート (大) */
static void RenderChart(void)
{
    BgStd(U(18));
    const CoinData *D = &g_coin[g_main];
    CoinHead(g_main, U(28), U(30), U(12), FALSE);
    if (!D->valid)
    {
        MsgNoData(U(110), FALSE);
        return;
    }
    ChgRight(g_fMidB, D->chg, g_W - U(16), U(30), FALSE, 0.96f);
    wchar_t t[64], a[48], b[48];
    PriceFit(g_fBig, D->price, g_W - U(32), t, 64);
    Txt(g_fBig, t, U(16), U(74), 0, g_tc, 0.97f, FALSE);
    DrawSpark(U(16), U(100), g_W - U(32), U(68), g_main, fmaxf(1.6f, U(1.8f)));
    FmtPrice(D->hi, FALSE, a, 48);
    FmtPrice(D->lo, FALSE, b, 48);
    wchar_t line[128];
    _snwprintf(line, 128, L"24h  高 %s  安 %s", a, b);
    line[127] = 0;
    Txt(g_fSm, line, U(16), U(184), 0, g_dc3, 0.68f, FALSE);
    Txt(g_fSm, kRangeLbl[g_range], U(16), U(200), 0, g_dc3, 0.5f, FALSE);
    if (g_ch[g_main][g_range].n >= 2)
    {
        wchar_t c[32];
        _snwprintf(c, 32, L"%+.2f%%", ChartChg(g_main));
        c[31] = 0;
        float col[3];
        TrendCol(g_main, col);
        Txt(g_fSmB, c, g_W - U(16), U(200), 2, col, 0.9f, FALSE);
    }
}

/* 4: ストリップ (横一列) */
static void RenderStrip(void)
{
    BgStd(U(16));
    int idx[8];
    int n = DispList(idx, RowsMax(V_STRIP));
    if (!AnyData(idx, n))
    {
        MsgNoData(g_H * 0.5f, FALSE);
        return;
    }
    float cw = U(122);
    for (int i = 0; i < n; i++)
    {
        int ci = idx[i];
        const CoinData *D = &g_coin[ci];
        float x0 = U(12) + cw * i;
        Badge(x0 + U(15), U(19), U(9), ci);
        Txt(g_fSmB, kCoins[ci].sym, x0 + U(30), U(19), 0, g_tc, 0.95f, FALSE);
        if (i < n - 1)
            DrawSeg(x0 + cw, U(12), x0 + cw, g_H - U(12), fmaxf(1.0f, g_dpi), 255, 255, 255, 0.10f);
        if (!D->valid)
        {
            Txt(g_fMid, L"…", x0 + U(8), U(40), 0, g_dc3, 0.5f, FALSE);
            continue;
        }
        ChgRight(g_fSm, D->chg, x0 + cw - U(10), U(19), FALSE, 0.95f);
        wchar_t t[64];
        PriceFit(g_fMid, D->price, cw - U(18), t, 64);
        Txt(g_fMid, t, x0 + U(6), U(41), 0, g_tc, 0.95f, FALSE);
    }
}

/* 5: ミニ (小さな丸い帯) */
static void RenderMini(void)
{
    BgStd(U(28));
    const CoinData *D = &g_coin[g_main];
    Badge(U(28), g_H * 0.5f, U(15), g_main);
    if (!D->valid)
    {
        Txt(g_fMid, g_failed ? L"取得できません" : L"取得中…", U(54), g_H * 0.5f, 0, g_dc3, 0.8f, FALSE);
        return;
    }
    Txt(g_fSm, kCoins[g_main].sym, U(52), U(19), 0, g_ac, 0.9f, FALSE);
    wchar_t t[64];
    PriceFit(g_fMidB, D->price, U(96), t, 64);
    Txt(g_fMidB, t, U(52), U(37), 0, g_tc, 0.97f, FALSE);
    ChgRight(g_fSm, D->chg, g_W - U(18), U(28), FALSE, 0.96f);
}

/* 6: 細字 (大・背景なし) */
static void RenderThin(void)
{
    BgNone();
    const CoinData *D = &g_coin[g_main];
    wchar_t t[64];
    _snwprintf(t, 64, L"%s / %s", kCoins[g_main].sym, kVsName[g_vs]);
    t[63] = 0;
    Txt(g_fMid, t, U(14), U(16), 0, g_tc, 0.85f, TRUE);
    if (!D->valid)
    {
        MsgNoData(g_H * 0.5f + U(8), TRUE);
        return;
    }
    PriceFit(g_fBig, D->price, g_W - U(28), t, 64);
    Txt(g_fBig, t, U(12), U(56), 0, g_tc, 0.97f, TRUE);
    Txt(g_fMid, kCoins[g_main].name, U(14), U(98), 0, g_tc, 0.75f, TRUE);
    ChgRight(g_fMidB, D->chg, g_W - U(14), U(98), TRUE, 0.97f);
}

/* 7: ボード (複数・背景なし) */
static void RenderBoard(void)
{
    BgNone();
    int idx[8];
    int n = DispList(idx, RowsMax(V_BOARD));
    if (!AnyData(idx, n))
    {
        MsgNoData(g_H * 0.5f, TRUE);
        return;
    }
    for (int r = 0; r < n; r++)
    {
        int ci = idx[r];
        const CoinData *D = &g_coin[ci];
        float cy = U(7.0f + r * 34.0f + 17.0f);
        Badge(U(18), cy, U(10), ci);
        Txt(g_fMidB, kCoins[ci].sym, U(36), cy, 0, g_tc, 0.97f, TRUE);
        if (!D->valid)
            continue;
        wchar_t t[64];
        PriceFit(g_fMid, D->price, U(112), t, 64);
        Txt(g_fMid, t, g_W - U(84), cy, 2, g_tc, 0.97f, TRUE);
        ChgRight(g_fSm, D->chg, g_W - U(10), cy, TRUE, 0.97f);
    }
}

static void CurrencyRender(void)
{
    if (!g_hwnd || !g_bits)
        return;
    memset(g_bits, 0, (size_t)g_W * g_H * 4);
    switch (g_var)
    {
    case V_LIST:
        RenderRows(FALSE);
        break;
    case V_WATCH:
        RenderRows(TRUE);
        break;
    case V_CHART:
        RenderChart();
        break;
    case V_STRIP:
        RenderStrip();
        break;
    case V_MINI:
        RenderMini();
        break;
    case V_THIN:
        RenderThin();
        break;
    case V_BOARD:
        RenderBoard();
        break;
    default:
        RenderCard();
        break;
    }
    POINT src = {0, 0};
    SIZE sz = {g_W, g_H};
    BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(g_hwnd, NULL, NULL, &sz, g_dc, &src, 0, &bf, ULW_ALPHA);
}

/* ------------------------------------------------------------------ */
/* 最奥への配置: デスクトップ本体 (Progman / WorkerW) の直上                 */
/* (他のウィジェットと同じ方式。それらのウィンドウは重なり順の判定で飛ばす)     */
/* ------------------------------------------------------------------ */
static BOOL ClassIs(HWND w, const wchar_t *name)
{
    wchar_t c[32];
    return GetClassNameW(w, c, 32) && wcscmp(c, name) == 0;
}

static BOOL IsDesktopHost(HWND w) { return ClassIs(w, L"Progman") || ClassIs(w, L"WorkerW"); }

static BOOL IsOurs(HWND w)
{
    return ClassIs(w, L"PromCurrencyWnd") || ClassIs(w, L"PromWeatherWnd") || ClassIs(w, L"PromClockWnd") ||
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
    /* 壁紙の下 (HWND_BOTTOM) だと見えなくなるので、デスクトップの1つ上に差し込む */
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
    /* はみ出しても構わないが、つかめる部分 (40px) は必ず画面内に残す */
    const int keep = 40;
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
    int k = (int)(CW - g_wd);                        /* 2つ目以降は、重ならないよう斜めにずらす */
    g_x = mi.rcWork.right - g_W - S(40) - k * S(36); /* 右下 (時計は右上・天気は左上) */
    g_y = mi.rcWork.bottom - g_H - S(40) - k * S(36);
}

static LRESULT CALLBACK CurrencyProc(HWND h, UINT m, WPARAM w, LPARAM l);

static void CurrencyCreate(void)
{
    if (g_hwnd || !g_on || !g_master || !g_ready)
        return;
    RebuildFonts();
    CalcSize(&g_W, &g_H);
    if (g_x == POS_AUTO || g_y == POS_AUTO)
        AutoPos();
    ClampToWork();
    g_hwnd = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_LAYERED, L"PromCurrencyWnd", L"PromCurrency", WS_POPUP, g_x, g_y,
                             g_W, g_H, NULL, NULL, g_hInst, CW);
    if (!g_hwnd)
        return;
    if (!MakeBuffers())
    {
        DestroyWindow(g_hwnd);
        return;
    }
    CurrencyRender();
    ZPlace();
    ShowWindow(g_hwnd, SW_SHOWNOACTIVATE);
    ZPlace();
    SetTimer(g_hwnd, TIMER_Z, 1000, NULL);
}

static void CurrencyDestroyWin(void)
{
    if (g_hwnd)
        DestroyWindow(g_hwnd);
    g_hwnd = NULL;
    FreeBuffers();
}

/* 大きさ・デザイン・通貨の数が変わったとき: 窓の大きさごと作り直す (位置は左上を保つ) */
static void CurrencyRelayout(void)
{
    if (!g_hwnd)
        return;
    FreeBuffers();
    RebuildFonts();
    CalcSize(&g_W, &g_H);
    SetWindowPos(g_hwnd, NULL, 0, 0, g_W, g_H, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    if (MakeBuffers())
        CurrencyRender();
}

/* ------------------------------------------------------------------ */
/* 全ウィジェットへの一括操作 */
static void CreateAll(void)
{
    Widget *sv = CW;
    for (int k = 0; k < g_nW; k++)
    {
        CW = &g_wd[k];
        CurrencyCreate();
    }
    CW = sv;
}

static void DestroyAll(void)
{
    Widget *sv = CW;
    for (int k = 0; k < g_nW; k++)
    {
        CW = &g_wd[k];
        CurrencyDestroyWin();
    }
    CW = sv;
}

static void RenderAll(void)
{
    Widget *sv = CW;
    for (int k = 0; k < g_nW; k++)
        if (g_wd[k].hwnd)
        {
            CW = &g_wd[k];
            CurrencyRender();
        }
    CW = sv;
}

static void RelayoutAll(void)
{
    Widget *sv = CW;
    for (int k = 0; k < g_nW; k++)
        if (g_wd[k].hwnd)
        {
            CW = &g_wd[k];
            CurrencyRelayout();
        }
    CW = sv;
}

/* ------------------------------------------------------------------ */
/* 右クリックメニュー / ウィンドウ                                          */
/* ------------------------------------------------------------------ */
static void ShowCurrencyMenu(void)
{
    Widget *me = CW; /* メニューの間に他のウィジェットの処理が走るので、自分を覚えておく */
    int myIdx = (int)(me - g_wd);
    HMENU menu = CreatePopupMenu();
    HMENU vs = CreatePopupMenu(), ts = CreatePopupMenu(), cs = CreatePopupMenu(), ms = CreatePopupMenu(), rs = CreatePopupMenu();
    wchar_t title[40];
    _snwprintf(title, 40, L"ウィジェット %d の設定", myIdx + 1);
    title[39] = 0;
    AppendMenuW(menu, MF_STRING | MF_GRAYED, 0, title);
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    for (int i = 0; i < N_VARIANTS; i++)
        AppendMenuW(vs, MF_STRING | (g_var == i ? MF_CHECKED : 0), MENU_VAR + i, kVarNames[i]);
    AppendMenuW(menu, MF_POPUP, (UINT_PTR)vs, L"デザイン");
    for (int i = 0; i < N_THEMES; i++)
        AppendMenuW(ts, MF_STRING | (g_theme == i ? MF_CHECKED : 0), MENU_THEME + i, kThemeNames[i]);
    AppendMenuW(menu, MF_POPUP, (UINT_PTR)ts, L"テーマ (背景の配色)");
    for (int i = 0; i < N_RANGES; i++)
        AppendMenuW(rs, MF_STRING | (g_range == i ? MF_CHECKED : 0), MENU_RANGE + i, kRangeName[i]);
    AppendMenuW(menu, MF_POPUP, (UINT_PTR)rs, L"チャートの期間");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    for (int i = 0; i < N_COINS; i++)
    {
        wchar_t t[48];
        _snwprintf(t, 48, L"%s  %s", kCoins[i].sym, kCoins[i].name);
        t[47] = 0;
        UINT brk = (i > 0 && i % 15 == 0) ? MF_MENUBARBREAK : 0; /* 長いので15個ごとに列を分ける */
        AppendMenuW(cs, MF_STRING | brk | (((g_mask >> i) & 1) ? MF_CHECKED : 0), MENU_COIN + i, t);
        AppendMenuW(ms, MF_STRING | brk | (g_main == i ? MF_CHECKED : 0), MENU_MAIN + i, t);
    }
    AppendMenuW(menu, MF_POPUP, (UINT_PTR)cs, L"表示する通貨 (複数表示のデザイン)");
    AppendMenuW(menu, MF_POPUP, (UINT_PTR)ms, L"メイン通貨 (1通貨のデザイン)");
    AppendMenuW(menu, MF_STRING, MENU_SEARCH, L"通貨を検索して追加…");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING | (g_vs == 0 ? MF_CHECKED : 0), MENU_VS_JPY, L"円 (JPY)");
    AppendMenuW(menu, MF_STRING | (g_vs == 1 ? MF_CHECKED : 0), MENU_VS_USD, L"ドル (USD)");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING | (g_ud == 0 ? MF_CHECKED : 0), MENU_UD_GREEN, L"上昇 = 緑 / 下降 = 赤");
    AppendMenuW(menu, MF_STRING | (g_ud == 1 ? MF_CHECKED : 0), MENU_UD_RED, L"上昇 = 赤 / 下降 = 緑");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, MENU_REFRESH, L"今すぐ更新");
    AppendMenuW(menu, MF_STRING, MENU_SETTINGS, L"設定を開く…");
    AppendMenuW(menu, MF_STRING | (g_movable ? MF_CHECKED : 0), MENU_MOVABLE, L"ドラッグで移動できるようにする");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING | (g_nW >= MAX_WIDGETS ? MF_GRAYED : 0), MENU_WADD, L"ウィジェットを複製して追加");
    AppendMenuW(menu, MF_STRING | (g_nW <= 1 ? MF_GRAYED : 0), MENU_WDEL, L"このウィジェットを削除");
    AppendMenuW(menu, MF_STRING, MENU_HIDE, L"このウィジェットを消す");
    POINT pt;
    GetCursorPos(&pt);
    HWND h = g_hwnd;
    SetForegroundWindow(h);
    int cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, h, NULL);
    DestroyMenu(menu); /* サブメニューも一緒に破棄される */
    PostMessageW(h, WM_NULL, 0, 0);
    CW = me; /* 右クリックしたウィジェットを、設定ページの編集対象にもする */
    g_sel = myIdx;
    if (cmd >= MENU_VAR && cmd < MENU_VAR + N_VARIANTS)
        Currency_SetVariant(cmd - MENU_VAR);
    else if (cmd >= MENU_THEME && cmd < MENU_THEME + N_THEMES)
        Currency_SetTheme(cmd - MENU_THEME);
    else if (cmd >= MENU_RANGE && cmd < MENU_RANGE + N_RANGES)
        Currency_SetRange(cmd - MENU_RANGE);
    else if (cmd >= MENU_COIN && cmd < MENU_COIN + N_COINS)
        Currency_SetCoinSelected(cmd - MENU_COIN, !((g_mask >> (cmd - MENU_COIN)) & 1));
    else if (cmd >= MENU_MAIN && cmd < MENU_MAIN + N_COINS)
        Currency_SetMain(cmd - MENU_MAIN);
    else
        switch (cmd)
        {
        case MENU_VS_JPY:
            Currency_SetVs(0);
            break;
        case MENU_VS_USD:
            Currency_SetVs(1);
            break;
        case MENU_UD_GREEN:
            Currency_SetUpDown(0);
            break;
        case MENU_UD_RED:
            Currency_SetUpDown(1);
            break;
        case MENU_REFRESH:
            Currency_Refresh();
            break;
        case MENU_SETTINGS:
            Settings_OpenPage(11);
            break;
        case MENU_SEARCH:
            Currency_SearchAdd(g_hwnd);
            break;
        case MENU_MOVABLE:
            Currency_SetMovable(!g_movable);
            break;
        case MENU_WADD:
            Currency_AddWidget();
            break;
        case MENU_WDEL:
            Currency_RemoveWidget(); /* 窓が破棄されるので、これ以降触らない */
            break;
        case MENU_HIDE:
            Currency_SetWidgetOn(FALSE); /* 同上 */
            break;
        default:
            break;
        }
    Settings_RefreshCurrency(); /* 設定ページが開いていれば表示を合わせる */
}

static LRESULT CALLBACK CurrencyProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    /* どのウィジェットの窓かを決める (作成中は、作っているウィジェットがそのまま CW) */
    if (m == WM_NCCREATE)
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW *)l)->lpCreateParams);
    else
    {
        Widget *ww = (Widget *)GetWindowLongPtrW(h, GWLP_USERDATA);
        if (ww)
            CW = ww;
    }
    switch (m)
    {
    case WM_WINDOWPOSCHANGING:
        if (!g_placing) /* クリックで手前に出てこないよう、自分以外からの重なり順の変更は無効にする */
            ((WINDOWPOS *)l)->flags |= SWP_NOZORDER;
        return 0;

    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;

    case WM_NCHITTEST:
        if (g_movable)
            return HTCAPTION; /* どこを掴んでもドラッグで動かせる */
        return HTCLIENT;

    case WM_SETCURSOR:
        if (LOWORD(l) == HTCAPTION)
        {
            SetCursor(LoadCursor(NULL, IDC_SIZEALL));
            return TRUE;
        }
        SetCursor(LoadCursor(NULL, IDC_ARROW));
        return TRUE;

    case WM_EXITSIZEMOVE:
    { /* ドラッグ移動が終わったら位置を保存 */
        RECT rc;
        GetWindowRect(h, &rc);
        g_x = rc.left;
        g_y = rc.top;
        SaveCurrency();
        return 0;
    }

    case WM_TIMER:
        if (w == TIMER_Z)
            ZPlace();
        return 0;

    case WM_NCRBUTTONDOWN:
        return 0;
    case WM_NCRBUTTONUP: /* 移動できる状態では全面が HTCAPTION なので、ここで右クリックを受ける */
    case WM_CONTEXTMENU:
        ShowCurrencyMenu();
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_NCDESTROY:
        g_hwnd = NULL;
        SetWindowLongPtrW(h, GWLP_USERDATA, 0);
        break;
    }
    return DefWindowProcW(h, m, w, l);
}

/* 表示のない窓: 別スレッドの取得結果と、自動更新のタイマーを受ける (全ウィジェット共通) */
static LRESULT CALLBACK CtlProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m)
    {
    case WM_CURRENCY:
    {
        FetchRes *rs = (FetchRes *)l;
        if (rs)
        {
            if (g_inflight > 0)
                g_inflight--;
            if (rs->gen == g_gen)
            {
                if (!rs->noMarkets)
                {
                    g_lastHttp = rs->http;
                    if (rs->got)
                    {
                        for (int i = 0; i < g_nCoins; i++)
                            if ((rs->got >> i) & 1)
                            {
                                g_coin[i] = rs->d[i];
                                SaveCoinCache(i);
                                if (rs->spk[i].n >= 2)
                                {
                                    Chart *c = &g_ch[i][R_7D];
                                    c->n = rs->spk[i].n;
                                    memcpy(c->sp, rs->spk[i].sp, sizeof(c->sp));
                                    c->tick = GetTickCount();
                                    c->fail = FALSE;
                                    SaveChartCache(i, R_7D);
                                }
                            }
                        wcscpy(g_upd, rs->upd);
                        g_failed = FALSE;
                        SaveUpdCache();
                        SetTimer(h, TIMER_FETCH, FETCH_OK_MS, NULL);
                    }
                    else
                    {
                        g_failed = TRUE;
                        SetTimer(h, TIMER_FETCH, FETCH_RETRY_MS, NULL);
                    }
                }
                for (int j = 0; j < rs->njob; j++)
                {
                    int ci = rs->jobCoin[j], r = rs->jobRange[j];
                    if (ci < 0 || ci >= g_nCoins || r < 0 || r >= N_RANGES)
                        continue;
                    if (rs->jobOk[j])
                    {
                        g_ch[ci][r] = rs->jobChart[j];
                        SaveChartCache(ci, r);
                    }
                    else
                    {
                        g_ch[ci][r].fail = TRUE;
                        g_ch[ci][r].tick = GetTickCount();
                    }
                }
                RenderAll();
                Settings_RefreshCurrency();
                if (rs->njob >= MAXJOB)
                    ScheduleJobs(); /* 一度に取りきれなかったぶんを続けて取る */
            }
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
        else if (w == TIMER_JOBS)
        {
            KillTimer(h, TIMER_JOBS);
            if (g_inflight > 0)
                SetTimer(h, TIMER_JOBS, 800, NULL); /* 取得中なら、終わるまで待つ */
            else
                StartFetchEx(FALSE);
        }
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

static const wchar_t *Coin_NameOf(int i) { return (i >= 0 && i < g_nCoins) ? g_coins[i].name : L""; }

/* ------------------------------------------------------------------ */
/* 通貨を検索して追加 (CoinGecko /search)                                    */
/* ------------------------------------------------------------------ */
#define SD_LIST 103
#define SD_ADD 104
#define SD_EDIT 101
#define WM_SEARCHDONE (WM_APP + 21)
#define MAXHIT 25

typedef struct
{
    char id[64];
    wchar_t sym[16], name[64];
} SHit;

typedef struct
{
    HWND hwnd;
    int seq;
    wchar_t q[80];
} SReq;

typedef struct
{
    int seq, n;
    DWORD http;
    SHit h[MAXHIT];
} SRes;

typedef struct
{
    HWND edit, list, status, find, add;
    HFONT font;
    int seq, nHit, added;
    SHit hits[MAXHIT];
} SState;

/* JSON の文字列 (開きの " の次から) を読み、閉じの " の次を返す。\uXXXX と UTF-8 に対応 */
static const char *JsonStr(const char *q, wchar_t *out, int cch)
{
    int o = 0;
    char run[256];
    int rn = 0;
#define FLUSH_RUN()                                                                 \
    do                                                                              \
    {                                                                               \
        if (rn > 0)                                                                 \
        {                                                                           \
            int w = MultiByteToWideChar(CP_UTF8, 0, run, rn, out + o, cch - 1 - o); \
            o += w > 0 ? w : 0;                                                     \
            rn = 0;                                                                 \
        }                                                                           \
    } while (0)
    while (*q && *q != '"')
    {
        if (*q == '\\')
        {
            q++;
            if (*q == 'u' && q[1] && q[2] && q[3] && q[4])
            {
                char hx[5] = {q[1], q[2], q[3], q[4], 0};
                FLUSH_RUN();
                if (o < cch - 1)
                    out[o++] = (wchar_t)strtoul(hx, NULL, 16);
                q += 5;
            }
            else
            {
                char ch = *q ? *q : ' ';
                if (ch == 'n' || ch == 't' || ch == 'r')
                    ch = ' ';
                if (rn < 255)
                    run[rn++] = ch;
                if (*q)
                    q++;
            }
        }
        else
        {
            if (rn < 255)
                run[rn++] = *q;
            q++;
        }
        if (rn >= 250)
            FLUSH_RUN();
    }
    FLUSH_RUN();
#undef FLUSH_RUN
    out[o < cch ? o : cch - 1] = 0;
    return *q == '"' ? q + 1 : q;
}

/* {"coins":[{"id":"bitcoin","name":"Bitcoin","api_symbol":"bitcoin","symbol":"BTC",...},...],"exchanges":[...] */
static int ParseSearch(char *js, SHit *hits, int max)
{
    char *ex = strstr(js, "\"exchanges\":");
    if (ex)
        *ex = 0;
    char *p = strstr(js, "\"coins\":[");
    if (!p)
        return 0;
    p += 9;
    int n = 0;
    while (n < max)
    {
        char *q = strstr(p, "{\"id\":\"");
        if (!q)
            break;
        q += 7;
        char *e = strchr(q, '"');
        if (!e)
            break;
        p = e;
        size_t L = (size_t)(e - q);
        if (L == 0 || L >= 64)
            continue;
        SHit h;
        memset(&h, 0, sizeof(h));
        memcpy(h.id, q, L);
        if (!IdOk(h.id))
            continue;
        char *next = strstr(p, "{\"id\":\"");
        char saved = 0;
        if (next)
        {
            saved = *next;
            *next = 0;
        }
        const char *nm = strstr(p, "\"name\":\"");
        const char *sy = strstr(p, "\"symbol\":\"");
        if (nm)
            JsonStr(nm + 8, h.name, 64);
        if (sy)
            JsonStr(sy + 10, h.sym, 16);
        if (next)
            *next = saved;
        if (!h.name[0])
            PrettyName(h.id, h.name, 64);
        hits[n++] = h;
    }
    return n;
}

static DWORD WINAPI SearchThread(LPVOID p)
{
    SReq *rq = (SReq *)p;
    SRes *rs = (SRes *)calloc(1, sizeof(SRes));
    if (rs)
    {
        rs->seq = rq->seq;
        char u8[300];
        int n = WideCharToMultiByte(CP_UTF8, 0, rq->q, -1, u8, 255, NULL, NULL);
        if (n <= 0)
            u8[0] = 0;
        wchar_t path[1100];
        int o = _snwprintf(path, 1100, L"/api/v3/search?query=");
        for (const unsigned char *c = (const unsigned char *)u8; *c && o < 1080; c++)
        {
            if ((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') || (*c >= '0' && *c <= '9') || *c == '-' ||
                *c == '_' || *c == '.' || *c == '~')
                path[o++] = *c;
            else
                o += _snwprintf(path + o, 1100 - o, L"%%%02X", *c);
        }
        path[o] = 0;
        char *body = NULL;
        if (HttpGet(L"api.coingecko.com", path, &body, &rs->http))
        {
            rs->n = ParseSearch(body, rs->h, MAXHIT);
            free(body);
        }
        if (!PostMessageW(rq->hwnd, WM_SEARCHDONE, 0, (LPARAM)rs))
            free(rs);
    }
    free(rq);
    return 0;
}

/* 0:追加した 1:すでにある 2:上限 3:使えない通貨 */
static int AddCustomCoin(const SHit *h, int *outIdx)
{
    Sel();
    if (!IdOk(h->id))
        return 3;
    for (int i = 0; i < g_nCoins; i++)
        if (strcmp(g_coins[i].id, h->id) == 0)
        {
            *outIdx = i;
            return 1;
        }
    int k = AppendCoin(h->id, h->sym, h->name, TRUE);
    if (k < 0)
        return 2;
    memset(&g_coin[k], 0, sizeof(CoinData));
    memset(g_ch[k], 0, sizeof(g_ch[k]));
    g_mask |= 1 << k; /* 追加した通貨は、編集中のウィジェットの表示にすぐ加える */
    SaveCoinList();
    SaveCurrency();
    CurrencyRelayout();
    if (AnyWin())
        StartFetch();
    *outIdx = k;
    return 0;
}

static void SdStatus(SState *st, const wchar_t *t) { SetWindowTextW(st->status, t); }

static LRESULT CALLBACK SearchProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    SState *st = (SState *)GetWindowLongPtrW(h, GWLP_USERDATA);
    switch (m)
    {
    case WM_CREATE:
    {
        st = (SState *)((CREATESTRUCTW *)l)->lpCreateParams;
        SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)st);
        HINSTANCE hi = GetModuleHandleW(NULL);
        st->font = CreateFontW(-S(14), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                               CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Yu Gothic UI");
        HWND lb = CreateWindowExW(0, L"STATIC", L"通貨の名前か記号を入力 (例: pepe / shiba / SUI / 英語の名前)", WS_CHILD | WS_VISIBLE,
                                  S(12), S(12), S(436), S(20), h, NULL, hi, NULL);
        st->edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, S(12),
                                   S(36), S(344), S(26), h, (HMENU)(INT_PTR)SD_EDIT, hi, NULL);
        st->find = CreateWindowExW(0, L"BUTTON", L"検索", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON, S(364), S(35),
                                   S(84), S(28), h, (HMENU)(INT_PTR)IDOK, hi, NULL);
        st->list = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
                                   S(12), S(74), S(436), S(220), h, (HMENU)(INT_PTR)SD_LIST, hi, NULL);
        st->status = CreateWindowExW(0, L"STATIC", L"検索すると、候補がここに並びます。", WS_CHILD | WS_VISIBLE, S(12), S(302), S(436), S(36), h, NULL, hi, NULL);
        st->add = CreateWindowExW(0, L"BUTTON", L"選んだ通貨を追加", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, S(228),
                                  S(346), S(130), S(30), h, (HMENU)(INT_PTR)SD_ADD, hi, NULL);
        HWND cl = CreateWindowExW(0, L"BUTTON", L"閉じる", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, S(366), S(346),
                                  S(82), S(30), h, (HMENU)(INT_PTR)IDCANCEL, hi, NULL);
        HWND all[] = {lb, st->edit, st->find, st->list, st->status, st->add, cl};
        for (int i = 0; i < 7; i++)
            SendMessageW(all[i], WM_SETFONT, (WPARAM)st->font, TRUE);
        SendMessageW(st->edit, EM_LIMITTEXT, 60, 0);
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(w) == IDOK)
        {
            SReq *rq = (SReq *)calloc(1, sizeof(SReq));
            if (!rq)
                return 0;
            GetWindowTextW(st->edit, rq->q, 80);
            wchar_t *a = rq->q;
            while (*a == L' ' || *a == 0x3000)
                a++;
            if (!*a)
            {
                free(rq);
                SdStatus(st, L"検索する言葉を入力してください。");
                return 0;
            }
            if (a != rq->q)
                memmove(rq->q, a, (wcslen(a) + 1) * sizeof(wchar_t));
            rq->hwnd = h;
            rq->seq = ++st->seq;
            SendMessageW(st->list, LB_RESETCONTENT, 0, 0);
            st->nHit = 0;
            EnableWindow(st->find, FALSE);
            SdStatus(st, L"検索中…");
            HANDLE th = CreateThread(NULL, 0, SearchThread, rq, 0, NULL);
            if (th)
                CloseHandle(th);
            else
            {
                free(rq);
                EnableWindow(st->find, TRUE);
                SdStatus(st, L"検索を始められませんでした。");
            }
        }
        else if (LOWORD(w) == SD_ADD || (LOWORD(w) == SD_LIST && HIWORD(w) == LBN_DBLCLK))
        {
            int sel = (int)SendMessageW(st->list, LB_GETCURSEL, 0, 0);
            if (sel < 0 || sel >= st->nHit)
            {
                SdStatus(st, L"一覧から通貨を選んでください。");
                return 0;
            }
            int idx = -1;
            int r = AddCustomCoin(&st->hits[sel], &idx);
            wchar_t msg[160];
            if (r == 0)
            {
                st->added++;
                _snwprintf(msg, 160, L"「%s」を追加して、表示に加えました。続けて追加もできます。", Coin_NameOf(idx));
                Settings_RefreshCurrency();
            }
            else if (r == 1)
            {
                Currency_SetCoinSelected(idx, TRUE);
                _snwprintf(msg, 160, L"「%s」はすでに一覧にあります。表示をオンにしました。", Coin_NameOf(idx));
                Settings_RefreshCurrency();
            }
            else if (r == 2)
                _snwprintf(msg, 160, L"これ以上は追加できません (標準を含めて最大 %d 通貨)。不要な通貨を削除してください。", MAX_COINS);
            else
                _snwprintf(msg, 160, L"この通貨は追加できません。");
            msg[159] = 0;
            SdStatus(st, msg);
        }
        else if (LOWORD(w) == IDCANCEL)
            DestroyWindow(h);
        return 0;
    case WM_SEARCHDONE:
    {
        SRes *rs = (SRes *)l;
        if (!rs)
            return 0;
        if (rs->seq == st->seq)
        {
            EnableWindow(st->find, TRUE);
            st->nHit = rs->n;
            memcpy(st->hits, rs->h, sizeof(SHit) * (size_t)rs->n);
            for (int i = 0; i < rs->n; i++)
            {
                wchar_t t[120];
                _snwprintf(t, 120, L"%s   %s", rs->h[i].sym[0] ? rs->h[i].sym : L"?", rs->h[i].name);
                t[119] = 0;
                SendMessageW(st->list, LB_ADDSTRING, 0, (LPARAM)t);
            }
            if (rs->n > 0)
            {
                SendMessageW(st->list, LB_SETCURSEL, 0, 0);
                SdStatus(st, L"選んで「選んだ通貨を追加」(ダブルクリックでも追加できます)。");
            }
            else if (rs->http == 429)
                SdStatus(st, L"アクセスが集中しています。しばらくしてからもう一度検索してください。");
            else if (rs->http != 200)
                SdStatus(st, L"検索できませんでした。ネットワーク接続を確認してください。");
            else
                SdStatus(st, L"見つかりませんでした。別の言葉 (英語の名前や記号) で試してください。");
        }
        free(rs);
        return 0;
    }
    case WM_CLOSE:
        DestroyWindow(h);
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

/* ------------------------------------------------------------------ */
/* 公開関数                                                              */
/* ------------------------------------------------------------------ */
/* 全体のオン/オフ (オフにすると、個々のウィジェットの設定はそのままで全部が消える) */
BOOL Currency_Enabled(void)
{
    EnsureLoaded();
    return g_master;
}

void Currency_SetEnabled(BOOL on)
{
    EnsureLoaded();
    on = on ? TRUE : FALSE;
    if (on == g_master)
        return;
    g_master = on;
    SaveGlobal();
    if (!g_ready)
        return;
    if (on)
    {
        CreateAll();
        StartFetch();
    }
    else
        DestroyAll();
}

int Currency_WidgetCount(void)
{
    EnsureLoaded();
    return g_nW;
}

int Currency_GetSelected(void)
{
    EnsureLoaded();
    return g_sel;
}

void Currency_SetSelected(int i)
{
    EnsureLoaded();
    g_sel = ClampI(i, 0, g_nW - 1);
}

/* 編集中のウィジェットを表示する / 消す */
BOOL Currency_WidgetOn(void)
{
    Sel();
    return g_on;
}

void Currency_SetWidgetOn(BOOL on)
{
    Sel();
    on = on ? TRUE : FALSE;
    if (on == g_on)
        return;
    g_on = on;
    SaveCurrency();
    if (!g_ready)
        return;
    if (on)
    {
        CurrencyCreate();
        StartFetch();
    }
    else
        CurrencyDestroyWin();
}

/* 編集中のウィジェットを複製して、1つ増やす。増やしたものを編集対象にする。上限なら -1 */
int Currency_AddWidget(void)
{
    EnsureLoaded();
    if (g_nW >= MAX_WIDGETS)
        return -1;
    Widget *src = &g_wd[g_sel], *nw = &g_wd[g_nW];
    InitWidget(nw);
    nw->var = src->var;
    nw->theme = src->theme;
    nw->mask = src->mask;
    nw->main = src->main;
    nw->ud = src->ud;
    nw->size = src->size;
    nw->opa = src->opa;
    nw->range = src->range;
    nw->movable = src->movable;
    g_nW++;
    g_sel = g_nW - 1;
    CW = nw;
    SaveAllWidgets();
    if (g_ready)
    {
        CurrencyCreate();
        StartFetch();
    }
    return g_sel;
}

/* 編集中のウィジェットを削除する (最後の1つは消せない) */
BOOL Currency_RemoveWidget(void)
{
    EnsureLoaded();
    if (g_nW <= 1)
        return FALSE;
    int i = g_sel;
    CW = &g_wd[i];
    CurrencyDestroyWin();
    FreeFonts();
    for (int k = i; k < g_nW - 1; k++)
    {
        g_wd[k] = g_wd[k + 1];
        if (g_wd[k].hwnd) /* 窓が持っている自分の構造体の場所も付け替える */
            SetWindowLongPtrW(g_wd[k].hwnd, GWLP_USERDATA, (LONG_PTR)&g_wd[k]);
    }
    memset(&g_wd[g_nW - 1], 0, sizeof(Widget));
    g_nW--;
    g_sel = ClampI(g_sel, 0, g_nW - 1);
    CW = &g_wd[g_sel];
    SaveAllWidgets();
    return TRUE;
}

int Currency_VariantCount(void) { return N_VARIANTS; }

const wchar_t *Currency_VariantName(int i) { return (i >= 0 && i < N_VARIANTS) ? kVarNames[i] : L""; }

int Currency_GetVariant(void)
{
    Sel();
    return g_var;
}

void Currency_SetVariant(int v)
{
    Sel();
    v = ClampI(v, 0, N_VARIANTS - 1);
    if (v == g_var)
        return;
    g_var = v;
    SaveCurrency();
    CurrencyRelayout();
    ScheduleJobs();
}

int Currency_ThemeCount(void) { return N_THEMES; }

const wchar_t *Currency_ThemeName(int i) { return (i >= 0 && i < N_THEMES) ? kThemeNames[i] : L""; }

int Currency_GetTheme(void)
{
    Sel();
    return g_theme;
}

void Currency_SetTheme(int t)
{
    Sel();
    t = ClampI(t, 0, N_THEMES - 1);
    if (t == g_theme)
        return;
    g_theme = t;
    SaveCurrency();
    CurrencyRender();
}

int Currency_CoinCount(void) { return N_COINS; }

const wchar_t *Currency_CoinName(int i) { return (i >= 0 && i < N_COINS) ? kCoins[i].sym : L""; }

const wchar_t *Currency_CoinFullName(int i) { return (i >= 0 && i < N_COINS) ? kCoins[i].name : L""; }

BOOL Currency_CoinIsCustom(int i)
{
    EnsureLoaded();
    return (i >= 0 && i < N_COINS) ? kCoins[i].custom : FALSE;
}

int Currency_RangeCount(void) { return N_RANGES; }

const wchar_t *Currency_RangeName(int i) { return (i >= 0 && i < N_RANGES) ? kRangeName[i] : L""; }

int Currency_GetRange(void)
{
    Sel();
    return g_range;
}

void Currency_SetRange(int r)
{
    Sel();
    r = ClampI(r, 0, N_RANGES - 1);
    if (r == g_range)
        return;
    g_range = r;
    SaveCurrency();
    CurrencyRender();
    ScheduleJobs();
}

/* 追加した通貨を一覧から外す (標準の 12 通貨は外せない)。番号が詰まるので、表示のビットとメイン通貨も詰め直す */
BOOL Currency_RemoveCoin(int i)
{
    EnsureLoaded();
    if (i < N_BASE || i >= g_nCoins)
        return FALSE;
    for (int k = i; k < g_nCoins - 1; k++)
    {
        g_coins[k] = g_coins[k + 1];
        g_coin[k] = g_coin[k + 1];
        memcpy(g_ch[k], g_ch[k + 1], sizeof(g_ch[k]));
    }
    memset(&g_coins[g_nCoins - 1], 0, sizeof(Coin));
    memset(&g_coin[g_nCoins - 1], 0, sizeof(CoinData));
    memset(g_ch[g_nCoins - 1], 0, sizeof(g_ch[0]));
    g_nCoins--;
    for (int k = 0; k < g_nW; k++)
    {
        Widget *w = &g_wd[k];
        int low = w->mask & ((1 << i) - 1), high = (w->mask >> (i + 1)) << i;
        w->mask = (low | high) & ALL_MASK;
        if (w->main == i)
            w->main = 0;
        else if (w->main > i)
            w->main--;
    }
    g_gen++; /* 取得中の結果は、通貨の番号がずれるので捨てる */
    SaveCoinList();
    SaveAllWidgets();
    RelayoutAll();
    if (AnyWin())
        StartFetch();
    return TRUE;
}

BOOL Currency_CoinSelected(int i)
{
    Sel();
    return (i >= 0 && i < N_COINS) ? (((g_mask >> i) & 1) ? TRUE : FALSE) : FALSE;
}

void Currency_SetCoinSelected(int i, BOOL on)
{
    Sel();
    if (i < 0 || i >= N_COINS)
        return;
    int nm = on ? (g_mask | (1 << i)) : (g_mask & ~(1 << i));
    if (nm == g_mask)
        return;
    g_mask = nm;
    SaveCurrency();
    CurrencyRelayout(); /* 行数が変わるので大きさごと作り直す */
    if (on && !g_coin[i].valid && g_hwnd)
        StartFetch();
    ScheduleJobs();
}

int Currency_GetMain(void)
{
    Sel();
    return g_main;
}

void Currency_SetMain(int i)
{
    Sel();
    i = ClampI(i, 0, N_COINS - 1);
    if (i == g_main)
        return;
    g_main = i;
    SaveCurrency();
    CurrencyRender();
    if (!g_coin[i].valid && g_hwnd)
        StartFetch();
    ScheduleJobs();
}

int Currency_GetVs(void)
{
    EnsureLoaded();
    return g_vs;
}

/* 換算先を変える: 表示中の値を捨て (その換算先のキャッシュがあれば使い)、取り直す */
void Currency_SetVs(int vs)
{
    EnsureLoaded();
    vs = vs ? 1 : 0;
    if (vs == g_vs)
        return;
    g_vs = vs;
    g_gen++;
    memset(g_coin, 0, sizeof(g_coin));
    memset(g_ch, 0, sizeof(g_ch));
    g_upd[0] = 0;
    g_failed = FALSE;
    LoadCache();
    SaveGlobal();
    if (AnyWin())
    {
        RenderAll();
        SetTimer(g_ctl, TIMER_FETCH, FETCH_OK_MS, NULL);
        StartFetch();
    }
}

int Currency_GetUpDown(void)
{
    Sel();
    return g_ud;
}

void Currency_SetUpDown(int ud)
{
    Sel();
    ud = ud ? 1 : 0;
    if (ud == g_ud)
        return;
    g_ud = ud;
    SaveCurrency();
    CurrencyRender();
}

int Currency_GetSize(void)
{
    Sel();
    return g_size;
}

void Currency_SetSize(int pct)
{
    Sel();
    pct = ClampI(pct, 60, 200);
    if (pct == g_size)
        return;
    g_size = pct;
    SaveCurrency();
    CurrencyRelayout();
}

int Currency_GetOpacity(void)
{
    Sel();
    return g_opa;
}

void Currency_SetOpacity(int pct)
{
    Sel();
    pct = ClampI(pct, 30, 100);
    if (pct == g_opa)
        return;
    g_opa = pct;
    SaveCurrency();
    CurrencyRender();
}

BOOL Currency_Movable(void)
{
    Sel();
    return g_movable;
}

void Currency_SetMovable(BOOL on)
{
    Sel();
    g_movable = on ? TRUE : FALSE;
    SaveCurrency();
}

void Currency_ResetPosition(void)
{
    Sel();
    g_x = g_y = POS_AUTO;
    if (g_hwnd)
    {
        AutoPos();
        ClampToWork();
        SetWindowPos(g_hwnd, NULL, g_x, g_y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
    SaveCurrency();
}

/* 通貨を検索して追加するダイアログ (閉じるまで戻らない)。追加した通貨の数を返す */
int Currency_SearchAdd(HWND owner)
{
    EnsureLoaded();
    static BOOL reg;
    static BOOL open; /* 二重に開かない */
    if (open)
        return 0;
    HINSTANCE hi = GetModuleHandleW(NULL);
    if (!reg)
    {
        WNDCLASSEXW wc;
        memset(&wc, 0, sizeof(wc));
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = SearchProc;
        wc.hInstance = hi;
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        wc.lpszClassName = L"PromCurrencySearch";
        RegisterClassExW(&wc);
        reg = TRUE;
    }
    SState *st = (SState *)calloc(1, sizeof(SState));
    if (!st)
        return 0;
    if (owner && !IsWindow(owner))
        owner = NULL;
    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU, ex = WS_EX_TOPMOST | WS_EX_DLGMODALFRAME;
    RECT rc = {0, 0, S(460), S(390)};
    AdjustWindowRectEx(&rc, style, FALSE, ex);
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    MONITORINFO mi;
    memset(&mi, 0, sizeof(mi));
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(MonitorFromWindow(owner, MONITOR_DEFAULTTOPRIMARY), &mi);
    int x = mi.rcWork.left + ((mi.rcWork.right - mi.rcWork.left) - w) / 2;
    int y = mi.rcWork.top + ((mi.rcWork.bottom - mi.rcWork.top) - h) / 3;
    HWND dlg = CreateWindowExW(ex, L"PromCurrencySearch", L"通貨を検索して追加", style, x, y, w, h, owner, NULL, hi, st);
    if (!dlg)
    {
        free(st);
        return 0;
    }
    open = TRUE;
    if (owner)
        EnableWindow(owner, FALSE);
    ShowWindow(dlg, SW_SHOW);
    SetForegroundWindow(dlg);
    SetFocus(st->edit);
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
    int added = st->added;
    if (st->font)
        DeleteObject(st->font);
    free(st);
    open = FALSE;
    return added;
}

/* 今すぐ更新 (無料枠の回数制限を守るため、15秒に1回まで) */
void Currency_Refresh(void)
{
    EnsureLoaded();
    if (!AnyWin())
        return;
    if (g_inflight > 0 || (GetTickCount() - g_lastFetchTick) < FETCH_MIN_GAP_MS)
        return;
    g_failed = FALSE;
    StartFetch();
    RenderAll();
}

/* 設定ページに出す、取得の状況 */
void Currency_Status(wchar_t *out, int cch)
{
    EnsureLoaded();
    BOOL any = FALSE;
    for (int i = 0; i < N_COINS; i++)
        any = any || g_coin[i].valid;
    const wchar_t *why = g_lastHttp == 429 ? L"アクセスが集中しています。しばらくして自動で再試行します" : L"ネットワーク接続を確認してください";
    if (!g_master)
        _snwprintf(out, cch, L"レート表示がオフです");
    else if (any && g_failed)
        _snwprintf(out, cch, L"更新に失敗しました (最終更新 %s)", g_upd[0] ? g_upd : L"-");
    else if (any)
        _snwprintf(out, cch, L"最終更新 %s%s", g_upd[0] ? g_upd : L"-", g_inflight > 0 ? L"  ·  更新中…" : L"");
    else if (g_failed)
        _snwprintf(out, cch, L"取得できませんでした。%s", why);
    else
        _snwprintf(out, cch, L"取得中…");
    out[cch - 1] = 0;
}

void Currency_Init(HINSTANCE hInst)
{
    g_hInst = hInst;
    EnsureLoaded();

    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = CurrencyProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = L"PromCurrencyWnd";
    RegisterClassExW(&wc);

    WNDCLASSEXW cc;
    memset(&cc, 0, sizeof(cc));
    cc.cbSize = sizeof(cc);
    cc.lpfnWndProc = CtlProc;
    cc.hInstance = hInst;
    cc.lpszClassName = L"PromCurrencyCtl";
    RegisterClassExW(&cc);
    g_ctl = CreateWindowExW(0, L"PromCurrencyCtl", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, NULL, hInst, NULL);
    if (g_ctl)
        SetTimer(g_ctl, TIMER_FETCH, FETCH_OK_MS, NULL);

    g_ready = TRUE;
    CreateAll();
    if (AnyWin())
    {
        SaveAllWidgets(); /* 自動配置した位置を記録 */
        StartFetch();     /* 表示と同時に最新のレートを取りに行く (キャッシュがあればそれを先に表示済み) */
    }
}

void Currency_Shutdown(void)
{
    g_ready = FALSE;
    DestroyAll();
    for (int k = 0; k < MAX_WIDGETS; k++)
    {
        CW = &g_wd[k];
        FreeFonts();
    }
    CW = &g_wd[0];
    if (g_ctl)
        DestroyWindow(g_ctl);
    g_ctl = NULL;
}