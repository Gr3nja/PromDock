/* widget_style.c - ウィジェット共通の見た目 (角丸の統一)。設定は settings.ini の [Style] に保存 */
#define _CRT_SECURE_NO_WARNINGS
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "widget_style.h"

#define DEF_CORNER 14

static BOOL g_loaded;
static BOOL g_unify;
static int g_corner = DEF_CORNER;
static wchar_t g_ini[MAX_PATH];

static int ClampCorner(int v) { return v < 0 ? 0 : (v > WIDGET_CORNER_MAX ? WIDGET_CORNER_MAX : v); }

static void EnsureLoaded(void)
{
    if (g_loaded)
        return;
    g_loaded = TRUE;
    GetModuleFileNameW(NULL, g_ini, MAX_PATH);
    wchar_t *slash = wcsrchr(g_ini, L'\\');
    if (slash)
        wcscpy(slash + 1, L"settings.ini");
    else
        wcscpy(g_ini, L"settings.ini");
    g_unify = GetPrivateProfileIntW(L"Style", L"unifyCorner", 0, g_ini) != 0;
    g_corner = ClampCorner((int)GetPrivateProfileIntW(L"Style", L"cornerRadius", DEF_CORNER, g_ini));
}

static void Save(void)
{
    wchar_t b[16];
    _snwprintf(b, 16, L"%d", g_unify ? 1 : 0);
    WritePrivateProfileStringW(L"Style", L"unifyCorner", b, g_ini);
    _snwprintf(b, 16, L"%d", g_corner);
    WritePrivateProfileStringW(L"Style", L"cornerRadius", b, g_ini);
}

BOOL WidgetStyle_GetUnify(void)
{
    EnsureLoaded();
    return g_unify;
}

void WidgetStyle_SetUnify(BOOL on)
{
    EnsureLoaded();
    on = on ? TRUE : FALSE;
    if (on == g_unify)
        return;
    g_unify = on;
    Save();
}

int WidgetStyle_GetCorner(void)
{
    EnsureLoaded();
    return g_corner;
}

void WidgetStyle_SetCorner(int px)
{
    EnsureLoaded();
    px = ClampCorner(px);
    if (px == g_corner)
        return;
    g_corner = px;
    Save();
}

BOOL WidgetStyle_Applies(float defPx)
{
    EnsureLoaded();
    return g_unify && defPx > 0.0f;
}