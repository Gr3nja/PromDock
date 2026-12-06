#ifndef PROMDOCK_UPDATER_H
#define PROMDOCK_UPDATER_H

#include <windows.h>

void Updater_CheckOnStartup(HWND owner);
BOOL Updater_CheckNow(HWND owner);
BOOL Updater_HandleMessage(HWND owner, UINT message, WPARAM wParam, LPARAM lParam);

#endif
