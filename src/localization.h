#ifndef PROMDOCK_LOCALIZATION_H
#define PROMDOCK_LOCALIZATION_H

#include <windows.h>
#include <commdlg.h>
#include <stddef.h>

enum
{
    LOCALE_SYSTEM = 0,
    LOCALE_JAPANESE = 1,
    LOCALE_ENGLISH = 2
};

void Locale_SetMode(int mode);
int Locale_GetMode(void);
BOOL Locale_IsEnglish(void);
const wchar_t *Locale_Translate(const wchar_t *text);

int Locale_DrawTextW(HDC dc, const wchar_t *text, int count, const RECT *rect, UINT format);
BOOL Locale_TextOutW(HDC dc, int x, int y, const wchar_t *text, int count);
BOOL Locale_ExtTextOutW(HDC dc, int x, int y, UINT options, const RECT *rect, const wchar_t *text, UINT count,
                        const INT *spacing);
HWND Locale_CreateWindowExW(DWORD exStyle, const wchar_t *className, const wchar_t *windowName, DWORD style, int x,
                            int y, int width, int height, HWND parent, HMENU menu, HINSTANCE instance, LPVOID param);
int Locale_MessageBoxW(HWND owner, const wchar_t *text, const wchar_t *caption, UINT type);
BOOL Locale_SetWindowTextW(HWND window, const wchar_t *text);
BOOL Locale_AppendMenuW(HMENU menu, UINT flags, UINT_PTR id, const wchar_t *text);
BOOL Locale_GetOpenFileNameW(OPENFILENAMEW *ofn);
int Locale_Snwprintf(wchar_t *buffer, size_t count, const wchar_t *format, ...);

#ifndef PROMDOCK_LOCALIZATION_IMPLEMENTATION
#define DrawTextW(dc, text, count, rect, format) Locale_DrawTextW((dc), (text), (count), (rect), (format))
#define TextOutW(dc, x, y, text, count) Locale_TextOutW((dc), (x), (y), (text), (count))
#define ExtTextOutW(dc, x, y, options, rect, text, count, spacing) \
    Locale_ExtTextOutW((dc), (x), (y), (options), (rect), (text), (count), (spacing))
#define CreateWindowExW(exStyle, className, windowName, style, x, y, width, height, parent, menu, instance, param) \
    Locale_CreateWindowExW((exStyle), (className), (windowName), (style), (x), (y), (width), (height), (parent),   \
                           (menu), (instance), (param))
#define MessageBoxW(owner, text, caption, type) Locale_MessageBoxW((owner), (text), (caption), (type))
#define SetWindowTextW(window, text) Locale_SetWindowTextW((window), (text))
#define AppendMenuW(menu, flags, id, text) Locale_AppendMenuW((menu), (flags), (id), (text))
#define GetOpenFileNameW(ofn) Locale_GetOpenFileNameW((ofn))
#define _snwprintf(...) Locale_Snwprintf(__VA_ARGS__)
#endif

#endif
