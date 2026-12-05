#ifndef PROMDOCK_WIDGET_ZORDER_H
#define PROMDOCK_WIDGET_ZORDER_H

#include <windows.h>

BOOL Settings_WidgetZOrderIsCurrent(HWND hwnd, BOOL atDesktopLevel, int zOrder);
void Settings_ApplyWidgetZOrder(HWND hwnd, HWND backmostAfter, int zOrder);

#endif
