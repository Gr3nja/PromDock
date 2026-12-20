#define _CRT_SECURE_NO_WARNINGS
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include <windows.h>
#include <shellapi.h>
#include <winhttp.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "github_parse.h"
#include "localization.h"
#include "version.h"
#include "widget_zorder.h"

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "winhttp.lib")
#endif

#define SETTINGS_PAGE_GITHUB 12
#define TIMER_Z 2
#define TIMER_FETCH 3
#define WM_GITHUB (WM_APP + 20)
#define POS_AUTO 0x7fffffff
#define FETCH_OK_MS (30 * 60 * 1000)
#define FETCH_RETRY_MS (5 * 60 * 1000)
#define GITHUB_MAX_RESPONSE (512 * 1024)
#define GITHUB_WIDGET_DESIGN_COUNT 4
#define GITHUB_GRAPH_DESIGN_COUNT 4
#define MENU_REFRESH 1
#define MENU_MOVABLE 2
#define MENU_HIDE 3
#define MENU_SETTINGS 4
#define REPO_DIALOG_OK 1
#define REPO_DIALOG_CANCEL 2
#define REPO_DIALOG_EDIT 3

void Settings_OpenPage(int page);
void GitHub_SetEnabled(BOOL on);
void GitHub_SetMovable(BOOL on);

typedef struct
{
    wchar_t fullName[128];
    wchar_t description[256];
    wchar_t language[32];
    wchar_t htmlUrl[512];
    wchar_t updatedAt[32];
    int stars, forks, issues;
    BOOL valid;
} GitHubData;

typedef struct
{
    GitHubContributionData graph;
    BOOL valid;
} GitHubGraphData;

typedef struct
{
    wchar_t repo[128];
    LONG generation;
} FetchRequest;

static HINSTANCE g_hInst;
static wchar_t g_ini[MAX_PATH];
static BOOL g_on, g_inited, g_movable = TRUE, g_ready;
static int g_size = 100, g_opa = 78, g_x = POS_AUTO, g_y = POS_AUTO, g_zOrder = 1;
static int g_widgetDesign, g_graphDesign;
static wchar_t g_repo[128] = L"Gr3nja/PromDock";
static float g_dpi = 1.0f;

static HWND g_hwnd;
static HDC g_dc;
static HBITMAP g_dib, g_old;
static uint32_t *g_bits;
static int g_W, g_H;
static BOOL g_classRegistered;

static GitHubData g_data, g_pending;
static BOOL g_pendingReady, g_pendingError;
static GitHubGraphData g_graph, g_pendingGraph;
static BOOL g_pendingGraphReady;
static CRITICAL_SECTION g_cs;
static BOOL g_csReady, g_shutdown;
static volatile LONG g_fetching;
static volatile LONG g_repoGeneration;
static HANDLE g_fetchThread;
static ULONGLONG g_lastFetch;
static wchar_t g_status[96];
static BOOL g_statusError;
static LONG g_pendingGeneration;

static HWND g_repoDialog;
static wchar_t g_repoDialogValue[128];
static BOOL g_repoDialogResult;

static int ClampI(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

static COLORREF ColorRefFromArgb(uint32_t argb)
{
    return RGB((argb >> 16) & 255, (argb >> 8) & 255, argb & 255);
}

static void SaveIni(void)
{
    wchar_t b[32];
    WritePrivateProfileStringW(L"GitHub", L"enabled", g_on ? L"1" : L"0", g_ini);
    WritePrivateProfileStringW(L"GitHub", L"repository", g_repo, g_ini);
    _snwprintf(b, 32, L"%d", g_size);
    WritePrivateProfileStringW(L"GitHub", L"size", b, g_ini);
    _snwprintf(b, 32, L"%d", g_opa);
    WritePrivateProfileStringW(L"GitHub", L"opacity", b, g_ini);
    _snwprintf(b, 32, L"%d", g_x);
    WritePrivateProfileStringW(L"GitHub", L"x", b, g_ini);
    _snwprintf(b, 32, L"%d", g_y);
    WritePrivateProfileStringW(L"GitHub", L"y", b, g_ini);
    _snwprintf(b, 32, L"%d", g_zOrder);
    WritePrivateProfileStringW(L"GitHub", L"z_order", b, g_ini);
    _snwprintf(b, 32, L"%d", g_widgetDesign);
    WritePrivateProfileStringW(L"GitHub", L"widget_design", b, g_ini);
    _snwprintf(b, 32, L"%d", g_graphDesign);
    WritePrivateProfileStringW(L"GitHub", L"graph_design", b, g_ini);
    WritePrivateProfileStringW(L"GitHub", L"movable", g_movable ? L"1" : L"0", g_ini);
}

static BOOL ValidRepository(const wchar_t *repo)
{
    if (!repo || !repo[0])
        return FALSE;
    const wchar_t *slash = wcschr(repo, L'/');
    if (!slash || slash == repo || slash[1] == 0 || wcschr(slash + 1, L'/'))
        return FALSE;
    if ((int)wcslen(repo) >= 128)
        return FALSE;
    for (const wchar_t *p = repo; *p; p++)
    {
        if (*p == L'/')
            continue;
        if (!((*p >= L'a' && *p <= L'z') || (*p >= L'A' && *p <= L'Z') ||
              (*p >= L'0' && *p <= L'9')) &&
            *p != L'-' && *p != L'_' && *p != L'.')
            return FALSE;
    }
    return TRUE;
}

static void LoadIni(void)
{
    GetModuleFileNameW(NULL, g_ini, MAX_PATH);
    wchar_t *slash = wcsrchr(g_ini, L'\\');
    if (slash)
        wcscpy(slash + 1, L"github.ini");
    else
        wcscpy(g_ini, L"github.ini");

    g_on = GetPrivateProfileIntW(L"GitHub", L"enabled", 0, g_ini) != 0;
    wchar_t repo[128];
    GetPrivateProfileStringW(L"GitHub", L"repository", L"Gr3nja/PromDock", repo, 128, g_ini);
    if (ValidRepository(repo))
        wcscpy(g_repo, repo);
    g_size = ClampI((int)GetPrivateProfileIntW(L"GitHub", L"size", 100, g_ini), 70, 150);
    g_opa = ClampI((int)GetPrivateProfileIntW(L"GitHub", L"opacity", 78, g_ini), 30, 100);
    g_x = (int)GetPrivateProfileIntW(L"GitHub", L"x", POS_AUTO, g_ini);
    g_y = (int)GetPrivateProfileIntW(L"GitHub", L"y", POS_AUTO, g_ini);
    g_zOrder = ClampI((int)GetPrivateProfileIntW(L"GitHub", L"z_order", 1, g_ini), 0, 1);
    g_widgetDesign = ClampI((int)GetPrivateProfileIntW(L"GitHub", L"widget_design", 0, g_ini),
                            0, GITHUB_WIDGET_DESIGN_COUNT - 1);
    g_graphDesign = ClampI((int)GetPrivateProfileIntW(L"GitHub", L"graph_design", 0, g_ini),
                           0, GITHUB_GRAPH_DESIGN_COUNT - 1);
    g_movable = GetPrivateProfileIntW(L"GitHub", L"movable", 1, g_ini) != 0;
}

static void EnsureInit(void)
{
    if (g_inited)
        return;
    g_inited = TRUE;
    LoadIni();
    InitializeCriticalSection(&g_cs);
    g_csReady = TRUE;
    HDC dc = GetDC(NULL);
    g_dpi = (float)GetDeviceCaps(dc, LOGPIXELSX) / 96.0f;
    ReleaseDC(NULL, dc);
    g_ready = TRUE;
}

static BOOL Utf8ToWide(const char *src, wchar_t *out, int cch)
{
    if (!src || !out || cch < 1)
        return FALSE;
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, src, -1, out, cch);
    if (n > 0)
        return TRUE;
    out[0] = 0;
    return FALSE;
}

static BOOL HttpGet(const wchar_t *host, const wchar_t *path, const wchar_t *accept, char **out)
{
    BOOL ok = FALSE;
    char *buf = NULL;
    size_t len = 0, cap = 0;
    HINTERNET session = WinHttpOpen(L"PromDock/" PROMDOCK_VERSION_W, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session)
        return FALSE;
    WinHttpSetTimeouts(session, 5000, 5000, 8000, 12000);
    HINTERNET connection = WinHttpConnect(session, host, INTERNET_DEFAULT_HTTPS_PORT, 0);
    HINTERNET request = connection
                            ? WinHttpOpenRequest(connection, L"GET", path, NULL, WINHTTP_NO_REFERER,
                                                 WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE)
                            : NULL;
    if (request &&
        WinHttpSendRequest(request, accept, (DWORD)-1,
                           WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
        WinHttpReceiveResponse(request, NULL))
    {
        DWORD code = 0, size = sizeof(code);
        if (WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                WINHTTP_HEADER_NAME_BY_INDEX, &code, &size, WINHTTP_NO_HEADER_INDEX) &&
            code == 200)
        {
            ok = TRUE;
            for (;;)
            {
                DWORD available = 0, got = 0;
                if (!WinHttpQueryDataAvailable(request, &available) || available == 0)
                    break;
                if (len + available > GITHUB_MAX_RESPONSE)
                {
                    ok = FALSE;
                    break;
                }
                if (len + available + 1 > cap)
                {
                    size_t next = (len + available + 1) * 2;
                    if (next > GITHUB_MAX_RESPONSE + 1)
                        next = GITHUB_MAX_RESPONSE + 1;
                    char *nextBuf = (char *)realloc(buf, next);
                    if (!nextBuf)
                    {
                        ok = FALSE;
                        break;
                    }
                    buf = nextBuf;
                    cap = next;
                }
                if (!WinHttpReadData(request, buf + len, available, &got) || got == 0)
                {
                    ok = FALSE;
                    break;
                }
                len += got;
            }
        }
    }
    if (request)
        WinHttpCloseHandle(request);
    if (connection)
        WinHttpCloseHandle(connection);
    WinHttpCloseHandle(session);
    if (!ok || !buf)
    {
        free(buf);
        return FALSE;
    }
    buf[len] = 0;
    *out = buf;
    return TRUE;
}

static DWORD WINAPI FetchThread(LPVOID arg)
{
    FetchRequest *request = (FetchRequest *)arg;
    wchar_t repo[128];
    wcscpy(repo, request->repo);
    LONG generation = request->generation;
    free(request);
    wchar_t path[256];
    _snwprintf(path, 256, L"/repos/%ls", repo);
    path[255] = 0;

    char *json = NULL, *contributions = NULL;
    GitHubParsedData parsed;
    BOOL success = HttpGet(L"api.github.com", path,
                           L"Accept: application/vnd.github+json\r\n", &json) &&
                   GitHubParseRepositoryJson(json, &parsed);
    free(json);

    const wchar_t *slash = wcschr(repo, L'/');
    wchar_t owner[128];
    wcsncpy(owner, repo, (size_t)(slash - repo));
    owner[slash - repo] = 0;
    wchar_t graphPath[256];
    _snwprintf(graphPath, 256, L"/users/%ls/contributions", owner);
    graphPath[255] = 0;
    GitHubContributionData graph;
    BOOL graphSuccess = HttpGet(L"github.com", graphPath,
                                L"Accept: text/html\r\n", &contributions) &&
                        GitHubParseContributionHtml(contributions, &graph);
    free(contributions);

    if (g_csReady)
    {
        EnterCriticalSection(&g_cs);
        g_pendingGeneration = generation;
        g_pendingReady = success;
        g_pendingError = !success;
        g_pendingGraphReady = graphSuccess;
        g_pendingGraph.valid = FALSE;
        if (graphSuccess)
        {
            g_pendingGraph.graph = graph;
            g_pendingGraph.valid = TRUE;
        }
        if (success)
        {
            memset(&g_pending, 0, sizeof(g_pending));
            Utf8ToWide(parsed.fullName, g_pending.fullName, 128);
            Utf8ToWide(parsed.description, g_pending.description, 256);
            Utf8ToWide(parsed.language, g_pending.language, 32);
            Utf8ToWide(parsed.htmlUrl, g_pending.htmlUrl, 512);
            Utf8ToWide(parsed.updatedAt, g_pending.updatedAt, 32);
            g_pending.stars = parsed.stars;
            g_pending.forks = parsed.forks;
            g_pending.issues = parsed.issues;
            g_pending.valid = TRUE;
        }
        LeaveCriticalSection(&g_cs);
    }
    InterlockedExchange(&g_fetching, FALSE);
    if (g_hwnd && !g_shutdown)
        PostMessageW(g_hwnd, WM_GITHUB, 0, 0);
    return 0;
}

static void FetchNow(BOOL force)
{
    if (!g_ready || g_fetching || (!force && g_lastFetch &&
                                  GetTickCount64() - g_lastFetch < FETCH_OK_MS))
        return;
    g_fetching = TRUE;
    g_statusError = FALSE;
    wcscpy(g_status, Locale_Translate(L"取得中"));
    FetchRequest *request = (FetchRequest *)malloc(sizeof(*request));
    if (!request)
    {
        g_fetching = FALSE;
        g_statusError = TRUE;
        wcscpy(g_status, Locale_Translate(L"取得に失敗しました"));
        return;
    }
    wcscpy(request->repo, g_repo);
    request->generation = InterlockedCompareExchange(&g_repoGeneration, 0, 0);
    g_fetchThread = CreateThread(NULL, 0, FetchThread, request, 0, NULL);
    if (!g_fetchThread)
    {
        free(request);
        g_fetching = FALSE;
        g_statusError = TRUE;
        wcscpy(g_status, Locale_Translate(L"取得に失敗しました"));
    }
}

static void FreeBuffers(void)
{
    if (g_dc)
    {
        if (g_old)
            SelectObject(g_dc, g_old);
        DeleteDC(g_dc);
        g_dc = NULL;
    }
    if (g_dib)
    {
        DeleteObject(g_dib);
        g_dib = NULL;
    }
    g_old = NULL;
    g_bits = NULL;
}

static BOOL MakeBuffers(void)
{
    FreeBuffers();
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
    if (!g_dib)
        return FALSE;
    g_old = (HBITMAP)SelectObject(g_dc, g_dib);
    return TRUE;
}

static void ResizeWindow(void)
{
    g_W = (int)(420 * g_dpi * g_size / 100.0f);
    g_H = (int)(300 * g_dpi * g_size / 100.0f);
    g_W = ClampI(g_W, 280, 700);
    g_H = ClampI(g_H, 300, 520);
    if (g_hwnd)
    {
        SetWindowPos(g_hwnd, NULL, 0, 0, g_W, g_H, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        MakeBuffers();
    }
}

static void AutoPos(void)
{
    MONITORINFO mi;
    memset(&mi, 0, sizeof(mi));
    mi.cbSize = sizeof(mi);
    POINT pt = {0, 0};
    GetMonitorInfoW(MonitorFromPoint(pt, MONITOR_DEFAULTTOPRIMARY), &mi);
    g_x = mi.rcWork.right - g_W - (int)(40 * g_dpi);
    g_y = mi.rcWork.bottom - g_H - (int)(40 * g_dpi);
}

static void ClampToWork(void)
{
    MONITORINFO mi;
    memset(&mi, 0, sizeof(mi));
    mi.cbSize = sizeof(mi);
    POINT pt = {g_x, g_y};
    GetMonitorInfoW(MonitorFromPoint(pt, MONITOR_DEFAULTTOPRIMARY), &mi);
    g_x = ClampI(g_x, mi.rcWork.left, mi.rcWork.right - g_W);
    g_y = ClampI(g_y, mi.rcWork.top, mi.rcWork.bottom - g_H);
}

static void ZPlace(void)
{
    if (g_hwnd)
        Settings_ApplyWidgetZOrder(g_hwnd, NULL, g_zOrder);
}

static void DrawTextBox(const wchar_t *text, int x, int y, int w, int h, HFONT font, uint32_t color)
{
    if (!text || !text[0])
        return;
    HGDIOBJ old = SelectObject(g_dc, font);
    SetBkMode(g_dc, TRANSPARENT);
    SetTextColor(g_dc, color);
    RECT rc = {x, y, x + w, y + h};
    DrawTextW(g_dc, text, -1, &rc, DT_LEFT | DT_WORDBREAK | DT_END_ELLIPSIS | DT_NOPREFIX);
    SelectObject(g_dc, old);
}

static void Render(void)
{
    if (!g_hwnd || !g_dc || !g_bits)
        return;
    static const uint32_t kWidgetBg[GITHUB_WIDGET_DESIGN_COUNT] = {
        0xFF20252B, 0xFFF6F8FA, 0xFF100A24, 0xFF1A1238};
    static const uint32_t kWidgetTitle[GITHUB_WIDGET_DESIGN_COUNT] = {
        0xFFFFFFFF, 0xFF24292F, 0xFFFFFFFF, 0xFFFFFFFF};
    static const uint32_t kWidgetAccent[GITHUB_WIDGET_DESIGN_COUNT] = {
        0xFF58A6FF, 0xFF0969DA, 0xFFBC8AFF, 0xFFFF8F70};
    static const uint32_t kWidgetText[GITHUB_WIDGET_DESIGN_COUNT] = {
        0xFFE6EDF3, 0xFF24292F, 0xFFE6EDF3, 0xFFF4E8FF};
    static const uint32_t kWidgetSub[GITHUB_WIDGET_DESIGN_COUNT] = {
        0xFFAAB4BE, 0xFF57606A, 0xFFC9D1D9, 0xFFD8C8E8};
    static const uint32_t kWidgetChip[GITHUB_WIDGET_DESIGN_COUNT] = {
        0xFF30363D, 0xFFEAEEF2, 0xFF25133D, 0xFF2A1D4D};
    uint32_t bg = kWidgetBg[g_widgetDesign];
    for (int i = 0; i < g_W * g_H; i++)
        g_bits[i] = 0;
    HBRUSH brush = CreateSolidBrush(ColorRefFromArgb(bg));
    HGDIOBJ old = SelectObject(g_dc, brush);
    RoundRect(g_dc, 0, 0, g_W, g_H, (int)(18 * g_dpi), (int)(18 * g_dpi));
    SelectObject(g_dc, old);
    DeleteObject(brush);

    HFONT titleFont = CreateFontW(-(int)(18 * g_dpi), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    HFONT bodyFont = CreateFontW(-(int)(15 * g_dpi), 0, 0, 0, FW_NORMAL, 0, 0, 0,
                                 DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                 ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    HFONT smallFont = CreateFontW(-(int)(13 * g_dpi), 0, 0, 0, FW_NORMAL, 0, 0, 0,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Segoe UI");

    int m = (int)(18 * g_dpi);
    DrawTextBox(Locale_Translate(L"GitHub"), m, m, g_W - m * 2, (int)(24 * g_dpi),
                titleFont, ColorRefFromArgb(kWidgetTitle[g_widgetDesign]));
    DrawTextBox(g_data.valid ? g_data.fullName : g_repo, m, (int)(48 * g_dpi),
                g_W - m * 2, (int)(26 * g_dpi), titleFont,
                ColorRefFromArgb(kWidgetAccent[g_widgetDesign]));
    HPEN accentPen = CreatePen(PS_SOLID, (int)(2 * g_dpi), ColorRefFromArgb(kWidgetAccent[g_widgetDesign]));
    HGDIOBJ oldPen = SelectObject(g_dc, accentPen);
    MoveToEx(g_dc, m, (int)(80 * g_dpi), NULL);
    LineTo(g_dc, g_W - m, (int)(80 * g_dpi));
    SelectObject(g_dc, oldPen);
    DeleteObject(accentPen);
    if (g_data.valid)
    {
        DrawTextBox(g_data.description, m, (int)(78 * g_dpi), g_W - m * 2,
                    (int)(68 * g_dpi), bodyFont,
                    ColorRefFromArgb(kWidgetText[g_widgetDesign]));
        wchar_t stats[160];
        _snwprintf(stats, 160, L"%ls  %d  ·  %ls  %d  ·  %ls  %d",
                   Locale_Translate(L"スター"), g_data.stars, Locale_Translate(L"フォーク"),
                   g_data.forks, Locale_Translate(L"Issue"), g_data.issues);
        stats[159] = 0;
        HBRUSH chipBrush = CreateSolidBrush(ColorRefFromArgb(kWidgetChip[g_widgetDesign]));
        old = SelectObject(g_dc, chipBrush);
        RoundRect(g_dc, m, g_H - (int)(58 * g_dpi), g_W - m, g_H - (int)(22 * g_dpi),
                  (int)(10 * g_dpi), (int)(10 * g_dpi));
        SelectObject(g_dc, old);
        DeleteObject(chipBrush);
        DrawTextBox(stats, m, g_H - (int)(52 * g_dpi), g_W - m * 2,
                    (int)(26 * g_dpi), smallFont,
                    ColorRefFromArgb(kWidgetSub[g_widgetDesign]));
    }
    else
    {
        DrawTextBox(g_status, m, (int)(70 * g_dpi), g_W - m * 2,
                    (int)(70 * g_dpi), bodyFont,
                    ColorRefFromArgb(kWidgetSub[g_widgetDesign]));
    }

    if (g_graph.valid)
    {
        static const uint32_t kGraphColors[GITHUB_GRAPH_DESIGN_COUNT][5] = {
            {0xFF161B22, 0xFF0E4429, 0xFF006D32, 0xFF26A641, 0xFF39D353},
            {0xFF161B22, 0xFF0D3B66, 0xFF0A66C2, 0xFF4A90E2, 0xFF67D4FF},
            {0xFF161B22, 0xFF3B1F5E, 0xFF6B3FA0, 0xFFB267D9, 0xFFE4A5FF},
            {0xFF161B22, 0xFF5C1A13, 0xFFA33A22, 0xFFE06036, 0xFFFFAD70}};
        int cell = (g_W - m * 2 - 52 * 2) / 53;
        if (cell < 3)
            cell = 3;
        if (cell > 6)
            cell = 6;
        int gap = cell >= 5 ? 2 : 1;
        int gridW = 53 * (cell + gap) - gap;
        int x0 = (g_W - gridW) / 2;
        int y0 = g_H - (int)(122 * g_dpi);
        DrawTextBox(Locale_Translate(L"Contribution Graph"), m, y0 - (int)(24 * g_dpi),
                    g_W - m * 2, (int)(20 * g_dpi), smallFont,
                    ColorRefFromArgb(kWidgetSub[g_widgetDesign]));
        for (int i = 0; i < g_graph.graph.count; i++)
        {
            int week = i / 7;
            int day = i % 7;
            int level = ClampI(g_graph.graph.level[i], 0, 4);
            HBRUSH cellBrush = CreateSolidBrush(
                ColorRefFromArgb(kGraphColors[g_graphDesign][level]));
            HGDIOBJ oldCellBrush = SelectObject(g_dc, cellBrush);
            RECT cellRect = {x0 + week * (cell + gap), y0 + day * (cell + gap),
                             x0 + week * (cell + gap) + cell,
                             y0 + day * (cell + gap) + cell};
            RoundRect(g_dc, cellRect.left, cellRect.top, cellRect.right, cellRect.bottom,
                      (int)(2 * g_dpi), (int)(2 * g_dpi));
            SelectObject(g_dc, oldCellBrush);
            DeleteObject(cellBrush);
        }
    }

    DeleteObject(titleFont);
    DeleteObject(bodyFont);
    DeleteObject(smallFont);

    POINT src = {0, 0};
    SIZE size = {g_W, g_H};
    BLENDFUNCTION bf = {AC_SRC_OVER, 0, (BYTE)(g_opa * 255 / 100), AC_SRC_ALPHA};
    UpdateLayeredWindow(g_hwnd, NULL, NULL, &size, g_dc, &src, 0, &bf, ULW_ALPHA);
}

static LRESULT CALLBACK GitHubProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m)
    {
    case WM_TIMER:
        if (w == TIMER_Z)
            ZPlace();
        else if (w == TIMER_FETCH)
        {
            ULONGLONG now = GetTickCount64();
            if (!g_lastFetch || now - g_lastFetch >= FETCH_OK_MS)
                FetchNow(FALSE);
        }
        return 0;
    case WM_GITHUB:
    {
        if (g_fetchThread)
        {
            CloseHandle(g_fetchThread);
            g_fetchThread = NULL;
        }
        BOOL ready = FALSE, error = FALSE;
        BOOL graphReady = FALSE;
        LONG pendingGeneration = 0;
        if (g_csReady)
        {
            EnterCriticalSection(&g_cs);
            ready = g_pendingReady;
            error = g_pendingError;
            graphReady = g_pendingGraphReady;
            pendingGeneration = g_pendingGeneration;
            if (pendingGeneration != InterlockedCompareExchange(&g_repoGeneration, 0, 0))
            {
                g_pendingReady = FALSE;
                g_pendingError = FALSE;
                g_pendingGraphReady = FALSE;
                LeaveCriticalSection(&g_cs);
                FetchNow(TRUE);
                return 0;
            }
            if (ready)
                g_data = g_pending;
            if (graphReady)
                g_graph = g_pendingGraph;
            g_pendingReady = FALSE;
            g_pendingError = FALSE;
            g_pendingGraphReady = FALSE;
            LeaveCriticalSection(&g_cs);
        }
        if (ready)
        {
            g_lastFetch = GetTickCount64();
            g_statusError = FALSE;
            wcscpy(g_status, Locale_Translate(L"取得完了"));
        }
        else if (error)
        {
            g_lastFetch = GetTickCount64() - (FETCH_OK_MS - FETCH_RETRY_MS);
            g_statusError = TRUE;
            wcscpy(g_status, Locale_Translate(L"取得に失敗しました"));
        }
        Render();
        return 0;
    }
    case WM_NCHITTEST:
        return g_movable ? HTCAPTION : HTCLIENT;
    case WM_LBUTTONUP:
        if (g_data.valid && g_data.htmlUrl[0])
            ShellExecuteW(NULL, L"open", g_data.htmlUrl, NULL, NULL, SW_SHOWNORMAL);
        return 0;
    case WM_RBUTTONUP:
    case WM_CONTEXTMENU:
    {
        HMENU menu = CreatePopupMenu();
        AppendMenuW(menu, MF_STRING, MENU_REFRESH, Locale_Translate(L"今すぐ更新"));
        AppendMenuW(menu, MF_STRING | (g_movable ? MF_CHECKED : 0), MENU_MOVABLE,
                    Locale_Translate(L"ドラッグで移動"));
        AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
        AppendMenuW(menu, MF_STRING, MENU_HIDE, Locale_Translate(L"GitHubを消す"));
        AppendMenuW(menu, MF_STRING, MENU_SETTINGS, Locale_Translate(L"アプリ設定"));
        POINT pt;
        GetCursorPos(&pt);
        int cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, h, NULL);
        DestroyMenu(menu);
        if (cmd == MENU_REFRESH)
            FetchNow(TRUE);
        else if (cmd == MENU_MOVABLE)
            GitHub_SetMovable(!g_movable);
        else if (cmd == MENU_HIDE)
            GitHub_SetEnabled(FALSE);
        else if (cmd == MENU_SETTINGS)
            Settings_OpenPage(SETTINGS_PAGE_GITHUB);
        return 0;
    }
    case WM_EXITSIZEMOVE:
    {
        RECT rc;
        GetWindowRect(h, &rc);
        g_x = rc.left;
        g_y = rc.top;
        SaveIni();
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        BeginPaint(h, &ps);
        EndPaint(h, &ps);
        Render();
        return 0;
    }
    }
    return DefWindowProcW(h, m, w, l);
}

static void DestroyWin(void)
{
    if (g_fetchThread)
    {
        WaitForSingleObject(g_fetchThread, 15000);
        CloseHandle(g_fetchThread);
        g_fetchThread = NULL;
    }
    if (g_hwnd)
    {
        KillTimer(g_hwnd, TIMER_Z);
        KillTimer(g_hwnd, TIMER_FETCH);
        DestroyWindow(g_hwnd);
    }
    g_hwnd = NULL;
    FreeBuffers();
}

static void CreateWin(void)
{
    if (g_hwnd || !g_on || !g_ready)
        return;
    if (!g_classRegistered)
    {
        WNDCLASSEXW wc;
        memset(&wc, 0, sizeof(wc));
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = GitHubProc;
        wc.hInstance = g_hInst;
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.lpszClassName = L"PromGitHubWnd";
        g_classRegistered = RegisterClassExW(&wc) != 0;
    }
    if (!g_classRegistered)
        return;
    ResizeWindow();
    if (g_x == POS_AUTO || g_y == POS_AUTO)
        AutoPos();
    ClampToWork();
    g_hwnd = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_LAYERED, L"PromGitHubWnd", L"PromGitHub",
                             WS_POPUP, g_x, g_y, g_W, g_H, NULL, NULL, g_hInst, NULL);
    if (!g_hwnd || !MakeBuffers())
    {
        DestroyWin();
        return;
    }
    ZPlace();
    ShowWindow(g_hwnd, SW_SHOWNOACTIVATE);
    SetTimer(g_hwnd, TIMER_Z, 1000, NULL);
    SetTimer(g_hwnd, TIMER_FETCH, 5 * 60 * 1000, NULL);
    Render();
    FetchNow(TRUE);
}

static LRESULT CALLBACK RepoDialogProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    switch (m)
    {
    case WM_CREATE:
    {
        CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", g_repo, WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                        16, 42, 310, 26, h, (HMENU)REPO_DIALOG_EDIT, g_hInst, NULL);
        CreateWindowExW(0, L"BUTTON", L"OK", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                        160, 82, 78, 30, h, (HMENU)REPO_DIALOG_OK, g_hInst, NULL);
        CreateWindowExW(0, L"BUTTON", Locale_Translate(L"キャンセル"), WS_CHILD | WS_VISIBLE,
                        248, 82, 78, 30, h, (HMENU)REPO_DIALOG_CANCEL, g_hInst, NULL);
        SetDlgItemTextW(h, REPO_DIALOG_EDIT, g_repo);
        SendDlgItemMessageW(h, REPO_DIALOG_EDIT, EM_SETSEL, 0, -1);
        SetFocus(GetDlgItem(h, REPO_DIALOG_EDIT));
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(w) == REPO_DIALOG_OK)
        {
            GetDlgItemTextW(h, REPO_DIALOG_EDIT, g_repoDialogValue, 128);
            g_repoDialogResult = ValidRepository(g_repoDialogValue);
            if (!g_repoDialogResult)
                MessageBoxW(h, Locale_Translate(L"owner/repository の形式で入力してください。"),
                            L"GitHub", MB_OK | MB_ICONWARNING);
            else
                DestroyWindow(h);
        }
        else if (LOWORD(w) == REPO_DIALOG_CANCEL)
        {
            g_repoDialogResult = FALSE;
            DestroyWindow(h);
        }
        return 0;
    case WM_CLOSE:
        g_repoDialogResult = FALSE;
        DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        g_repoDialog = NULL;
        return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

void GitHub_Init(HINSTANCE hInst)
{
    g_hInst = hInst;
    EnsureInit();
    if (g_on)
        CreateWin();
}

void GitHub_Shutdown(void)
{
    g_shutdown = TRUE;
    DestroyWin();
    if (g_csReady)
    {
        DeleteCriticalSection(&g_cs);
        g_csReady = FALSE;
    }
}

BOOL GitHub_Enabled(void)
{
    EnsureInit();
    return g_on;
}

void GitHub_SetEnabled(BOOL on)
{
    EnsureInit();
    g_on = on != 0;
    SaveIni();
    if (g_on)
        CreateWin();
    else
        DestroyWin();
}

void GitHub_SetRepository(const wchar_t *repo)
{
    EnsureInit();
    if (!ValidRepository(repo))
        return;
    wcscpy(g_repo, repo);
    InterlockedIncrement(&g_repoGeneration);
    SaveIni();
    g_data.valid = FALSE;
    g_graph.valid = FALSE;
    g_statusError = FALSE;
    wcscpy(g_status, Locale_Translate(L"取得中"));
    g_lastFetch = 0;
    if (g_hwnd)
    {
        Render();
        FetchNow(TRUE);
    }
}

void GitHub_RepositoryLabel(wchar_t *out, int cch)
{
    EnsureInit();
    if (!out || cch < 1)
        return;
    wcsncpy(out, g_repo, cch - 1);
    out[cch - 1] = 0;
}

BOOL GitHub_PickRepository(HWND owner)
{
    EnsureInit();
    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = RepoDialogProc;
    wc.hInstance = g_hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"PromGitHubRepoDialog";
    RegisterClassExW(&wc);

    g_repoDialogResult = FALSE;
    g_repoDialog = CreateWindowExW(WS_EX_DLGMODALFRAME | WS_EX_TOPMOST, L"PromGitHubRepoDialog",
                                   Locale_Translate(L"GitHubリポジトリ"), WS_POPUP | WS_DLGFRAME | WS_CAPTION | WS_SYSMENU,
                                   0, 0, 350, 130, owner, NULL, g_hInst, NULL);
    if (!g_repoDialog)
        return FALSE;
    RECT rc;
    GetWindowRect(g_repoDialog, &rc);
    if (owner)
    {
        RECT pr;
        GetWindowRect(owner, &pr);
        SetWindowPos(g_repoDialog, NULL, pr.left + (pr.right - pr.left - (rc.right - rc.left)) / 2,
                     pr.top + (pr.bottom - pr.top - (rc.bottom - rc.top)) / 2, 0, 0,
                     SWP_NOSIZE | SWP_NOZORDER);
    }
    if (owner)
        EnableWindow(owner, FALSE);
    ShowWindow(g_repoDialog, SW_SHOW);
    UpdateWindow(g_repoDialog);

    MSG msg;
    while (g_repoDialog && GetMessageW(&msg, NULL, 0, 0) > 0)
    {
        if (!IsDialogMessageW(g_repoDialog, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    if (owner)
    {
        EnableWindow(owner, TRUE);
        SetForegroundWindow(owner);
    }
    if (g_repoDialogResult)
    {
        GitHub_SetRepository(g_repoDialogValue);
        return TRUE;
    }
    return FALSE;
}

void GitHub_Refresh(void)
{
    EnsureInit();
    FetchNow(TRUE);
}

void GitHub_Status(wchar_t *out, int cch)
{
    EnsureInit();
    if (!out || cch < 1)
        return;
    if (g_fetching)
        wcscpy(out, Locale_Translate(L"取得中"));
    else if (g_statusError)
        wcsncpy(out, g_status, cch - 1);
    else if (g_data.valid)
    {
        wchar_t updated[32];
        wcsncpy(updated, g_data.updatedAt, 10);
        updated[10] = 0;
        _snwprintf(out, cch, L"%ls: %ls", Locale_Translate(L"最終更新"), updated);
    }
    else
        wcsncpy(out, g_status, cch - 1);
    out[cch - 1] = 0;
}

int GitHub_GetSize(void)
{
    EnsureInit();
    return g_size;
}

void GitHub_SetSize(int pct)
{
    EnsureInit();
    g_size = ClampI(pct, 70, 150);
    SaveIni();
    ResizeWindow();
    if (g_hwnd)
        Render();
}

int GitHub_GetOpacity(void)
{
    EnsureInit();
    return g_opa;
}

void GitHub_SetOpacity(int pct)
{
    EnsureInit();
    g_opa = ClampI(pct, 30, 100);
    SaveIni();
    if (g_hwnd)
        Render();
}

BOOL GitHub_Movable(void)
{
    EnsureInit();
    return g_movable;
}

void GitHub_SetMovable(BOOL on)
{
    EnsureInit();
    g_movable = on != 0;
    SaveIni();
}

void GitHub_ResetPosition(void)
{
    EnsureInit();
    g_x = g_y = POS_AUTO;
    SaveIni();
    if (g_hwnd)
    {
        AutoPos();
        ClampToWork();
        SetWindowPos(g_hwnd, NULL, g_x, g_y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
}

int GitHub_GetZOrder(void)
{
    EnsureInit();
    return g_zOrder;
}

int GitHub_GetWidgetDesign(void)
{
    EnsureInit();
    return g_widgetDesign;
}

void GitHub_SetWidgetDesign(int design)
{
    EnsureInit();
    g_widgetDesign = ClampI(design, 0, GITHUB_WIDGET_DESIGN_COUNT - 1);
    SaveIni();
    if (g_hwnd)
        Render();
}

int GitHub_GetGraphDesign(void)
{
    EnsureInit();
    return g_graphDesign;
}

void GitHub_SetGraphDesign(int design)
{
    EnsureInit();
    g_graphDesign = ClampI(design, 0, GITHUB_GRAPH_DESIGN_COUNT - 1);
    SaveIni();
    if (g_hwnd)
        Render();
}

void GitHub_SetZOrder(int zOrder)
{
    EnsureInit();
    g_zOrder = zOrder ? 1 : 0;
    SaveIni();
    ZPlace();
}
