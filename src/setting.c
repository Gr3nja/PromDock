#define _CRT_SECURE_NO_WARNINGS
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <imm.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "localization.h"
#include "widget_fps.h"
#include "updater.h"
#include "version.h"
#include "widget_zorder.h"
#include "widget_style.h"

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "imm32.lib")
#endif

#define IDB_DISCORD_MARK 101

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif

void Dock_SetEnabled(BOOL on);
void Dock_Quit(void);
void Dock_SaveSettings(void);
int Dock_GetEdge(void);
int Dock_MonitorCount(void);
BOOL Dock_MonitorLabel(int i, wchar_t *out, int cch);
int Dock_GetMonitor(void);
void Dock_SetMonitor(int idx);
void Dock_SetEdge(int e);
void Dock_ResetPosition(void);
BOOL Dock_GetAutoHide(void);
void Dock_SetAutoHide(BOOL on);
int Dock_GetHideMs(void);
void Dock_SetHideMs(int ms);
int Dock_GetIconSize(void);
void Dock_SetIconSize(int px);
int Dock_GetZoom(void);
void Dock_SetZoom(int pct);
int Dock_GetOpacity(void);
void Dock_SetOpacity(int pct);
int Dock_GetStyle(void);
void Dock_SetStyle(int s);
int Dock_StyleCount(void);
const wchar_t *Dock_StyleName(int i);
int Dock_Count(void);
int Dock_GetEdit(void);
void Dock_SetEdit(int i);
BOOL Dock_Add(void);
BOOL Dock_RemoveAt(int i);
int Dock_GetZOrder(void);
void Dock_SetZOrder(int z);
int Dock_GetType(void);
void Dock_SetType(int t);
int Dock_TypeCount(void);
const wchar_t *Dock_TypeName(int i);
BOOL Notice_Enabled(void);
void Notice_SetEnabled(BOOL on);

void Launcher_SetEnabled(BOOL on);
void Launcher_SetStyle(int style, int edge);
void Launcher_SetDesign(int d);
int Launcher_DesignCount(void);
const wchar_t *Launcher_DesignName(int i);
const wchar_t *Launcher_DesignDesc(int i);
void Launcher_Toggle(void);
int Launcher_GetHotkey(void);
BOOL Launcher_SetHotkey(int vk);
int Launcher_GetCols(void);
int Launcher_GetRows(void);
void Launcher_SetGrid(int cols, int rows);

int SearchBar_BrowserCount(void);
void SearchBar_BrowserLabel(int i, wchar_t *out, int cch);
int SearchBar_EngineCount(void);
const wchar_t *SearchBar_EngineName(int i);
int SearchBar_Count(void);
void SearchBar_Describe(int i, wchar_t *out, int cch);
BOOL SearchBar_Add(int browser, int engine);
void SearchBar_Remove(int index);
BOOL SearchBar_MoveMode(void);
void SearchBar_SetMoveMode(BOOL on);
int SearchBar_DesignCount(void);
const wchar_t *SearchBar_DesignName(int i);
int SearchBar_GetDesign(void);
void SearchBar_SetDesign(int d);

int PhotoFrame_Count(void);
int PhotoFrame_Limit(void);
void PhotoFrame_Name(int i, wchar_t *out, int cch);
void PhotoFrame_Info(int i, wchar_t *out, int cch);
BOOL PhotoFrame_Add(const wchar_t *path, int size);
void PhotoFrame_Remove(int index);
int PhotoFrame_GetSize(int i);
void PhotoFrame_SetSize(int i, int size);
BOOL PhotoFrame_Movable(void);
void PhotoFrame_SetMovable(BOOL on);
BOOL PhotoFrame_PickFile(HWND owner, wchar_t *out, int cch);

BOOL Clock_Enabled(void);
void Clock_SetEnabled(BOOL on);
int Clock_GetStyle(void);
void Clock_SetStyle(int style);
int Clock_GetVariant(void);
void Clock_SetVariant(int v);
int Clock_VariantCount(int style);
const wchar_t *Clock_VariantName(int style, int i);
BOOL Clock_SetSharedTheme(int theme);
BOOL Clock_Get24h(void);
void Clock_Set24h(BOOL on);
BOOL Clock_GetSeconds(void);
void Clock_SetSeconds(BOOL on);
BOOL Clock_GetDate(void);
void Clock_SetDate(BOOL on);
int Clock_GetSize(void);
void Clock_SetSize(int pct);
int Clock_GetOpacity(void);
void Clock_SetOpacity(int pct);
BOOL Clock_Movable(void);
void Clock_SetMovable(BOOL on);
void Clock_ResetPosition(void);

BOOL SysMon_Enabled(void);
void SysMon_SetEnabled(BOOL on);
int SysMon_GetVariant(void);
void SysMon_SetVariant(int v);
int SysMon_VariantCount(void);
const wchar_t *SysMon_VariantName(int i);
BOOL SysMon_GetItem(int i);
void SysMon_SetItem(int i, BOOL on);
int SysMon_GetInterval(void);
void SysMon_SetInterval(int i);
int SysMon_GetSize(void);
void SysMon_SetSize(int pct);
int SysMon_GetOpacity(void);
void SysMon_SetOpacity(int pct);
BOOL SysMon_Movable(void);
void SysMon_SetMovable(BOOL on);
void SysMon_ResetPosition(void);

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

BOOL Viewfolder_Enabled(void);
void Viewfolder_SetEnabled(BOOL on);
int Viewfolder_Count(void);
void Viewfolder_Name(int i, wchar_t *out, int cch);
void Viewfolder_Detail(int i, wchar_t *out, int cch);
BOOL Viewfolder_Remove(int i, HWND owner);
BOOL Viewfolder_GetPinned(int index);
void Viewfolder_SetPinned(int index, BOOL pinned);
BOOL Viewfolder_RenameFromSettings(int index, HWND owner);
BOOL Viewfolder_AddFromSettings(HWND owner, BOOL folder);
int Viewfolder_GetOpacity(void);
void Viewfolder_SetOpacity(int pct);
int Viewfolder_GetDesign(void);
void Viewfolder_SetDesign(int d);
int Viewfolder_DesignCount(void);
const wchar_t *Viewfolder_DesignName(int i);

BOOL Weather_Enabled(void);
void Weather_SetEnabled(BOOL on);
int Weather_GetVariant(void);
void Weather_SetVariant(int v);
int Weather_VariantCount(void);
const wchar_t *Weather_VariantName(int i);
int Weather_CityCount(void);
const wchar_t *Weather_CityName(int i);
int Weather_GetCity(void);
void Weather_SetCity(int i);
void Weather_LocLabel(wchar_t *out, int cch);
void Weather_GetLatLon(double *lat, double *lon);
BOOL Weather_PickCoords(HWND owner);
int Weather_GetUnit(void);
void Weather_SetUnit(int unit);
int Weather_GetSize(void);
void Weather_SetSize(int pct);
int Weather_GetOpacity(void);
void Weather_SetOpacity(int pct);
BOOL Weather_Movable(void);
void Weather_SetMovable(BOOL on);
void Weather_ResetPosition(void);
void Weather_Refresh(void);
void Weather_Status(wchar_t *out, int cch);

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

BOOL Stock_Enabled(void);
void Stock_SetEnabled(BOOL on);
int Stock_VariantCount(void);
const wchar_t *Stock_VariantName(int i);
int Stock_GetVariant(void);
void Stock_SetVariant(int v);
int Stock_ThemeCount(void);
const wchar_t *Stock_ThemeName(int i);
int Stock_GetTheme(void);
void Stock_SetTheme(int t);
int Stock_SymCount(void);
const wchar_t *Stock_SymName(int i);
const wchar_t *Stock_SymFullName(int i);
BOOL Stock_SymSelected(int i);
void Stock_SetSymSelected(int i, BOOL on);
int Stock_GetMain(void);
void Stock_SetMain(int i);
int Stock_GetUpDown(void);
void Stock_SetUpDown(int ud);
int Stock_GetSize(void);
void Stock_SetSize(int pct);
int Stock_GetOpacity(void);
void Stock_SetOpacity(int pct);
BOOL Stock_Movable(void);
void Stock_SetMovable(BOOL on);
void Stock_ResetPosition(void);
int Stock_RangeCount(void);
const wchar_t *Stock_RangeName(int i);
int Stock_GetRange(void);
void Stock_SetRange(int r);
BOOL Stock_SymIsCustom(int i);
BOOL Stock_RemoveSym(int i);
int Stock_SearchAdd(HWND owner);
int Stock_WidgetCount(void);
int Stock_GetSelected(void);
void Stock_SetSelected(int i);
int Stock_AddWidget(void);
BOOL Stock_RemoveWidget(void);
BOOL Stock_WidgetOn(void);
void Stock_SetWidgetOn(BOOL on);
void Stock_Refresh(void);
void Stock_Status(wchar_t *out, int cch);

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

BOOL GitHub_Enabled(void);
void GitHub_SetEnabled(BOOL on);
void GitHub_RepositoryLabel(wchar_t *out, int cch);
BOOL GitHub_PickRepository(HWND owner);
void GitHub_Refresh(void);
void GitHub_Status(wchar_t *out, int cch);
int GitHub_GetSize(void);
void GitHub_SetSize(int pct);
int GitHub_GetOpacity(void);
void GitHub_SetOpacity(int pct);
BOOL GitHub_Movable(void);
void GitHub_SetMovable(BOOL on);
void GitHub_ResetPosition(void);
int GitHub_GetZOrder(void);
void GitHub_SetZOrder(int zOrder);
int GitHub_GetWidgetDesign(void);
void GitHub_SetWidgetDesign(int design);
int GitHub_GetGraphDesign(void);
void GitHub_SetGraphDesign(int design);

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

int PhotoFrame_GetZOrder(int index);
void PhotoFrame_SetZOrder(int index, int zOrder);
int SearchBar_GetZOrder(int index);
void SearchBar_SetZOrder(int index, int zOrder);
int Clock_GetZOrder(void);
void Clock_SetZOrder(int zOrder);
int Weather_GetZOrder(void);
void Weather_SetZOrder(int zOrder);
int SysMon_GetZOrder(void);
void SysMon_SetZOrder(int zOrder);
int Memo_GetZOrder(void);
void Memo_SetZOrder(int zOrder);
int Viewfolder_GetZOrder(int index);
void Viewfolder_SetZOrder(int index, int zOrder);
int Currency_GetZOrder(int index);
void Currency_SetZOrder(int index, int zOrder);
int Stock_GetZOrder(int index);
void Stock_SetZOrder(int index, int zOrder);
int News_GetZOrder(void);
void News_SetZOrder(int zOrder);
int Calendar_GetZOrder(void);
void Calendar_SetZOrder(int zOrder);

void Wallpaper_Init(HINSTANCE hInst);
void Wallpaper_Shutdown(void);
BOOL Wallpaper_Enabled(void);
void Wallpaper_SetEnabled(BOOL on);
int Wallpaper_GetKind(void);
void Wallpaper_SetKind(int k);
int Wallpaper_KindCount(void);
const wchar_t *Wallpaper_KindName(int i);
BOOL Wallpaper_KindIsFile(int i);
BOOL Wallpaper_KindIsVideo(int i);
BOOL Wallpaper_HasVideo(void);
void Wallpaper_VideoLabel(wchar_t *out, int cch);
BOOL Wallpaper_PickVideo(HWND owner);
BOOL Wallpaper_HasFile(void);
int Wallpaper_GetFps(void);
void Wallpaper_SetFps(int i);
int Wallpaper_GetSpeed(void);
void Wallpaper_SetSpeed(int i);
void Wallpaper_FileLabel(wchar_t *out, int cch);
BOOL Wallpaper_PickFile(HWND owner);

BOOL Settings_Init(HINSTANCE hInst);
void Settings_Open(void);
void Settings_OpenPage(int page);
BOOL Settings_DockEnabled(void);
BOOL Settings_LauncherEnabled(void);
int Settings_LauncherStyle(void);
int Settings_LauncherEdge(void);
int Settings_LauncherDesign(void);
BOOL Settings_PreTranslate(MSG *m);
void Settings_Shutdown(void);
void Settings_RefreshSearchBar(void);
void Settings_RefreshPhotoFrame(void);
void Settings_RefreshClock(void);
void Settings_RefreshWeather(void);
void Settings_RefreshSysMon(void);
void Settings_RefreshMemo(void);
void Settings_RefreshViewfolder(void);
void Settings_RefreshCurrency(void);
void Settings_RefreshStock(void);
void Settings_RefreshNews(void);
void Settings_RefreshCalendar(void);
static void Notice(const wchar_t *s, BOOL warn);
void Dock_SetAnimationFps(int fps);
void Launcher_SetAnimationFps(int fps);
void PhotoFrame_SetAnimationFps(int fps);
void Clock_SetAnimationFps(int fps);
void Memo_SetAnimationFps(int fps);
void Viewfolder_SetAnimationFps(int fps);

/* 角丸の統一を各ウィジェットへ反映する (各ウィジェット側で再描画する) */
void SearchBar_RefreshStyle(void);
void Clock_RefreshStyle(void);
void Weather_RefreshStyle(void);
void Currency_RefreshStyle(void);
void News_RefreshStyle(void);
void Calendar_RefreshStyle(void);

#define WM_TRAY (WM_APP + 10)
#define WM_SHOWSETTINGS (WM_APP + 11)

#define TIMER_ANIM 1
#define TIMER_NOTICE 2
#define TIMER_FLASH 3
#define SB_LIMIT 8

/* 設定ウィンドウのクライアント領域サイズ(論理px)。ウィンドウのリサイズで変化する。 */
#define WIN_W_DEF 880
#define WIN_H_DEF 640
#define WIN_W_MIN 680
#define WIN_H_MIN 480
static int g_winW = WIN_W_DEF, g_winH = WIN_H_DEF;
#define WIN_W g_winW
#define WIN_H g_winH
#define SIDE_W 224
#define HEAD_H 104
#define FOOT_H 68
#define CX (SIDE_W + 36)
#define CW (WIN_W - SIDE_W - 72)
#define RH 64

#define NAV_TOP 116
#define SQ_TOP 72
#define NAV_PITCH 42
#define NAV_H 38
#define NAV_VIEW_H (WIN_H - NAV_TOP - 8)
#define NAV_TOP_ITEMS 3 /* 先頭の3項目 (全般・操作方法・アプリ情報) の下に区切り線を引く */
#define NAV_SEP 14      /* 区切り線のぶんの追加の間隔 */
#define NAV_TOTAL (PAGE_COUNT * NAV_PITCH - (NAV_PITCH - NAV_H) + NAV_SEP)

enum
{
    W_NONE = 0,
    W_NAV,
    W_GOTO,
    W_TG_DOCK,
    W_TG_LN,
    W_TG_AUTOSTART,
    W_TG_AUTOHIDE,
    W_TG_NOTICE,
    W_TG_CORNER,
    W_SEG_THEME,
    W_SEG_ACCENT,
    W_SEG_LANGUAGE,
    W_SEG_COMMON_THEME,
    W_SEG_WIDGET_ZORDER,
    W_SEG_EDGE,
    W_SEG_DKMON,
    W_SEG_LNSTYLE,
    W_SEG_LNEDGE,
    W_SEG_DKSTYLE,
    W_SEG_DKTYPE,
    W_SEG_DKZ,
    W_SEG_DKSEL,
    W_SL_HIDEMS,
    W_SL_ICON,
    W_SL_ZOOM,
    W_SL_OPACITY,
    W_SL_PFSIZE,
    W_SL_CLSIZE,
    W_SL_CLOPA,
    W_SL_WSIZE,
    W_SL_WOPA,
    W_SL_SMSIZE,
    W_SL_SMOPA,
    W_SL_MEMOSIZE,
    W_SL_MEMOOPA,
    W_SL_VFOPA,
    W_SL_NWSIZE,
    W_SL_NWOPA,
    W_SL_CALSIZE,
    W_SL_CALOPA,
    W_SL_GHSIZE,
    W_SL_GHOPA,
    W_SL_FPS_DOCK,
    W_SL_FPS_LAUNCHER,
    W_SL_FPS_SEARCH,
    W_SL_FPS_PHOTO,
    W_SL_FPS_CLOCK,
    W_SL_FPS_WEATHER,
    W_SL_FPS_WALLPAPER,
    W_SL_FPS_SYSMON,
    W_SL_FPS_MEMO,
    W_SL_FPS_VIEW,
    W_SL_FPS_CURRENCY,
    W_SL_FPS_NEWS,
    W_SL_FPS_CALENDAR,
    W_SL_FPS_STOCK,
    W_SL_STSIZE,
    W_SL_STOPA,
    W_SL_CCSIZE,
    W_SL_CCOPA,
    W_SL_CORNER,
    W_STP_COLS,
    W_STP_ROWS,
    W_DD_HOTKEY,
    W_DD_BROWSER,
    W_DD_ENGINE,
    W_DD_LNDESIGN,
    W_DD_SBDESIGN,
    W_BTN_RESETPOS,
    W_BTN_DKADD,
    W_BTN_DKDEL,
    W_BTN_OPENDIR,
    W_BTN_UPDATE_NOW,
    W_BTN_QUIT,
    W_BTN_ADD,
    W_BTN_MOVE,
    W_BTN_DEL,
    W_TG_PFMOVE,
    W_STP_PFSIZE,
    W_BTN_PFADD,
    W_BTN_PFDEL,
    W_SEG_CLSTYLE,
    W_SEG_CLVAR,
    W_TG_CLOCK,
    W_TG_CL24,
    W_TG_CLSEC,
    W_TG_CLDATE,
    W_TG_CLMOVE,
    W_BTN_CLRESET,
    W_TG_WEATHER,
    W_SEG_WVAR,
    W_SEG_WUNIT,
    W_DD_WCITY,
    W_DD_WVAR,
    W_BTN_WCOORD,
    W_BTN_WREFRESH,
    W_TG_WMOVE,
    W_BTN_WRESET,
    W_TG_WALL,
    W_DD_WALLKIND,
    W_BTN_WALLFILE,
    W_BTN_WALLVIDEO,
    W_SEG_WALLSPD,
    W_SEG_FPS_MODE_DOCK,
    W_SEG_FPS_MODE_LAUNCHER,
    W_SEG_FPS_MODE_SEARCH,
    W_SEG_FPS_MODE_PHOTO,
    W_SEG_FPS_MODE_CLOCK,
    W_SEG_FPS_MODE_WEATHER,
    W_SEG_FPS_MODE_WALLPAPER,
    W_SEG_FPS_MODE_SYSMON,
    W_SEG_FPS_MODE_MEMO,
    W_SEG_FPS_MODE_VIEW,
    W_SEG_FPS_MODE_CURRENCY,
    W_SEG_FPS_MODE_NEWS,
    W_SEG_FPS_MODE_CALENDAR,
    W_SEG_FPS_MODE_STOCK,
    W_TG_SMON,
    W_DD_SMVAR,
    W_DD_CLVAR,
    W_SEG_SMINT,
    W_TG_SMCPU,
    W_TG_SMMEM,
    W_TG_SMDISK,
    W_TG_SMNET,
    W_TG_SMMOVE,
    W_BTN_SMRESET,
    W_TG_MEMO,
    W_SEG_MEMODES,
    W_SEG_MEMOCOL,
    W_BTN_MEMOEDIT,
    W_TG_MEMOMOVE,
    W_BTN_MEMORESET,
    W_TG_VF,
    W_BTN_VFNEW,
    W_BTN_VFNEWFOLDER,
    W_SEG_VFDES,
    W_BTN_VFDEL,
    W_BTN_VFREN,
    W_TG_VFPIN,
    W_TG_CC,
    W_TG_CCOIN,
    W_DD_CCVAR,
    W_DD_CCMAIN,
    W_SEG_CCTHEME,
    W_SEG_CCVS,
    W_SEG_CCUD,
    W_BTN_CCREFRESH,
    W_TG_CCMOVE,
    W_BTN_CCRESET,
    W_SEG_CCRANGE,
    W_BTN_CCSEARCH,
    W_BTN_CCDEL,
    W_SEG_CCWSEL,
    W_TG_CCWON,
    W_BTN_CCWADD,
    W_BTN_CCWDEL,
    W_TG_ST,
    W_TG_STSYM,
    W_DD_STVAR,
    W_DD_STMAIN,
    W_SEG_STTHEME,
    W_SEG_STUD,
    W_BTN_STREFRESH,
    W_TG_STMOVE,
    W_BTN_STRESET,
    W_SEG_STRANGE,
    W_BTN_STSEARCH,
    W_BTN_STDEL,
    W_SEG_STWSEL,
    W_TG_STWON,
    W_BTN_STWADD,
    W_BTN_STWDEL,
    W_TG_NEWS,
    W_DD_NWSRC,
    W_SEG_NWCNT,
    W_DD_NWCARD,
    W_TG_NWTHUMB,
    W_DD_NWSHAPE,
    W_BTN_NWREFRESH,
    W_TG_NWMOVE,
    W_BTN_NWRESET,
    W_TG_GITHUB,
    W_BTN_GHREPO,
    W_BTN_GHREFRESH,
    W_TG_GHMOVE,
    W_BTN_GHRESET,
    W_SEG_GHSTYLE,
    W_SEG_GHGRAPHSTYLE,
    W_TG_CAL,
    W_DD_CALVAR,
    W_SEG_CALWS,
    W_TG_CALHOL,
    W_TG_CALMOVE,
    W_BTN_CALRESET,
    W_BTN_CALCLEAR,
    W_BTN_OK,
    W_BTN_EXIT,
    W_NAVSCROLL,
    W_SQFIELD,
    W_SQCLEAR,
    W_SQRES,
    W_BTN_ABOUT_DISCORD,
    W_BTN_ABOUT_LICENSE,
    W_BTN_ABOUT_UPDATE,
    W_COUNT
};

#define W_SEG_INSTANCE_ZORDER_BASE 1000
#define W_SEG_INSTANCE_ZORDER_COUNT 16
#define W_SEG_INSTANCE_ZORDER_GROUPS 3

enum
{
    WIDGET_ZORDER_SEARCH = 0,
    WIDGET_ZORDER_PHOTO,
    WIDGET_ZORDER_VIEW
};

static int WidgetZOrderControlId(int group, int index)
{
    return W_SEG_INSTANCE_ZORDER_BASE + group * W_SEG_INSTANCE_ZORDER_COUNT + index;
}

static void Section(const wchar_t *title);
static void CardBegin(int height);
static void CardEnd(void);
static void RowText(int row, int rowHeight, const wchar_t *title, const wchar_t *description, int reserve, BOOL enabled);
static int RowTop(int row, int rowHeight);
static int RightX(int width);
static void Slider(int id, int x, int y, int width, int value, const wchar_t *label, BOOL enabled);
static void Segmented(int id, int x, int y, int width, const wchar_t *const *labels, int count, int selected, BOOL enabled);

static const int kWidgetFpsSliderIds[WIDGET_FPS_COUNT] = {
    W_SL_FPS_DOCK, W_SL_FPS_LAUNCHER, W_SL_FPS_SEARCH, W_SL_FPS_PHOTO, W_SL_FPS_CLOCK,
    W_SL_FPS_WEATHER, W_SL_FPS_WALLPAPER, W_SL_FPS_SYSMON, W_SL_FPS_MEMO, W_SL_FPS_VIEW,
    W_SL_FPS_CURRENCY, W_SL_FPS_NEWS, W_SL_FPS_CALENDAR, W_SL_FPS_STOCK};
static const int kWidgetFpsModeIds[WIDGET_FPS_COUNT] = {
    W_SEG_FPS_MODE_DOCK, W_SEG_FPS_MODE_LAUNCHER, W_SEG_FPS_MODE_SEARCH, W_SEG_FPS_MODE_PHOTO,
    W_SEG_FPS_MODE_CLOCK, W_SEG_FPS_MODE_WEATHER, W_SEG_FPS_MODE_WALLPAPER, W_SEG_FPS_MODE_SYSMON,
    W_SEG_FPS_MODE_MEMO, W_SEG_FPS_MODE_VIEW, W_SEG_FPS_MODE_CURRENCY, W_SEG_FPS_MODE_NEWS,
    W_SEG_FPS_MODE_CALENDAR, W_SEG_FPS_MODE_STOCK};

static void WidgetFpsModeControl(WidgetFpsType type, int row, BOOL enabled)
{
    static const wchar_t *const modes[] = {L"上限", L"固定"};
    RowText(row, RH, L"FPSモード", L"上限または固定の描画モードを選びます", 220, enabled);
    Segmented(kWidgetFpsModeIds[type], RightX(180), RowTop(row, RH) + (RH - 34) / 2, 180,
              modes, 2, Settings_GetWidgetFpsMode(type), enabled);
}

static void WidgetFpsControl(WidgetFpsType type, BOOL enabled)
{
    wchar_t value[24];
    _snwprintf(value, 24, L"%d FPS", Settings_GetWidgetFps(type));
    value[23] = 0;
    Section(L"描画性能");
    CardBegin(RH * 2);
    WidgetFpsModeControl(type, 0, enabled);
    RowText(1, RH, L"フレームレート (fps)", L"同じ種類の全ウィジェットに適用。データ取得間隔は変わりません", 290, enabled);
    Slider(kWidgetFpsSliderIds[type], RightX(280), RowTop(1, RH) + (RH - 32) / 2, 280,
           Settings_GetWidgetFps(type), value, enabled);
    CardEnd();
}

enum
{
    PAGE_GENERAL = 0,
    PAGE_DOCK,
    PAGE_LAUNCHER,
    PAGE_SEARCH,
    PAGE_PHOTO,
    PAGE_CLOCK,
    PAGE_WEATHER,
    PAGE_WALLPAPER,
    PAGE_SYSMON,
    PAGE_MEMO,
    PAGE_VIEW,
    PAGE_CURRENCY,
    PAGE_GITHUB,
    PAGE_NEWS,
    PAGE_CALENDAR,
    PAGE_STOCK,
    PAGE_HOWTO,
    PAGE_ABOUT,
    PAGE_COUNT
};

/* 左のメニューの並び順。 ページ番号 (外部から開くときの番号) は変えず、表示の順番だけ入れ替える */
static const int kNavOrder[PAGE_COUNT] = {PAGE_GENERAL, PAGE_HOWTO, PAGE_ABOUT, PAGE_DOCK, PAGE_LAUNCHER,
                                          PAGE_SEARCH, PAGE_PHOTO, PAGE_CLOCK, PAGE_WEATHER, PAGE_WALLPAPER,
                                          PAGE_SYSMON, PAGE_MEMO, PAGE_VIEW, PAGE_CURRENCY, PAGE_GITHUB,
                                          PAGE_NEWS, PAGE_CALENDAR, PAGE_STOCK};

static int NavPos(int page)
{
    for (int i = 0; i < PAGE_COUNT; i++)
        if (kNavOrder[i] == page)
            return i;
    return 0;
}

/* 表示位置 pos (0 から数えた順番) の上端。 先頭の3項目の下には区切り線のぶんの間隔が入る */
static float NavYf(float pos)
{
    float sep = pos - (float)(NAV_TOP_ITEMS - 1);
    return pos * NAV_PITCH + NAV_SEP * (sep < 0 ? 0.0f : (sep > 1 ? 1.0f : sep));
}
static int NavY(int pos) { return (int)(NavYf((float)pos) + 0.5f); }

typedef struct
{
    uint32_t bg, side, card, border, text, sub, accent, field, fieldHover, track, sep, danger, knob;
} Pal;

static const Pal PAL_LIGHT = {0xF3F4F7, 0xE9ECF1, 0xFFFFFF, 0xDFE3EA, 0x1B1D22, 0x6A707C, 0x82AF3C,
                              0xF0F2F6, 0xE4E8EF, 0xCDD3DE, 0xECEEF3, 0xD13438, 0xFFFFFF};
static const Pal PAL_DARK = {0x1C1D21, 0x16171A, 0x27282D, 0x373940, 0xF2F3F5, 0x9CA1AD, 0x82AF3C,
                             0x33353C, 0x3E414A, 0x4A4E59, 0x31333A, 0xFF7B7B, 0xFFFFFF};
static const Pal PAL_BLUE_LIGHT = {0xF3F4F7, 0xE9ECF1, 0xFFFFFF, 0xDFE3EA, 0x1B1D22, 0x6A707C, 0x3B6CF0,
                                   0xF0F2F6, 0xE4E8EF, 0xCDD3DE, 0xECEEF3, 0xD13438, 0xFFFFFF};
static const Pal PAL_BLUE_DARK = {0x1C1D21, 0x16171A, 0x27282D, 0x373940, 0xF2F3F5, 0x9CA1AD, 0x5B8CFF,
                                  0x33353C, 0x3E414A, 0x4A4E59, 0x31333A, 0xFF7B7B, 0xFFFFFF};
static const Pal PAL_GREEN_LIGHT = {0xF3F4F7, 0xE9ECF1, 0xFFFFFF, 0xDFE3EA, 0x1B1D22, 0x6A707C, 0x82AF3C,
                                    0xF0F2F6, 0xE4E8EF, 0xCDD3DE, 0xECEEF3, 0xD13438, 0xFFFFFF};
static const Pal PAL_GREEN_DARK = {0x1C1D21, 0x16171A, 0x27282D, 0x373940, 0xF2F3F5, 0x9CA1AD, 0x82AF3C,
                                   0x33353C, 0x3E414A, 0x4A4E59, 0x31333A, 0xFF7B7B, 0xFFFFFF};

/* dock のオーロラ (紫 → ピンク) に合わせた配色 */
static const Pal PAL_AURORA = {0x5A468F, 0x40387E, 0x6A549C, 0xB9ACE0, 0xFFFFFF, 0xEDE8FF, 0xB455E6,
                               0x45317E, 0x574096, 0x6A55A6, 0x56449A, 0xFF9DAE, 0xFFFFFF};
#define AURORA_DEEP 0x0A142D /* ウィジェットの後ろの壁紙に近い紺 */
/* 透けるのは「何も描いていない地」だけ。文字・カード・ボタン・枠線・フッターは不透明のまま。
   値は不透明度 (0-255) で、小さいほど透ける */
#define AURORA_BACK_ALPHA 210 /* 本文側の地 */
#define AURORA_SIDE_ALPHA 232 /* 左メニューの地 */
#define AURORA_VIOLET 0x6E5AFF
#define AURORA_PINK 0xFF6EB4

typedef struct
{
    RECT r;
    int id, arg;
    BOOL en;
    BOOL content;
    int x0, x1;
} Hit;

static HINSTANCE g_hInst;
static HWND g_host, g_set;
static HFONT g_fBody, g_fSmall, g_fSec, g_fHead, g_fApp, g_fBtn;
static HICON g_icon;
static HICON g_iconSm;
static HBITMAP g_discordMark;
static HANDLE g_mutex;
static UINT g_msgTaskbar;
static BOOL g_dockOn = TRUE, g_lnOn = TRUE, g_first, g_accepted, g_trayAdded;
static int g_lnDesign = 0;
static int g_lnStyle = 0, g_lnEdge = 0;
static int g_theme = 0;
#define THEME_AURORA 3
#define THEME_AURORA_SAVED 5 /* ini の 3, 4 は旧形式で使用済み */
static int g_accent = 1;
static int g_commonTheme = -1;
#define COMMON_THEME_DEFAULT 3
#define COMMON_THEME_DEFAULT_VALUE 4
#define COMMON_THEME_NONE_VALUE 3
static BOOL g_autoStart;
static float g_dpi = 1.0f;
static wchar_t g_ini[MAX_PATH];
static const wchar_t *const kWidgetFpsKeys[WIDGET_FPS_COUNT] = {
    L"dock", L"launcher", L"search", L"photo", L"clock", L"weather", L"wallpaper",
    L"sysmon", L"memo", L"view", L"currency", L"news", L"calendar", L"stock"};
static const int kWidgetFpsDefaults[WIDGET_FPS_COUNT] = {
    60, 60, 60, 60, 5, 60, 30, 60, 30, 60, 60, 60, 60, 60};

static int NormalizeWidgetFps(int fps)
{
    if (fps < 5)
        fps = 5;
    if (fps > 120)
        fps = 120;
    return 5 + ((fps - 5 + 2) / 5) * 5;
}

int Settings_GetWidgetFps(WidgetFpsType type)
{
    if (type < 0 || type >= WIDGET_FPS_COUNT)
        return 60;
    if (type == WIDGET_FPS_WALLPAPER &&
        GetPrivateProfileIntW(L"WidgetFPS", kWidgetFpsKeys[type], 0, g_ini) == 0)
        return NormalizeWidgetFps(Wallpaper_GetFps());
    return NormalizeWidgetFps((int)GetPrivateProfileIntW(
        L"WidgetFPS", kWidgetFpsKeys[type], kWidgetFpsDefaults[type], g_ini));
}

int Settings_GetWidgetFpsMode(WidgetFpsType type)
{
    if (type < 0 || type >= WIDGET_FPS_COUNT)
        return 0;
    wchar_t key[32];
    _snwprintf(key, 32, L"%ls_mode", kWidgetFpsKeys[type]);
    key[31] = 0;
    return GetPrivateProfileIntW(L"WidgetFPS", key, 0, g_ini) != 0;
}

int Settings_GetWidgetFpsInterval(WidgetFpsType type, int minimumInterval)
{
    int fps = Settings_GetWidgetFps(type);
    int interval = (1000 + fps - 1) / fps;
    if (!Settings_GetWidgetFpsMode(type) && interval < minimumInterval)
        interval = minimumInterval;
    return interval;
}

static void Settings_SetWidgetFps(WidgetFpsType type, int fps)
{
    static const wchar_t *const values[] = {
        L"5", L"10", L"15", L"20", L"25", L"30", L"35", L"40", L"45", L"50", L"55", L"60",
        L"65", L"70", L"75", L"80", L"85", L"90", L"95", L"100", L"105", L"110", L"115", L"120"};
    if (type < 0 || type >= WIDGET_FPS_COUNT)
        return;
    fps = NormalizeWidgetFps(fps);
    WritePrivateProfileStringW(L"WidgetFPS", kWidgetFpsKeys[type], values[(fps - 5) / 5], g_ini);
    switch (type)
    {
    case WIDGET_FPS_DOCK:
        Dock_SetAnimationFps(fps);
        break;
    case WIDGET_FPS_LAUNCHER:
        Launcher_SetAnimationFps(fps);
        break;
    case WIDGET_FPS_PHOTO:
        PhotoFrame_SetAnimationFps(fps);
        break;
    case WIDGET_FPS_CLOCK:
        Clock_SetAnimationFps(fps);
        break;
    case WIDGET_FPS_WALLPAPER:
        Wallpaper_SetFps(fps);
        break;
    case WIDGET_FPS_MEMO:
        Memo_SetAnimationFps(fps);
        break;
    case WIDGET_FPS_VIEW:
        Viewfolder_SetAnimationFps(fps);
        break;
    default:
        break;
    }
}

static void Settings_SetWidgetFpsMode(WidgetFpsType type, int mode)
{
    if (type < 0 || type >= WIDGET_FPS_COUNT)
        return;
    wchar_t key[32];
    _snwprintf(key, 32, L"%ls_mode", kWidgetFpsKeys[type]);
    key[31] = 0;
    WritePrivateProfileStringW(L"WidgetFPS", key, mode ? L"1" : L"0", g_ini);
    Settings_SetWidgetFps(type, Settings_GetWidgetFps(type));
}

static const Pal *g_pal = &PAL_LIGHT;
static BOOL g_dark;

static HDC g_mem;
static HBITMAP g_dib, g_oldBmp;
static uint32_t *g_px;
static int g_pw, g_ph;
static uint32_t *g_bg; /* 地の色の控え。ここと同じ色のままの画素だけを透かす */
static size_t g_bgLen;
static RECT g_clip;
static int g_oy;
static int g_oyDev; /* g_oy (論理px) に足す、デバイスpx単位の端数。 スクロールを1デバイスpx刻みで滑らかに動かす */

static int g_page = PAGE_GENERAL;
static int g_navTop;
static int g_navSeen = -1;
static int g_navWheel;
static int g_scroll[PAGE_COUNT];
static int g_contentH;
static Hit g_hit[256];
static int g_nhit;
static int g_hoverId, g_hoverArg, g_pressId, g_pressArg, g_focusId, g_focusArg;
static BOOL g_kbd, g_tracking, g_dragSlider;
static int g_dragId;
static int g_sbBrowser, g_sbEngine;
static int g_pfNewSize = 400;
static wchar_t g_notice[160];
static DWORD g_noticeTick;
static BOOL g_noticeWarn;

#define NAV_ANIM (W_COUNT + 8 + 32)
#define SCROLL_ANIM (NAV_ANIM + PAGE_COUNT + 1)
#define NAV_SCR_ANIM (SCROLL_ANIM + PAGE_COUNT)
#define SQ_SCR_ANIM (NAV_SCR_ANIM + 1)
#define ANIM_N (SQ_SCR_ANIM + 1)
static float g_av[ANIM_N], g_at[ANIM_N];
static BOOL g_animRun;           /* アニメーション用のタイマーが動いている (毎フレーム張り直すとコマ数が半分になるため、動かし続ける) */
static LARGE_INTEGER g_animLast; /* 前回のコマの時刻 (経過時間でアニメーションを進める) */
static float g_wheelAcc;         /* ホイールの端数 (タッチパッドなどの細かい回転を取りこぼさない) */
static BOOL g_ainit[ANIM_N];

static int S(int v) { return (int)(v * g_dpi + 0.5f); }
static float F(int v) { return v * g_dpi; }
static float FY(int y) { return (y + g_oy) * g_dpi + (float)g_oyDev; }
static int DY(int y) { return (int)((y + g_oy) * g_dpi + 0.5f) + g_oyDev; }
static float Clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static int ClampInt(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

static float RRectCov(float x, float y, float L, float T, float R, float B, float rad)
{
    float cx = (L + R) * 0.5f, cy = (T + B) * 0.5f, hw = (R - L) * 0.5f, hh = (B - T) * 0.5f;
    if (rad > hw)
        rad = hw;
    if (rad > hh)
        rad = hh;
    float qx = fabsf(x - cx) - hw + rad, qy = fabsf(y - cy) - hh + rad;
    float ox = fmaxf(qx, 0), oy = fmaxf(qy, 0);
    float d = sqrtf(ox * ox + oy * oy) + fminf(fmaxf(qx, qy), 0) - rad;
    float c = 0.5f - d;
    return c < 0 ? 0 : (c > 1 ? 1 : c);
}

static HICON LoadAppIco(int px)
{
    return (HICON)LoadImageW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(1), IMAGE_ICON, px, px, LR_DEFAULTCOLOR);
}

static HICON MakeAppIcon(void)
{
    const int N = 32;
    BITMAPINFO bi;
    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = N;
    bi.bmiHeader.biHeight = -N;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void *bits = NULL;
    HDC dc = GetDC(NULL);
    HBITMAP color = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    ReleaseDC(NULL, dc);
    HBITMAP mask = CreateBitmap(N, N, 1, 1, NULL);
    if (!color || !mask || !bits)
    {
        if (color)
            DeleteObject(color);
        if (mask)
            DeleteObject(mask);
        return NULL;
    }
    uint32_t *px = (uint32_t *)bits;
    for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++)
        {
            float fx = x + 0.5f, fy = y + 0.5f;
            float a = RRectCov(fx, fy, 1, 1, 31, 31, 8);
            float t = fy / N;
            float r = 70 - 30 * t, g = 120 - 50 * t, b = 235 - 45 * t;
            float w = 0;
            for (int cy = 0; cy < 3; cy++)
                for (int cx = 0; cx < 3; cx++)
                {
                    float L = 5.0f + cx * 8.5f, T = 5.0f + cy * 8.5f;
                    float c = RRectCov(fx, fy, L, T, L + 6, T + 6, 1.8f);
                    if (c > w)
                        w = c;
                }
            r = r + (255 - r) * w;
            g = g + (255 - g) * w;
            b = b + (255 - b) * w;
            px[y * N + x] = ((uint32_t)(a * 255) << 24) | ((uint32_t)(r * a) << 16) | ((uint32_t)(g * a) << 8) |
                            (uint32_t)(b * a);
        }
    ICONINFO ii;
    memset(&ii, 0, sizeof(ii));
    ii.fIcon = TRUE;
    ii.hbmMask = mask;
    ii.hbmColor = color;
    HICON h = CreateIconIndirect(&ii);
    DeleteObject(color);
    DeleteObject(mask);
    return h;
}

static void LoadSettings(void)
{
    g_dockOn = GetPrivateProfileIntW(L"PromDock", L"dock", 1, g_ini) != 0;
    g_lnOn = GetPrivateProfileIntW(L"PromDock", L"launcher", 1, g_ini) != 0;
    g_lnStyle = GetPrivateProfileIntW(L"PromDock", L"launcher_style", 0, g_ini) ? 1 : 0;
    g_lnEdge = ClampInt((int)GetPrivateProfileIntW(L"PromDock", L"launcher_edge", 0, g_ini), 0, 3);
    g_lnDesign = ClampInt((int)GetPrivateProfileIntW(L"PromDock", L"launcher_design", 0, g_ini), 0, Launcher_DesignCount() - 1);
    int savedTheme = (int)GetPrivateProfileIntW(L"PromDock", L"theme", 0, g_ini);
    if (savedTheme == 3)
    {
        g_theme = 0;
        g_accent = 0;
    }
    else if (savedTheme == 4)
    {
        g_theme = 0;
        g_accent = 1;
    }
    else
    {
        g_theme = savedTheme == THEME_AURORA_SAVED ? THEME_AURORA : ClampInt(savedTheme, 0, 2);
        g_accent = ClampInt((int)GetPrivateProfileIntW(L"PromDock", L"accent", 1, g_ini), 0, 1);
    }
    int savedCommonTheme = (int)GetPrivateProfileIntW(L"PromDock", L"common_theme", COMMON_THEME_NONE_VALUE, g_ini);
    g_commonTheme = savedCommonTheme >= 0 && savedCommonTheme < 3
                        ? savedCommonTheme
                    : savedCommonTheme == COMMON_THEME_DEFAULT_VALUE ? COMMON_THEME_DEFAULT
                                                                     : -1;
    Locale_SetMode((int)GetPrivateProfileIntW(L"PromDock", L"language", LOCALE_ENGLISH, g_ini));
}

static void SaveSettings(void)
{
    wchar_t b[8];
    WritePrivateProfileStringW(L"PromDock", L"dock", g_dockOn ? L"1" : L"0", g_ini);
    WritePrivateProfileStringW(L"PromDock", L"launcher", g_lnOn ? L"1" : L"0", g_ini);
    WritePrivateProfileStringW(L"PromDock", L"launcher_style", g_lnStyle ? L"1" : L"0", g_ini);
    _snwprintf(b, 8, L"%d", g_lnEdge);
    b[7] = 0;
    WritePrivateProfileStringW(L"PromDock", L"launcher_edge", b, g_ini);
    _snwprintf(b, 8, L"%d", g_lnDesign);
    b[7] = 0;
    WritePrivateProfileStringW(L"PromDock", L"launcher_design", b, g_ini);
    _snwprintf(b, 8, L"%d", g_theme == THEME_AURORA ? THEME_AURORA_SAVED : g_theme);
    b[7] = 0;
    WritePrivateProfileStringW(L"PromDock", L"theme", b, g_ini);
    _snwprintf(b, 8, L"%d", g_accent);
    b[7] = 0;
    WritePrivateProfileStringW(L"PromDock", L"accent", b, g_ini);
    _snwprintf(b, 8, L"%d", Locale_GetMode());
    b[7] = 0;
    WritePrivateProfileStringW(L"PromDock", L"language", b, g_ini);
    int savedCommonTheme = g_commonTheme == COMMON_THEME_DEFAULT
                               ? COMMON_THEME_DEFAULT_VALUE
                           : g_commonTheme >= 0 && g_commonTheme < 3 ? g_commonTheme
                                                                     : COMMON_THEME_NONE_VALUE;
    _snwprintf(b, 8, L"%d", savedCommonTheme);
    b[7] = 0;
    WritePrivateProfileStringW(L"PromDock", L"common_theme", b, g_ini);
}

BOOL Settings_WidgetZOrderIsCurrent(HWND hwnd, BOOL atDesktopLevel, int zOrder)
{
    if (!hwnd || !IsWindow(hwnd))
        return FALSE;
    BOOL topmost = (GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0;
    return zOrder == 0 ? topmost : (!topmost && atDesktopLevel);
}

void Settings_ApplyWidgetZOrder(HWND hwnd, HWND backmostAfter, int zOrder)
{
    if (!hwnd || !IsWindow(hwnd))
        return;
    HWND after = zOrder == 0 ? HWND_TOPMOST : (backmostAfter ? backmostAfter : HWND_NOTOPMOST);
    SetWindowPos(hwnd, after, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

static void SetPageWidgetZOrder(int zOrder)
{
    switch (g_page)
    {
    case PAGE_CLOCK:
        Clock_SetZOrder(zOrder);
        break;
    case PAGE_WEATHER:
        Weather_SetZOrder(zOrder);
        break;
    case PAGE_SYSMON:
        SysMon_SetZOrder(zOrder);
        break;
    case PAGE_MEMO:
        Memo_SetZOrder(zOrder);
        break;
    case PAGE_CURRENCY:
        Currency_SetZOrder(Currency_GetSelected(), zOrder);
        break;
    case PAGE_GITHUB:
        GitHub_SetZOrder(zOrder);
        break;
    case PAGE_NEWS:
        News_SetZOrder(zOrder);
        break;
    case PAGE_CALENDAR:
        Calendar_SetZOrder(zOrder);
        break;
    case PAGE_STOCK:
        Stock_SetZOrder(Stock_GetSelected(), zOrder);
        break;
    }
}

static void SetInstanceWidgetZOrder(int group, int index, int zOrder)
{
    switch (group)
    {
    case WIDGET_ZORDER_SEARCH:
        SearchBar_SetZOrder(index, zOrder);
        break;
    case WIDGET_ZORDER_PHOTO:
        PhotoFrame_SetZOrder(index, zOrder);
        break;
    case WIDGET_ZORDER_VIEW:
        Viewfolder_SetZOrder(index, zOrder);
        break;
    }
}

typedef const wchar_t *(*ChoiceNameFn)(int);
typedef void (*ChoiceSetFn)(int);

static int FindChoiceByName(int count, ChoiceNameFn getName, const wchar_t *name)
{
    for (int i = 0; i < count; ++i)
        if (wcscmp(getName(i), name) == 0)
            return i;
    return -1;
}

static BOOL ApplyNamedChoice(int count, ChoiceNameFn getName, ChoiceSetFn setChoice, const wchar_t *name)
{
    int choice = FindChoiceByName(count, getName, name);
    if (choice < 0)
        return FALSE;
    setChoice(choice);
    return TRUE;
}

static void ApplyCommonTheme(int theme)
{
    static const wchar_t *const names[] = {L"ネオン", L"オーロラ", L"ノワール"};
    if (theme < 0 || theme > COMMON_THEME_DEFAULT)
        return;

    BOOL useDefault = theme == COMMON_THEME_DEFAULT;
    const wchar_t *name = useDefault ? L"標準" : names[theme];
    g_commonTheme = theme;
    BOOL complete = TRUE;
    int selectedDock = Dock_GetEdit();
    int dockCount = Dock_Count();
    for (int i = 0; i < dockCount; ++i)
    {
        Dock_SetEdit(i);
        int style = FindChoiceByName(Dock_StyleCount(), Dock_StyleName, name);
        if (style < 0)
            complete = FALSE;
        else
            Dock_SetStyle(style);
    }
    Dock_SetEdit(selectedDock);
    if (!g_first)
        Dock_SaveSettings();

    int design = FindChoiceByName(Launcher_DesignCount(), Launcher_DesignName, name);
    if (design < 0)
        complete = FALSE;
    else
    {
        g_lnDesign = design;
        Launcher_SetDesign(design);
    }

    complete &= ApplyNamedChoice(SearchBar_DesignCount(), SearchBar_DesignName, SearchBar_SetDesign, name);
    complete &= Clock_SetSharedTheme(theme);
    complete &= ApplyNamedChoice(SysMon_VariantCount(), SysMon_VariantName, SysMon_SetVariant,
                                 useDefault ? L"バー" : name);
    complete &= ApplyNamedChoice(Weather_VariantCount(), Weather_VariantName, Weather_SetVariant,
                                 useDefault ? L"カード" : name);
    complete &= ApplyNamedChoice(Memo_DesignCount(), Memo_DesignName, Memo_SetDesign, name);
    complete &= ApplyNamedChoice(Viewfolder_DesignCount(), Viewfolder_DesignName, Viewfolder_SetDesign, name);
    complete &= ApplyNamedChoice(News_CardStyleCount(), News_CardStyleName, News_SetCardStyle,
                                 useDefault ? L"角丸" : name);
    complete &= ApplyNamedChoice(Calendar_VariantCount(), Calendar_VariantName, Calendar_SetVariant,
                                 useDefault ? L"カード" : name);

    int currencyTheme = FindChoiceByName(Currency_ThemeCount(), Currency_ThemeName,
                                         useDefault ? L"スタンダード" : name);
    if (currencyTheme < 0)
        complete = FALSE;
    else
    {
        int selected = Currency_GetSelected();
        int count = Currency_WidgetCount();
        for (int i = 0; i < count; ++i)
        {
            Currency_SetSelected(i);
            Currency_SetTheme(currencyTheme);
        }
        Currency_SetSelected(selected);
    }

    int stockTheme = FindChoiceByName(Stock_ThemeCount(), Stock_ThemeName,
                                      useDefault ? L"スタンダード" : name);
    if (stockTheme < 0)
        complete = FALSE;
    else
    {
        int selected = Stock_GetSelected();
        int count = Stock_WidgetCount();
        for (int i = 0; i < count; ++i)
        {
            Stock_SetSelected(i);
            Stock_SetTheme(stockTheme);
        }
        Stock_SetSelected(selected);
    }

    if (!g_first)
        SaveSettings();
    Notice(complete ? L"共通テーマを一括適用しました。" : L"一部のウィジェットにテーマを適用できませんでした。", !complete);
}

static void ApplyAll(void)
{
    SaveSettings();
    Dock_SetEnabled(g_dockOn);
    Launcher_SetStyle(g_lnStyle, g_lnEdge);
    Launcher_SetDesign(g_lnDesign);
    Launcher_SetEnabled(g_lnOn);
    Dock_SaveSettings();
}

BOOL Settings_DockEnabled(void) { return g_dockOn; }
BOOL Settings_LauncherEnabled(void) { return g_lnOn; }
int Settings_LauncherStyle(void) { return g_lnStyle; }
int Settings_LauncherEdge(void) { return g_lnEdge; }
int Settings_LauncherDesign(void) { return g_lnDesign; }

#define RUNKEY L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
static BOOL AutoStartGet(void)
{
    HKEY k;
    BOOL on = FALSE;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, RUNKEY, 0, KEY_READ, &k) == ERROR_SUCCESS)
    {
        DWORD type = 0, n = 0;
        on = RegQueryValueExW(k, L"PromDock", NULL, &type, NULL, &n) == ERROR_SUCCESS;
        RegCloseKey(k);
    }
    return on;
}

static void AutoStartSet(BOOL on)
{
    HKEY k;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, RUNKEY, 0, KEY_SET_VALUE, &k) != ERROR_SUCCESS)
        return;
    if (on)
    {
        wchar_t path[MAX_PATH], v[MAX_PATH + 4];
        GetModuleFileNameW(NULL, path, MAX_PATH);
        _snwprintf(v, MAX_PATH + 4, L"\"%s\"", path);
        v[MAX_PATH + 3] = 0;
        RegSetValueExW(k, L"PromDock", 0, REG_SZ, (const BYTE *)v, (DWORD)((wcslen(v) + 1) * sizeof(wchar_t)));
    }
    else
        RegDeleteValueW(k, L"PromDock");
    RegCloseKey(k);
}

static BOOL SystemIsDark(void)
{
    HKEY k;
    DWORD v = 1, n = sizeof(v), type = 0;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", 0,
                      KEY_READ, &k) == ERROR_SUCCESS)
    {
        RegQueryValueExW(k, L"AppsUseLightTheme", NULL, &type, (BYTE *)&v, &n);
        RegCloseKey(k);
    }
    return v == 0;
}

static void ApplyTheme(void)
{
    g_dark = g_theme >= 2 ? TRUE : (g_theme == 1 ? FALSE : SystemIsDark());
    if (g_theme == THEME_AURORA)
        g_pal = &PAL_AURORA;
    else if (g_accent == 0)
        g_pal = g_dark ? &PAL_BLUE_DARK : &PAL_BLUE_LIGHT;
    else
        g_pal = g_dark ? &PAL_GREEN_DARK : &PAL_GREEN_LIGHT;
    if (g_set)
    {
        BOOL v = g_dark;
        DwmSetWindowAttribute(g_set, DWMWA_USE_IMMERSIVE_DARK_MODE, &v, sizeof(v));
        /* タイトルバーの色 (35 = DWMWA_CAPTION_COLOR、Windows 11 以降)。COLORREF は BGR 順 */
        COLORREF cap = g_theme == THEME_AURORA ? RGB(0x50, 0x48, 0x8A) : (COLORREF)0xFFFFFFFF;
        DwmSetWindowAttribute(g_set, 35, &cap, sizeof(cap));
        /* オーロラは画素ごとの透明度を使う (空のぼかし領域を指定すると、アルファ値が有効になる)。
           ウィンドウ全体を半透明にすると文字まで透けるので、LWA_ALPHA は使わない */
        DWM_BLURBEHIND bb;
        memset(&bb, 0, sizeof(bb));
        bb.dwFlags = DWM_BB_ENABLE;
        bb.fEnable = g_theme == THEME_AURORA;
        HRGN none = NULL;
        if (bb.fEnable)
        {
            none = CreateRectRgn(0, 0, -1, -1);
            bb.dwFlags |= DWM_BB_BLURREGION;
            bb.hRgnBlur = none;
        }
        DwmEnableBlurBehindWindow(g_set, &bb);
        if (none)
            DeleteObject(none);
        InvalidateRect(g_set, NULL, FALSE);
    }
}

static void Notice(const wchar_t *s, BOOL warn)
{
    wcsncpy(g_notice, s, 159);
    g_notice[159] = 0;
    g_noticeTick = GetTickCount();
    g_noticeWarn = warn;
    if (g_set)
    {
        SetTimer(g_set, TIMER_NOTICE, 500, NULL);
        InvalidateRect(g_set, NULL, FALSE);
    }
}

static uint32_t Mix(uint32_t a, uint32_t b, float t)
{
    t = Clampf(t, 0, 1);
    int ar = (a >> 16) & 255, ag = (a >> 8) & 255, ab = a & 255;
    int br = (b >> 16) & 255, bg = (b >> 8) & 255, bb = b & 255;
    return ((uint32_t)(ar + (br - ar) * t + 0.5f) << 16) | ((uint32_t)(ag + (bg - ag) * t + 0.5f) << 8) |
           (uint32_t)(ab + (bb - ab) * t + 0.5f);
}

static void PutPx(int x, int y, uint32_t c, float a)
{
    if (x < g_clip.left || x >= g_clip.right || y < g_clip.top || y >= g_clip.bottom || a <= 0.002f)
        return;
    uint32_t *p = &g_px[y * g_pw + x];
    if (a >= 0.998f)
    {
        *p = c;
        return;
    }
    *p = Mix(*p, c, a);
}

/* 1行ぶんを、整数演算でまとめて塗る (角丸カードなど、広い面を毎フレーム描くための高速版) */
static void SpanBlend(int y, int xs, int xe, uint32_t c, float alpha)
{
    if (y < g_clip.top || y >= g_clip.bottom || alpha <= 0.002f)
        return;
    if (xs < g_clip.left)
        xs = g_clip.left;
    if (xe > g_clip.right)
        xe = g_clip.right;
    if (xs >= xe)
        return;
    uint32_t *p = &g_px[y * g_pw + xs], *e = &g_px[y * g_pw + xe];
    if (alpha >= 0.998f)
    {
        while (p < e)
            *p++ = c;
        return;
    }
    uint32_t ia = (uint32_t)(alpha * 256.0f + 0.5f), inv = 256 - ia;
    uint32_t crb = (c & 0x00FF00FFu) * ia, cg = (c & 0x0000FF00u) * ia;
    for (; p < e; p++)
    {
        uint32_t d = *p;
        uint32_t rb = (((d & 0x00FF00FFu) * inv + crb) >> 8) & 0x00FF00FFu;
        uint32_t g = (((d & 0x0000FF00u) * inv + cg) >> 8) & 0x0000FF00u;
        *p = rb | g;
    }
}

static void FillRRd(float L, float T, float R, float B, float rad, uint32_t c, float alpha)
{
    int x0 = (int)floorf(L) - 1, x1 = (int)ceilf(R) + 1, y0 = (int)floorf(T) - 1, y1 = (int)ceilf(B) + 1;
    if (x0 < g_clip.left)
        x0 = g_clip.left;
    if (y0 < g_clip.top)
        y0 = g_clip.top;
    if (x1 > g_clip.right)
        x1 = g_clip.right;
    if (y1 > g_clip.bottom)
        y1 = g_clip.bottom;
    float rr = fminf(rad, fminf((R - L) * 0.5f, (B - T) * 0.5f));
    for (int y = y0; y < y1; y++)
    {
        float py = y + 0.5f;
        /* この行で完全に塗りつぶされる x の範囲 (中央の長方形部分)。 左右の端と角だけを1ピクセルずつ計算する */
        float fa, fb;
        if (py >= T + rr && py <= B - rr)
            fa = L + 1, fb = R - 1;
        else if (py >= T + 1 && py <= B - 1)
            fa = L + rr, fb = R - rr;
        else
            fa = 1.0f, fb = 0.0f;                                        /* 空 */
        int xa = (int)ceilf(fa - 0.5f), xb = (int)floorf(fb - 0.5f) + 1; /* 画素の中心 x+0.5 が [fa, fb] に入る範囲 */
        if (xb <= xa)
            xa = xb = x1;
        if (xa < x0)
            xa = x0;
        if (xb > x1)
            xb = x1;
        if (xa > xb)
            xa = xb;
        for (int x = x0; x < xa; x++)
            PutPx(x, y, c, RRectCov(x + 0.5f, py, L, T, R, B, rad) * alpha);
        SpanBlend(y, xa, xb, c, alpha);
        for (int x = xb; x < x1; x++)
            PutPx(x, y, c, RRectCov(x + 0.5f, py, L, T, R, B, rad) * alpha);
    }
}

static void StrokeRRd(float L, float T, float R, float B, float rad, float t, uint32_t c, float alpha)
{
    int x0 = (int)floorf(L) - 1, x1 = (int)ceilf(R) + 1, y0 = (int)floorf(T) - 1, y1 = (int)ceilf(B) + 1;
    if (x0 < g_clip.left)
        x0 = g_clip.left;
    if (y0 < g_clip.top)
        y0 = g_clip.top;
    if (x1 > g_clip.right)
        x1 = g_clip.right;
    if (y1 > g_clip.bottom)
        y1 = g_clip.bottom;
    float ir = rad - t > 0 ? rad - t : 0;
    float rr = fminf(rad, fminf((R - L) * 0.5f, (B - T) * 0.5f));
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++)
        {
            float qx = x + 0.5f, qy = y + 0.5f;
            if ((qx >= L + rr && qx <= R - rr && qy >= T + t + 1 && qy <= B - t - 1) ||
                (qy >= T + rr && qy <= B - rr && qx >= L + t + 1 && qx <= R - t - 1))
                continue;
            float o = RRectCov(x + 0.5f, y + 0.5f, L, T, R, B, rad);
            if (o <= 0)
                continue;
            float i = RRectCov(x + 0.5f, y + 0.5f, L + t, T + t, R - t, B - t, ir);
            PutPx(x, y, c, (o - i) * alpha);
        }
}

static BOOL g_sqCollect;
static void LineD(float ax, float ay, float bx, float by, float th, uint32_t c, float alpha)
{
    if (g_sqCollect)
        return;
    float r = th * 0.5f;
    int x0 = (int)floorf(fminf(ax, bx) - r) - 1, x1 = (int)ceilf(fmaxf(ax, bx) + r) + 1;
    int y0 = (int)floorf(fminf(ay, by) - r) - 1, y1 = (int)ceilf(fmaxf(ay, by) + r) + 1;
    float dx = bx - ax, dy = by - ay, l2 = dx * dx + dy * dy;
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++)
        {
            float px = x + 0.5f - ax, py = y + 0.5f - ay;
            float t = l2 > 0 ? Clampf((px * dx + py * dy) / l2, 0, 1) : 0;
            float ex = px - dx * t, ey = py - dy * t;
            float d = sqrtf(ex * ex + ey * ey) - r;
            PutPx(x, y, c, Clampf(0.5f - d, 0, 1) * alpha);
        }
}

/* サイドバーの背景色。オーロラでは縦方向のグラデーション (py はデバイスpx) */
static uint32_t SideColorAt(int py)
{
    if (g_theme != THEME_AURORA)
        return g_pal->side;
    float t = g_ph > 1 ? (float)py / (float)(g_ph - 1) : 0.0f;
    uint32_t c = Mix(AURORA_DEEP, Mix(AURORA_VIOLET, AURORA_PINK, t), 0.48f);
    return Mix(c, 0xFFFFFF, 0.14f * Clampf(1.0f - t / 0.45f, 0, 1)); /* 上側の光沢 */
}

/* 矩形 (デバイスpx) を背景で塗る。オーロラでは左上の紫から右下のピンクへ流れる */
static void FillBackdrop(int x0, int y0, int x1, int y1, BOOL side)
{
    x0 = x0 < 0 ? 0 : x0;
    y0 = y0 < 0 ? 0 : y0;
    x1 = x1 > g_pw ? g_pw : x1;
    y1 = y1 > g_ph ? g_ph : y1;
    uint32_t lut[256];
    BOOL grad = !side && g_theme == THEME_AURORA;
    if (grad)
        for (int i = 0; i < 256; i++)
            lut[i] = Mix(AURORA_DEEP, Mix(AURORA_VIOLET, AURORA_PINK, i / 255.0f), 0.62f); /* dock と同じ 0.62 */
    int span = g_pw + g_ph > 2 ? g_pw + g_ph - 2 : 1;
    for (int y = y0; y < y1; y++)
    {
        uint32_t *row = &g_px[y * g_pw];
        uint32_t flat = side ? SideColorAt(y) : g_pal->bg;
        float gloss = grad ? 0.14f * Clampf(1.0f - y / (g_ph * 0.45f), 0, 1) : 0.0f;
        for (int x = x0; x < x1; x++)
            row[x] = grad ? Mix(lut[(x + y) * 255 / span], 0xFFFFFF, gloss) : flat;
        if (g_bg && x1 > x0)
            memcpy(&g_bg[y * g_pw + x0], &row[x0], (size_t)(x1 - x0) * sizeof(uint32_t));
    }
}

static void RR(int x, int y, int w, int h, int rad, uint32_t c, float a)
{
    FillRRd(F(x), FY(y), F(x + w), FY(y + h), F(rad), c, a);
}
static void RRs(int x, int y, int w, int h, int rad, float t, uint32_t c, float a)
{
    StrokeRRd(F(x), FY(y), F(x + w), FY(y + h), F(rad), t * g_dpi, c, a);
}
static void Dot(float cx, float cy, float r, uint32_t c, float a)
{
    FillRRd((cx - r) * g_dpi, FY(0) + (cy - r) * g_dpi, (cx + r) * g_dpi, FY(0) + (cy + r) * g_dpi, r * g_dpi, c, a);
}
static void Ln(float ax, float ay, float bx, float by, float th, uint32_t c, float a)
{
    LineD(ax * g_dpi, FY(0) + ay * g_dpi, bx * g_dpi, FY(0) + by * g_dpi, th * g_dpi, c, a);
}

static void Txt(const wchar_t *s, int x, int y, int w, int h, HFONT f, uint32_t col, UINT fmt)
{
    RECT r = {S(x), DY(y), S(x + w), DY(y + h)};
    RECT vis;
    if (!IntersectRect(&vis, &r, &g_clip))
        return;
    BOOL inside = EqualRect(&vis, &r); /* 範囲内に収まっていれば、切り抜きの設定は要らない (毎フレームの負荷を減らす) */
    HRGN rg = NULL;
    if (!inside)
    {
        rg = CreateRectRgn(g_clip.left, g_clip.top, g_clip.right, g_clip.bottom);
        SelectClipRgn(g_mem, rg);
    }
    SelectObject(g_mem, f);
    SetBkMode(g_mem, TRANSPARENT);
    SetTextColor(g_mem, RGB((col >> 16) & 255, (col >> 8) & 255, col & 255));
    DrawTextW(g_mem, s, -1, &r, fmt);
    if (rg)
    {
        SelectClipRgn(g_mem, NULL);
        DeleteObject(rg);
    }
}

static void StrikeText(HFONT f, int x, int y, const wchar_t *s)
{
    SIZE sz;
    HGDIOBJ old = SelectObject(g_mem, f);
    if (GetTextExtentPoint32W(g_mem, s, (int)wcslen(s), &sz))
    {
        uint32_t col = g_dark ? 0xD8A0A0 : 0xA83A3A;
        Ln((float)x - 3.0f, (float)y, (float)x + (float)sz.cx / g_dpi + 3.0f, (float)y,
           2.2f, col, 1.0f);
        Ln((float)x - 3.0f, (float)y + 1.2f,
           (float)x + (float)sz.cx / g_dpi + 3.0f, (float)y + 1.2f,
           0.55f, col, 0.55f);
    }
    SelectObject(g_mem, old);
}

#define FL_L (DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX)
#define FL_C (DT_CENTER | DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX)
#define FL_R (DT_RIGHT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX)
#define FL_W (DT_LEFT | DT_WORDBREAK | DT_NOPREFIX)

static BOOL IsHover(int id, int arg) { return g_hoverId == id && g_hoverArg == arg; }
static BOOL IsFocus(int id, int arg) { return g_kbd && g_focusId == id && g_focusArg == arg; }

static void AddHit(int x, int y, int w, int h, int id, int arg, BOOL en, BOOL content, int rad)
{
    if (g_nhit >= (int)(sizeof(g_hit) / sizeof(g_hit[0])))
        return;
    Hit *t = &g_hit[g_nhit++];
    t->r.left = S(x);
    t->r.top = DY(y);
    t->r.right = S(x + w);
    t->r.bottom = DY(y + h);
    t->id = id;
    t->arg = arg;
    t->en = en;
    t->content = content;
    t->x0 = t->x1 = 0;
    if (IsFocus(id, arg) && en)
        RRs(x - 3, y - 3, w + 6, h + 6, rad + 3, 2.0f, g_pal->accent, 0.9f);
}

static Hit *HitAt(int px, int py)
{
    int vTop = S(HEAD_H), vBot = S(WIN_H - FOOT_H);
    for (int i = g_nhit - 1; i >= 0; i--)
    {
        Hit *t = &g_hit[i];
        if (px < t->r.left || px >= t->r.right || py < t->r.top || py >= t->r.bottom)
            continue;
        if (t->content && (py < vTop || py >= vBot || px < S(SIDE_W)))
            continue;
        return t;
    }
    return NULL;
}

static BOOL g_inContent;

static float AnimVal(int id, float target)
{
    if (!g_ainit[id])
    {
        g_av[id] = target;
        g_ainit[id] = TRUE;
    }
    g_at[id] = target;
    return g_av[id];
}

/* オーロラは地と部品の色が近いので、白い枠線で輪郭を出す */
static void AuroraFrame(int x, int y, int w, int h, int rad, float a)
{
    if (g_theme == THEME_AURORA)
        RRs(x, y, w, h, rad, 1.0f, 0xFFFFFF, a);
}

static void Toggle(int id, int x, int y, BOOL on, BOOL en)
{
    float t = AnimVal(id, on ? 1.0f : 0.0f);
    float a = en ? 1.0f : 0.45f;
    uint32_t col = Mix(g_pal->track, g_pal->accent, t);
    RR(x, y, 44, 24, 12, col, a);
    if (t < 0.99f)
        RRs(x, y, 44, 24, 12, 1.0f, Mix(g_pal->sub, g_pal->accent, t), 0.5f * a * (1 - t));
    AuroraFrame(x, y, 44, 24, 12, 0.45f * a);
    float kx = 12.0f + 20.0f * t;
    float kr = 7.0f + 1.0f * t;
    Dot(x + kx, y + 12.0f, kr, g_pal->knob, a);
    AddHit(x, y, 44, 24, id, 0, en, g_inContent, 12);
}

static void ToggleA(int id, int arg, int x, int y, BOOL on, BOOL en)
{
    float t = AnimVal(W_COUNT + 8 + ClampInt(arg, 0, 31), on ? 1.0f : 0.0f);
    float a = en ? 1.0f : 0.45f;
    uint32_t col = Mix(g_pal->track, g_pal->accent, t);
    RR(x, y, 44, 24, 12, col, a);
    if (t < 0.99f)
        RRs(x, y, 44, 24, 12, 1.0f, Mix(g_pal->sub, g_pal->accent, t), 0.5f * a * (1 - t));
    AuroraFrame(x, y, 44, 24, 12, 0.45f * a);
    float kx = 12.0f + 20.0f * t;
    float kr = 7.0f + 1.0f * t;
    Dot(x + kx, y + 12.0f, kr, g_pal->knob, a);
    AddHit(x, y, 44, 24, id, arg, en, g_inContent, 12);
}

static void Segmented(int id, int x, int y, int w, const wchar_t *const *labels, int n, int sel, BOOL en)
{
    float a = en ? 1.0f : 0.45f;
    RR(x, y, w, 34, 9, g_pal->field, a);
    AuroraFrame(x, y, w, 34, 9, 0.38f * a);
    int sw = (w - 6) / n;
    for (int i = 0; i < n; i++)
    {
        int sx = x + 3 + i * sw;
        BOOL s = i == sel;
        if (s)
        {
            RR(sx, y + 3, sw, 28, 7, id == W_SEG_COMMON_THEME && g_theme != THEME_AURORA ? 0x82AF3C : g_pal->accent, a);
            AuroraFrame(sx, y + 3, sw, 28, 7, 0.65f * a);
        }
        else if (IsHover(id, i) && en)
            RR(sx, y + 3, sw, 28, 7, g_pal->fieldHover, 1.0f);
        Txt(labels[i], sx, y + 3, sw, 28, g_fBtn, s ? 0xFFFFFF : (en ? g_pal->text : g_pal->sub), FL_C);
        AddHit(sx, y + 3, sw, 28, id, i, en, g_inContent, 7);
    }
}

static void Button(int id, int arg, int x, int y, int w, int h, const wchar_t *label, int style, BOOL en)
{

    float a = en ? 1.0f : 0.45f;
    BOOL hv = IsHover(id, arg) && en;
    uint32_t fill, tx;
    if (style == 1)
    {
        fill = hv ? Mix(g_pal->accent, 0x000000, 0.14f) : g_pal->accent;
        tx = 0xFFFFFF;
    }
    else if (style == 3)
    {
        fill = 0x5865F2;
        tx = 0xFFFFFF;
    }
    else
    {
        fill = hv ? g_pal->fieldHover : g_pal->field;
        tx = style == 2 ? g_pal->danger : g_pal->text;
    }
    RR(x, y, w, h, 9, fill, a);
    if (style == 3 && hv)
        RRs(x, y, w, h, 9, 1.0f, 0xFFFFFF, 0.35f);
    else if (style != 1 && style != 3)
        RRs(x, y, w, h, 9, 1.0f, g_pal->border, 0.8f * a);
    if (style == 1 || style == 3)
        AuroraFrame(x, y, w, h, 9, 0.55f * a);
    Txt(label, x, y, w, h, g_fBtn, tx, FL_C);
    AddHit(x, y, w, h, id, arg, en, g_inContent, 9);
}

static void Dropdown(int id, int x, int y, int w, const wchar_t *text, BOOL en)
{
    float a = en ? 1.0f : 0.45f;
    BOOL hv = IsHover(id, 0) && en;
    RR(x, y, w, 34, 9, hv ? g_pal->fieldHover : g_pal->field, a);
    RRs(x, y, w, 34, 9, 1.0f, g_pal->border, 0.8f * a);
    Txt(text, x + 14, y, w - 44, 34, g_fBtn, en ? g_pal->text : g_pal->sub, FL_L);
    float cx = (float)(x + w - 20), cy = (float)(y + 17);
    Ln(cx - 4.5f, cy - 2.0f, cx, cy + 2.5f, 1.8f, g_pal->sub, a);
    Ln(cx, cy + 2.5f, cx + 4.5f, cy - 2.0f, 1.8f, g_pal->sub, a);
    AddHit(x, y, w, 34, id, 0, en, g_inContent, 9);
}

static void StepperA(int id, int argBase, int x, int y, const wchar_t *text, BOOL en, BOOL canMinus, BOOL canPlus)
{
    float a = en ? 1.0f : 0.45f;
    for (int i = 0; i < 2; i++)
    {
        int bx = i == 0 ? x : x + 36 + 76;
        BOOL ok = en && (i == 0 ? canMinus : canPlus);
        BOOL hv = IsHover(id, argBase + i) && ok;
        RR(bx, y, 36, 34, 9, hv ? g_pal->fieldHover : g_pal->field, en ? (ok ? 1.0f : 0.55f) : 0.45f);
        RRs(bx, y, 36, 34, 9, 1.0f, g_pal->border, 0.8f * a);
        float cx = bx + 18.0f, cy = y + 17.0f;
        float ia = ok ? 1.0f : 0.4f;
        Ln(cx - 5, cy, cx + 5, cy, 1.8f, g_pal->text, ia);
        if (i == 1)
            Ln(cx, cy - 5, cx, cy + 5, 1.8f, g_pal->text, ia);
        AddHit(bx, y, 36, 34, id, argBase + i, ok, g_inContent, 9);
    }
    Txt(text, x + 36, y, 76, 34, g_fBtn, en ? g_pal->text : g_pal->sub, FL_C);
}

static void Stepper(int id, int x, int y, const wchar_t *text, BOOL en, BOOL canMinus, BOOL canPlus)
{
    StepperA(id, 0, x, y, text, en, canMinus, canPlus);
}

static void SliderRange(int id, int *mn, int *mx, int *step)
{
    switch (id)
    {
    case W_SL_CORNER:
        *mn = 0, *mx = WIDGET_CORNER_MAX, *step = 2;
        break;
    case W_SL_HIDEMS:
        *mn = 100, *mx = 5000, *step = 100;
        break;
    case W_SL_ICON:
        *mn = 32, *mx = 96, *step = 2;
        break;
    case W_SL_ZOOM:
        *mn = 100, *mx = 200, *step = 5;
        break;
    case W_SL_PFSIZE:
        *mn = 100, *mx = 1200, *step = 20;
        break;
    case W_SL_CLSIZE:
        *mn = 60, *mx = 200, *step = 10;
        break;
    case W_SL_CLOPA:
        *mn = 30, *mx = 100, *step = 5;
        break;
    case W_SL_WSIZE:
        *mn = 60, *mx = 200, *step = 10;
        break;
    case W_SL_WOPA:
        *mn = 30, *mx = 100, *step = 5;
        break;
    case W_SL_SMSIZE:
        *mn = 60, *mx = 200, *step = 10;
        break;
    case W_SL_SMOPA:
        *mn = 30, *mx = 100, *step = 5;
        break;
    case W_SL_MEMOSIZE:
        *mn = 60, *mx = 200, *step = 10;
        break;
    case W_SL_MEMOOPA:
        *mn = 30, *mx = 100, *step = 5;
        break;
    case W_SL_VFOPA:
        *mn = 30, *mx = 100, *step = 5;
        break;
    case W_SL_STSIZE:
        *mn = 60, *mx = 200, *step = 10;
        break;
    case W_SL_STOPA:
        *mn = 30, *mx = 100, *step = 5;
        break;
    case W_SL_CCSIZE:
        *mn = 60, *mx = 200, *step = 10;
        break;
    case W_SL_CCOPA:
        *mn = 30, *mx = 100, *step = 5;
        break;
    case W_SL_NWSIZE:
        *mn = 60, *mx = 200, *step = 10;
        break;
    case W_SL_NWOPA:
        *mn = 30, *mx = 100, *step = 5;
        break;
    case W_SL_CALSIZE:
        *mn = 60, *mx = 200, *step = 10;
        break;
    case W_SL_CALOPA:
        *mn = 30, *mx = 100, *step = 5;
        break;
    case W_SL_GHSIZE:
        *mn = 70, *mx = 150, *step = 5;
        break;
    case W_SL_GHOPA:
        *mn = 30, *mx = 100, *step = 5;
        break;
    case W_SL_FPS_DOCK:
    case W_SL_FPS_LAUNCHER:
    case W_SL_FPS_SEARCH:
    case W_SL_FPS_PHOTO:
    case W_SL_FPS_CLOCK:
    case W_SL_FPS_WEATHER:
    case W_SL_FPS_WALLPAPER:
    case W_SL_FPS_SYSMON:
    case W_SL_FPS_MEMO:
    case W_SL_FPS_VIEW:
    case W_SL_FPS_CURRENCY:
    case W_SL_FPS_NEWS:
    case W_SL_FPS_CALENDAR:
    case W_SL_FPS_STOCK:
        *mn = 5, *mx = 120, *step = 5;
        break;
    default:
        *mn = 30, *mx = 100, *step = 5;
        break;
    }
}

static void Slider(int id, int x, int y, int w, int value, const wchar_t *label, BOOL en)
{
    int mn, mx, st;
    SliderRange(id, &mn, &mx, &st);
    float a = en ? 1.0f : 0.45f;
    int tw = w - 70;
    float t = Clampf((float)(value - mn) / (float)(mx - mn), 0, 1);
    int ty = y + 16;
    RR(x, ty - 2, tw, 4, 2, g_pal->track, a);
    RR(x, ty - 2, (int)(tw * t + 0.5f), 4, 2, g_pal->accent, a);
    float kx = x + tw * t;
    BOOL hv = (IsHover(id, 0) || (g_dragSlider && g_dragId == id)) && en;
    Dot(kx, (float)ty, hv ? 10.0f : 9.0f, g_pal->knob, a);
    Dot(kx, (float)ty, hv ? 6.5f : 5.5f, g_pal->accent, a);
    Txt(label, x + tw + 8, y, 62, 32, g_fBtn, en ? g_pal->text : g_pal->sub, FL_R);
    if (g_nhit < (int)(sizeof(g_hit) / sizeof(g_hit[0])))
    {
        AddHit(x - 10, y, tw + 20, 32, id, 0, en, g_inContent, 10);
        g_hit[g_nhit - 1].x0 = S(x);
        g_hit[g_nhit - 1].x1 = S(x + tw);
    }
}

#define SQ_MAX 1200
#define SQ_RES 48
#define SQ_ROW_PITCH 52
#define SQ_ROW_H 48
typedef struct
{
    short page;
    int y, rh;
    wchar_t title[56], desc[80], sec[40];
    wchar_t ft[56], fd[80], fs[40];
} SqEntry;
static SqEntry g_sq[SQ_MAX];
static int g_sqN, g_sqPage;
static BOOL g_sqDirty = TRUE, g_sqFocus;
static wchar_t g_sqSecNow[40];
static wchar_t g_sqFPage[PAGE_COUNT][24];
static int g_sqContentH[PAGE_COUNT];
static wchar_t g_sqQ[64];
static int g_sqLen, g_sqCaret;
static int g_sqRes[SQ_RES], g_sqResN, g_sqCur, g_sqTop;
static int g_sqCaretX, g_sqCaretY;
static int g_flashPage = -1, g_flashY;
static DWORD g_flashTick;

static wchar_t SqFoldCh(wchar_t c)
{
    if (c >= 0xFF01 && c <= 0xFF5E)
        c = (wchar_t)(c - 0xFEE0);
    if (c >= L'A' && c <= L'Z')
        return (wchar_t)(c + 32);
    if (c >= 0x30A1 && c <= 0x30F6)
        return (wchar_t)(c - 0x60);
    return c;
}
static void SqFold(const wchar_t *src, wchar_t *o, int cch)
{
    int k = 0;
    for (; src && src[k] && k < cch - 1; k++)
        o[k] = SqFoldCh(src[k]);
    o[k] = 0;
}
static void SqAdd(const wchar_t *title, const wchar_t *desc, const wchar_t *sec, int y, int rh)
{
    if (!title || !title[0] || g_sqN >= SQ_MAX)
        return;
    SqEntry *e = &g_sq[g_sqN++];
    e->page = (short)g_sqPage;
    e->y = y;
    e->rh = rh;
    wcsncpy(e->title, title, 55);
    e->title[55] = 0;
    wcsncpy(e->desc, desc ? desc : L"", 79);
    e->desc[79] = 0;
    wcsncpy(e->sec, sec ? sec : L"", 39);
    e->sec[39] = 0;
    SqFold(e->title, e->ft, 56);
    SqFold(e->desc, e->fd, 80);
    SqFold(e->sec, e->fs, 40);
}

static float SqFlashAlpha(void)
{
    if (g_flashPage < 0)
        return 0.0f;
    DWORD t = GetTickCount() - g_flashTick;
    if (t > 1800)
    {
        g_flashPage = -1;
        return 0.0f;
    }
    float fade = 1.0f - t / 1800.0f;
    float pulse = 0.5f + 0.5f * cosf(t * 0.0105f);
    return fade * (0.35f + 0.65f * pulse);
}

static int g_y;
static int g_cardTop, g_cardH;

static void Section(const wchar_t *t)
{
    if (g_sqCollect)
    {
        wcsncpy(g_sqSecNow, t, 39);
        g_sqSecNow[39] = 0;
        SqAdd(t, NULL, L"", g_y, 0);
        g_y += 32;
        return;
    }
    if (g_flashPage == g_page && g_flashY == g_y)
    {
        float fa = SqFlashAlpha();
        if (fa > 0)
            RR(CX, g_y, CW, 28, 8, g_pal->accent, 0.22f * fa);
    }
    Txt(t, CX + 4, g_y + 2, CW, 24, g_fSec, g_pal->text, FL_L);
    g_y += 32;
}

static void CardBegin(int h)
{
    g_cardTop = g_y;
    g_cardH = h;
    BOOL glass = g_theme == THEME_AURORA; /* 背景が透けるガラス調 */
    RR(CX, g_y, CW, h, 12, glass ? 0xFFFFFF : g_pal->card, glass ? 0.08f : 1.0f);
    RRs(CX, g_y, CW, h, 12, 1.0f, glass ? 0xFFFFFF : g_pal->border, glass ? 0.38f : 1.0f);
}
static void CardEnd(void) { g_y = g_cardTop + g_cardH + 22; }

static void RowText(int i, int rh, const wchar_t *title, const wchar_t *desc, int reserve, BOOL en)
{
    int top = g_cardTop + i * rh;
    if (g_sqCollect)
    {
        SqAdd(title, desc, g_sqSecNow, top, rh);
        return;
    }
    if (g_flashPage == g_page && g_flashY == top)
    {
        float fa = SqFlashAlpha();
        if (fa > 0)
            RR(CX + 6, top + 3, CW - 12, rh - 6, 9, g_pal->accent, 0.22f * fa);
    }
    if (i > 0)
        RR(CX + 18, top, CW - 36, 1, 0, g_pal->sep, 1.0f);
    int w = CW - 36 - reserve - 12;
    uint32_t tc = en ? g_pal->text : g_pal->sub;
    if (desc && desc[0])
    {
        Txt(title, CX + 18, top + 11, w, 22, g_fBody, tc, FL_L);
        Txt(desc, CX + 18, top + 33, w, 20, g_fSmall, g_pal->sub, FL_L);
    }
    else
        Txt(title, CX + 18, top, w, rh, g_fBody, tc, FL_L);
}
static int RowTop(int i, int rh) { return g_cardTop + i * rh; }
static int RightX(int w) { return CX + CW - 18 - w; }

static void WidgetZOrderRow(int row, int zOrder)
{
    static const wchar_t *const choices[] = {L"最前列", L"最奥"};
    RowText(row, RH, L"重なり順", L"このウィジェットの表示位置を設定します。", 315, TRUE);
    Segmented(W_SEG_WIDGET_ZORDER, RightX(180), RowTop(row, RH) + (RH - 34) / 2, 180, choices, 2, zOrder, TRUE);
}

static void WidgetZOrderControl(int id, int x, int y, int zOrder, BOOL en)
{
    static const wchar_t *const choices[] = {L"最前列", L"最奥"};
    Segmented(id, x, y, 180, choices, 2, zOrder, en);
}

static void Hint(const wchar_t *t)
{
    Txt(t, CX + 4, g_y, CW - 8, 36, g_fSmall, g_pal->sub, FL_W);
    g_y += 40;
}

static void VkName(int vk, wchar_t *out, int cch)
{
    if (vk >= VK_F1 && vk <= VK_F24)
        _snwprintf(out, cch, L"F%d", vk - VK_F1 + 1);
    else if (vk == VK_PAUSE)
        wcsncpy(out, L"Pause", cch);
    else if (vk == VK_SCROLL)
        wcsncpy(out, L"Scroll Lock", cch);
    else
    {
        LONG sc = (LONG)MapVirtualKeyW((UINT)vk, 0) << 16;
        if (!sc || !GetKeyNameTextW(sc, out, cch))
            _snwprintf(out, cch, L"キー %d", vk);
    }
    out[cch - 1] = 0;
}

static void PageGeneral(void)
{
    if (g_first)
    {
        CardBegin(64);
        RR(CX, g_y, CW, 64, 12, g_pal->accent, g_dark ? 0.22f : 0.12f);
        RRs(CX, g_y, CW, 64, 12, 1.0f, g_pal->accent, 0.5f);
        Txt(L"ようこそ！使う機能を選んで「開始」を押してください。", CX + 18, g_y + 8, CW - 36, 26,
            g_fBody, g_pal->text, FL_L);
        Txt(L"ここで選んだ内容は、あとからいつでも変更できます。", CX + 18, g_y + 33, CW - 36, 22, g_fSmall, g_pal->sub,
            FL_L);
        CardEnd();
    }

    Section(L"機能");
    CardBegin(RH * 15);
    {
        RowText(0, RH, L"ドック", L"画面の端にアプリを並べて、ワンクリックで起動・切り替え", 150, TRUE);
        int t = RowTop(0, RH);
        Toggle(W_TG_DOCK, RightX(88) - 12 - 44, t + (RH - 24) / 2, g_dockOn, TRUE);
        Button(W_GOTO, PAGE_DOCK, RightX(88), t + (RH - 34) / 2, 88, 34, L"詳細設定", 0, TRUE);

        RowText(1, RH, L"ランチャー", L"ショートカットキーで開く、全画面のアプリ一覧", 150, TRUE);
        t = RowTop(1, RH);
        Toggle(W_TG_LN, RightX(88) - 12 - 44, t + (RH - 24) / 2, g_lnOn, TRUE);
        Button(W_GOTO, PAGE_LAUNCHER, RightX(88), t + (RH - 34) / 2, 88, 34, L"詳細設定", 0, TRUE);

        wchar_t d[64];
        _snwprintf(d, 64, L"デスクトップに置いている検索バー: %d 個", SearchBar_Count());
        d[63] = 0;
        RowText(2, RH, L"デスクトップ検索バー", d, 110, TRUE);
        t = RowTop(2, RH);
        Button(W_GOTO, PAGE_SEARCH, RightX(88), t + (RH - 34) / 2, 88, 34, L"詳細設定", 0, TRUE);

        _snwprintf(d, 64, L"デスクトップに置いている画像・GIF: %d 個", PhotoFrame_Count());
        d[63] = 0;
        RowText(3, RH, L"画像・GIF追加", d, 110, TRUE);
        t = RowTop(3, RH);
        Button(W_GOTO, PAGE_PHOTO, RightX(88), t + (RH - 34) / 2, 88, 34, L"詳細設定", 0, TRUE);

        RowText(4, RH, L"時計", L"デスクトップに置く、デジタル / アナログの時計", 150, TRUE);
        t = RowTop(4, RH);
        Toggle(W_TG_CLOCK, RightX(88) - 12 - 44, t + (RH - 24) / 2, Clock_Enabled(), TRUE);
        Button(W_GOTO, PAGE_CLOCK, RightX(88), t + (RH - 34) / 2, 88, 34, L"詳細設定", 0, TRUE);

        RowText(5, RH, L"天気", L"デスクトップに置く、天気と気温 (場所は選べます)", 150, TRUE);
        t = RowTop(5, RH);
        Toggle(W_TG_WEATHER, RightX(88) - 12 - 44, t + (RH - 24) / 2, Weather_Enabled(), TRUE);
        Button(W_GOTO, PAGE_WEATHER, RightX(88), t + (RH - 34) / 2, 88, 34, L"詳細設定", 0, TRUE);

        RowText(6, RH, L"壁紙（試験的）", L"オーロラ・星空などの内蔵アニメや、GIF を壁紙にする", 150, TRUE);
        t = RowTop(6, RH);
        Toggle(W_TG_WALL, RightX(88) - 12 - 44, t + (RH - 24) / 2, Wallpaper_Enabled(), TRUE);
        Button(W_GOTO, PAGE_WALLPAPER, RightX(88), t + (RH - 34) / 2, 88, 34, L"詳細設定", 0, TRUE);

        RowText(7, RH, L"システムモニタ", L"デスクトップに置く、CPU・メモリ・ディスク・通信速度の表示", 150, TRUE);
        t = RowTop(7, RH);
        Toggle(W_TG_SMON, RightX(88) - 12 - 44, t + (RH - 24) / 2, SysMon_Enabled(), TRUE);
        Button(W_GOTO, PAGE_SYSMON, RightX(88), t + (RH - 34) / 2, 88, 34, L"詳細設定", 0, TRUE);

        RowText(8, RH, L"メモ", L"デスクトップに置く、付箋のようなメモ帳 (ダブルクリックで書き込み)", 150, TRUE);
        t = RowTop(8, RH);
        Toggle(W_TG_MEMO, RightX(88) - 12 - 44, t + (RH - 24) / 2, Memo_Enabled(), TRUE);
        Button(W_GOTO, PAGE_MEMO, RightX(88), t + (RH - 34) / 2, 88, 34, L"詳細設定", 0, TRUE);

        RowText(9, RH, L"ビュー", L"デスクトップに置く、ファイルをまとめる枠 (Fences のようなフォルダー)", 150, TRUE);
        t = RowTop(9, RH);
        Toggle(W_TG_VF, RightX(88) - 12 - 44, t + (RH - 24) / 2, Viewfolder_Enabled(), TRUE);
        Button(W_GOTO, PAGE_VIEW, RightX(88), t + (RH - 34) / 2, 88, 34, L"詳細設定", 0, TRUE);

        RowText(10, RH, L"通貨レート", L"デスクトップに置く、ビットコインなど仮想通貨の価格とチャート", 150, TRUE);
        t = RowTop(10, RH);
        Toggle(W_TG_CC, RightX(88) - 12 - 44, t + (RH - 24) / 2, Currency_Enabled(), TRUE);
        Button(W_GOTO, PAGE_CURRENCY, RightX(88), t + (RH - 34) / 2, 88, 34, L"詳細設定", 0, TRUE);

        RowText(11, RH, L"ニュース", L"デスクトップに置く、最新ニュースの見出し一覧 (Google ニュース・BBC など)", 150, TRUE);
        t = RowTop(11, RH);
        Toggle(W_TG_NEWS, RightX(88) - 12 - 44, t + (RH - 24) / 2, News_Enabled(), TRUE);
        Button(W_GOTO, PAGE_NEWS, RightX(88), t + (RH - 34) / 2, 88, 34, L"詳細設定", 0, TRUE);

        RowText(12, RH, L"カレンダー", L"デスクトップに置く、月のカレンダー (日本の祝日つき)", 150, TRUE);
        t = RowTop(12, RH);
        Toggle(W_TG_CAL, RightX(88) - 12 - 44, t + (RH - 24) / 2, Calendar_Enabled(), TRUE);
        Button(W_GOTO, PAGE_CALENDAR, RightX(88), t + (RH - 34) / 2, 88, 34, L"詳細設定", 0, TRUE);

        RowText(13, RH, L"株価", L"デスクトップに置く、日本株・米国株や指数の価格とチャート", 150, TRUE);
        t = RowTop(13, RH);
        Toggle(W_TG_ST, RightX(88) - 12 - 44, t + (RH - 24) / 2, Stock_Enabled(), TRUE);
        Button(W_GOTO, PAGE_STOCK, RightX(88), t + (RH - 34) / 2, 88, 34, L"詳細設定", 0, TRUE);

        RowText(14, RH, L"GitHub", L"デスクトップに置く、公開リポジトリの概要とスター数", 150, FALSE);
        t = RowTop(14, RH);
        Toggle(W_TG_GITHUB, RightX(88) - 12 - 44, t + (RH - 24) / 2, FALSE, FALSE);
        Button(W_GOTO, PAGE_GITHUB, RightX(88), t + (RH - 34) / 2, 88, 34, L"詳細設定", 0, FALSE);
        StrikeText(g_fBody, CX + 18, t + 11 + 11, L"GitHub");
    }
    CardEnd();

    Section(L"外観");
    CardBegin(RH * 6);
    {
        static const wchar_t *const th[] = {L"自動", L"ライト", L"ダーク", L"オーロラ"};
        RowText(0, RH, L"テーマ", L"自動は Windows の設定に合わせます", 340, TRUE);
        Segmented(W_SEG_THEME, RightX(336), RowTop(0, RH) + (RH - 34) / 2, 336, th, 4, g_theme, TRUE);

        static const wchar_t *const ac[] = {L"青", L"緑"};
        BOOL accentOn = g_theme != THEME_AURORA;
        RowText(1, RH, L"アクセント", accentOn ? L"ボタン、トグル、選択表示などに使われます" : L"オーロラでは専用の色を使います",
                250, accentOn);
        Segmented(W_SEG_ACCENT, RightX(246), RowTop(1, RH) + (RH - 34) / 2, 246, ac, 2, g_accent, accentOn);

        static const wchar_t *const languages[] = {L"自動", L"日本語", L"English"};
        RowText(2, RH, L"言語", L"アプリの表示言語です。", 250, TRUE);
        Segmented(W_SEG_LANGUAGE, RightX(300), RowTop(2, RH) + (RH - 34) / 2, 300, languages, 3,
                  Locale_GetMode(), TRUE);

        static const wchar_t *const sharedThemes[] = {L"ネオン", L"オーロラ", L"ノワール", L"デフォルト"};
        RowText(3, RH, L"共通テーマ", L"テーマを一括適用します。デフォルトで標準デザインに戻します。", 315, TRUE);
        Segmented(W_SEG_COMMON_THEME, RightX(300), RowTop(3, RH) + (RH - 34) / 2, 300, sharedThemes, 4,
                  g_commonTheme, TRUE);

        BOOL unify = WidgetStyle_GetUnify();
        RowText(4, RH, L"角丸を統一", L"天気・時計・検索バーなどの角丸を同じ大きさにそろえます。四角のデザインはそのままです", 60, TRUE);
        Toggle(W_TG_CORNER, RightX(44), RowTop(4, RH) + (RH - 24) / 2, unify, TRUE);

        wchar_t lb[16];
        _snwprintf(lb, 16, L"%d px", WidgetStyle_GetCorner());
        RowText(5, RH, L"角丸の大きさ", L"0 で角のない四角、大きいほど丸くなります", 315, unify);
        Slider(W_SL_CORNER, RightX(290), RowTop(5, RH) + (RH - 32) / 2, 290, WidgetStyle_GetCorner(), lb, unify);
    }
    CardEnd();

    Section(L"システム");
    int rows = g_first ? 2 : 4;
    CardBegin(RH * rows);
    {
        RowText(0, RH, L"Windows の起動時に自動で開始", L"ログイン時に PromDock をバックグラウンドで起動します", 60, TRUE);
        Toggle(W_TG_AUTOSTART, RightX(44), RowTop(0, RH) + (RH - 24) / 2, g_autoStart, TRUE);

        RowText(1, RH, L"設定ファイルのフォルダ", L"PromDock.exe と同じ場所に、設定が保存されています", 110, TRUE);
        Button(W_BTN_OPENDIR, 0, RightX(100), RowTop(1, RH) + (RH - 34) / 2, 100, 34, L"フォルダを開く", 0, TRUE);

        if (!g_first)
        {
            RowText(2, RH, L"PromDock を終了", L"ドック・ランチャー・検索バー・画像・時計をすべて閉じます", 110, TRUE);
            Button(W_BTN_QUIT, 0, RightX(100), RowTop(2, RH) + (RH - 34) / 2, 100, 34, L"終了する", 2, TRUE);

            RowText(3, RH, L"PromDock の更新", L"最新版を確認して更新できます", 170, TRUE);
            Button(W_BTN_UPDATE_NOW, 0, RightX(120), RowTop(3, RH) + (RH - 34) / 2, 120, 34, L"更新する", 0, TRUE);
        }
    }
    CardEnd();
}

static void DiscordMark(int x, int y)
{
    if (g_sqCollect || !g_discordMark || !g_mem)
        return;

    HDC src = CreateCompatibleDC(g_mem);
    if (!src)
        return;
    HGDIOBJ old = SelectObject(src, g_discordMark);
    HRGN clip = CreateRectRgnIndirect(&g_clip);
    if (old && old != HGDI_ERROR && clip)
    {
        int dx = S(x), dy = DY(y);
        POINT oldOrg;
        int oldMode = SetStretchBltMode(g_mem, HALFTONE);
        BOOL haveOldOrg = SetBrushOrgEx(g_mem, 0, 0, &oldOrg);
        SelectClipRgn(g_mem, clip);
        StretchBlt(g_mem, dx, dy, S(x + 28) - dx, DY(y + 28) - dy, src, 0, 0, 256, 256, SRCCOPY);
        SelectClipRgn(g_mem, NULL);
        if (haveOldOrg)
            SetBrushOrgEx(g_mem, oldOrg.x, oldOrg.y, NULL);
        if (oldMode)
            SetStretchBltMode(g_mem, oldMode);
    }
    if (clip)
        DeleteObject(clip);
    if (old && old != HGDI_ERROR)
        SelectObject(src, old);
    DeleteDC(src);
}

static void PageAbout(void)
{
    Section(L"概要");
    CardBegin(RH * 2);
    {
        RowText(0, RH, L"バージョン", PROMDOCK_VERSION_W, 170, TRUE);
        RowText(1, RH, L"開発者", L"Gr3nja", 170, TRUE);
    }
    CardEnd();

    Section(L"アップデート");
    CardBegin(RH);
    {
        RowText(0, RH, L"更新", L"新しいバージョンを確認します", 180, TRUE);
        Button(W_BTN_ABOUT_UPDATE, 0, RightX(144), RowTop(0, RH) + (RH - 34) / 2, 144, 34, L"更新を確認", 0, TRUE);
    }
    CardEnd();

    Section(L"コミュニティ");
    CardBegin(RH);
    {
        RowText(0, RH, L"Discord サーバー", L"お知らせやコミュニティはこちら", 156, TRUE);
        int x = RightX(144), y = RowTop(0, RH) + (RH - 34) / 2;
        Button(W_BTN_ABOUT_DISCORD, 0, x, y, 144, 34, L"Discord", 3, TRUE);
        DiscordMark(x + 8, y + 3);
    }
    CardEnd();

    Section(L"ライセンス");
    CardBegin(RH);
    {
        RowText(0, RH, L"MIT License", L"Copyright (c) 2026 Gr3nja", 156, TRUE);
        Button(W_BTN_ABOUT_LICENSE, 0, RightX(144), RowTop(0, RH) + (RH - 34) / 2, 144, 34,
               L"ライセンス全文", 0, TRUE);
    }
    CardEnd();
}

static void PageDock(void)
{
    BOOL on = g_dockOn;
    Section(L"ドックの数 (最大3つ)");
    CardBegin(RH * 2);
    {
        static const wchar_t *const dk[] = {L"ドック1", L"ドック2", L"ドック3"};
        int nd = Dock_Count();
        if (nd > 3)
            nd = 3;
        RowText(0, RH, L"編集するドック", L"この下の設定は、選んだドックに適用されます。アイコン一覧は各ドックで独立しています", 90 * nd + 20, on);
        Segmented(W_SEG_DKSEL, RightX(90 * nd), RowTop(0, RH) + (RH - 34) / 2, 90 * nd, dk, nd, Dock_GetEdit(), on);

        RowText(1, RH, L"ドックの追加と削除", L"追加すると、まだ使っていない画面の端に空のドックが置かれます", 220, on);
        Button(W_BTN_DKDEL, 0, RightX(210), RowTop(1, RH) + (RH - 34) / 2, 100, 34, L"削除", 0, on && nd > 1);
        Button(W_BTN_DKADD, 0, RightX(100), RowTop(1, RH) + (RH - 34) / 2, 100, 34, L"追加", 0, on && nd < 3);
    }
    CardEnd();

    Section(L"表示");
    CardBegin(RH * 5);
    {
        static const wchar_t *const pos[] = {L"下", L"上", L"左", L"右"};
        static const wchar_t *const zo[] = {L"最前列", L"最奥"};
        RowText(0, RH, L"ドックを有効にする", L"オフにすると、ドックを非表示にします", 60, TRUE);
        Toggle(W_TG_DOCK, RightX(44), RowTop(0, RH) + (RH - 24) / 2, g_dockOn, TRUE);

        RowText(1, RH, L"表示位置", L"ドックを置く画面の端", 260, on);
        Segmented(W_SEG_EDGE, RightX(240), RowTop(1, RH) + (RH - 34) / 2, 240, pos, 4, Dock_GetEdge(), on);

        RowText(2, RH, L"端に沿った位置", L"中央に戻します。Ctrl + ドラッグで自由に動かせます", 110, on);
        Button(W_BTN_RESETPOS, 0, RightX(100), RowTop(2, RH) + (RH - 34) / 2, 100, 34, L"中央に戻す", 0, on);

        RowText(3, RH, L"重なり順", L"最前列: 常に他のウィンドウの手前 / 最奥: デスクトップの上・他のウィンドウの背面", 200, on);
        Segmented(W_SEG_DKZ, RightX(180), RowTop(3, RH) + (RH - 34) / 2, 180, zo, 2, Dock_GetZOrder(), on);

        { /* 表示するモニター: Windows の「ディスプレイ n」の番号。Ctrl + ドラッグで別のモニターへ動かしても切り替わります */
            static wchar_t monLb[4][24];
            static const wchar_t *monP[4];
            int mc = Dock_MonitorCount();
            if (mc > 4)
                mc = 4;
            for (int i = 0; i < mc; i++)
            {
                Dock_MonitorLabel(i, monLb[i], 24);
                monP[i] = monLb[i];
            }
            int mw = mc <= 1 ? 120 : (mc == 2 ? 240 : 80 * mc + (mc > 2 ? 40 : 0));
            RowText(4, RH, L"表示するモニター", mc > 1 ? L"ドックを表示するモニターを選びます (Windows の「ディスプレイ」の番号)" : L"モニターが1枚のときは切り替えられません", mw + 20, on && mc > 1);
            Segmented(W_SEG_DKMON, RightX(mw), RowTop(4, RH) + (RH - 34) / 2, mw, monP, mc, Dock_GetMonitor(), on && mc > 1);
        }
    }
    CardEnd();

    Section(L"動作");
    BOOL ah = Dock_GetAutoHide();
    CardBegin(RH * 3);
    {
        RowText(0, RH, L"自動的に隠す", L"マウスを離すと、画面の端へ隠れます", 60, on);
        Toggle(W_TG_AUTOHIDE, RightX(44), RowTop(0, RH) + (RH - 24) / 2, ah, on);

        wchar_t lb[24];
        int ms = Dock_GetHideMs();
        _snwprintf(lb, 24, L"%.1f 秒", ms / 1000.0f);
        lb[23] = 0;
        RowText(1, RH, L"隠れるまでの時間", L"マウスを離してから隠れるまでの待ち時間", 290, on && ah);
        Slider(W_SL_HIDEMS, RightX(280), RowTop(1, RH) + (RH - 32) / 2, 280, ms, lb, on && ah);

        RowText(2, RH, L"通知バッジ", L"アプリの未読数 (タイトルの「(3)」など) やタスクバーの点滅を、アイコンの右上に赤いバッジで表示します", 60, on);
        Toggle(W_TG_NOTICE, RightX(44), RowTop(2, RH) + (RH - 24) / 2, Notice_Enabled(), on);
    }
    CardEnd();

    Section(L"外観");
    CardBegin(RH * 5);
    {
        const wchar_t *tn[4];
        int tc = Dock_TypeCount();
        if (tc > 4)
            tc = 4;
        for (int i = 0; i < tc; i++)
            tn[i] = Dock_TypeName(i);
        RowText(0, RH, L"ドックの形", L"バー: 横長 / 半円: 端を中心に円弧状 / 全円: 端に接する円環状", 250, on);
        Segmented(W_SEG_DKTYPE, RightX(240), RowTop(0, RH) + (RH - 34) / 2, 240, tn, tc, Dock_GetType(), on);

        const wchar_t *dn[12];
        int dc = Dock_StyleCount();
        if (dc > 12)
            dc = 12;
        for (int i = 0; i < dc; i++)
            dn[i] = Dock_StyleName(i);
        RowText(1, RH, L"デザイン", L"バー・サークルのどちらにも適用されます", 466, on);
        Segmented(W_SEG_DKSTYLE, RightX(460), RowTop(1, RH) + (RH - 34) / 2, 460, dn, dc, Dock_GetStyle(), on);

        wchar_t lb[24];
        int v = Dock_GetIconSize();
        _snwprintf(lb, 24, L"%d px", v);
        lb[23] = 0;
        RowText(2, RH, L"アイコンのサイズ", L"ドックに並ぶアイコンの大きさ", 290, on);
        Slider(W_SL_ICON, RightX(280), RowTop(2, RH) + (RH - 32) / 2, 280, v, lb, on);

        v = Dock_GetZoom();
        _snwprintf(lb, 24, L"%d %%", v);
        lb[23] = 0;
        RowText(3, RH, L"ホバー時の拡大率", L"100% にすると拡大しません", 290, on);
        Slider(W_SL_ZOOM, RightX(280), RowTop(3, RH) + (RH - 32) / 2, 280, v, lb, on);

        v = Dock_GetOpacity();
        _snwprintf(lb, 24, L"%d %%", v);
        lb[23] = 0;
        RowText(4, RH, L"背景の濃さ", L"小さいほど背景が透けます", 290, on);
        Slider(W_SL_OPACITY, RightX(280), RowTop(4, RH) + (RH - 32) / 2, 280, v, lb, on);
    }
    CardEnd();
    WidgetFpsControl(WIDGET_FPS_DOCK, on);
    Hint(L"アプリの追加はファイルやフォルダをドックへドラッグ&ドロップ、削除はドックの外へドラッグするか右クリックから行います。");
}

static void PageLauncher(void)
{
    BOOL on = g_lnOn;
    Section(L"基本");
    CardBegin(RH * 2);
    {
        wchar_t kn[32];
        VkName(Launcher_GetHotkey(), kn, 32);
        RowText(0, RH, L"ランチャーを有効にする", L"オフにすると、ショートカットキーも無効になります", 60, TRUE);
        Toggle(W_TG_LN, RightX(44), RowTop(0, RH) + (RH - 24) / 2, g_lnOn, TRUE);

        RowText(1, RH, L"開閉のショートカットキー", L"どのアプリを使っていても、このキーで開閉できます", 150, on);
        Dropdown(W_DD_HOTKEY, RightX(140), RowTop(1, RH) + (RH - 34) / 2, 140, kn, on);
    }
    CardEnd();

    Section(L"表示方法");
    CardBegin(RH * 2);
    {
        static const wchar_t *const st[] = {L"通常", L"端に隠す"};
        static const wchar_t *const ed[] = {L"左", L"右", L"上", L"下"};
        RowText(0, RH, L"表示スタイル", L"端に隠すと、タブをクリックしてスライド表示", 250, on);
        Segmented(W_SEG_LNSTYLE, RightX(240), RowTop(0, RH) + (RH - 34) / 2, 240, st, 2, g_lnStyle, on);

        RowText(1, RH, L"タブを置く端", L"「端に隠す」を選んだときに使います", 260, on && g_lnStyle == 1);
        Segmented(W_SEG_LNEDGE, RightX(240), RowTop(1, RH) + (RH - 34) / 2, 240, ed, 4, g_lnEdge,
                  on && g_lnStyle == 1);
    }
    CardEnd();

    Section(L"デザイン");
    CardBegin(RH * 2);
    {
        RowText(0, RH, L"デザイン", L"ネオン・オーロラ・ノワールはドックと同じ配色です", 230, on);
        Dropdown(W_DD_LNDESIGN, RightX(220), RowTop(0, RH) + (RH - 34) / 2, 220, Launcher_DesignName(g_lnDesign), on);

        RowText(1, RH, L"このデザインの特徴", Launcher_DesignDesc(g_lnDesign), 0, on);
    }
    CardEnd();

    Section(L"グリッド");
    CardBegin(RH * 2);
    {
        int cols = Launcher_GetCols(), rows = Launcher_GetRows();
        wchar_t t[16];
        if (cols > 0)
            _snwprintf(t, 16, L"%d 列", cols);
        else
            wcscpy(t, L"自動");
        RowText(0, RH, L"列数", L"「自動」にすると画面の大きさに合わせます", 170, on);
        Stepper(W_STP_COLS, RightX(148), RowTop(0, RH) + (RH - 34) / 2, t, on, cols > 0, cols < 20);

        if (rows > 0)
            _snwprintf(t, 16, L"%d 行", rows);
        else
            wcscpy(t, L"自動");
        RowText(1, RH, L"行数", L"1 ページに並べる行数です", 170, on);
        Stepper(W_STP_ROWS, RightX(148), RowTop(1, RH) + (RH - 34) / 2, t, on, rows > 0, rows < 20);
    }
    CardEnd();
    WidgetFpsControl(WIDGET_FPS_LAUNCHER, on);
    Hint(L"アプリの追加・削除・並べ替えは、ランチャーを開いて右クリックメニューから行います。");
}

static void PageSearch(void)
{
    int n = SearchBar_Count();
    Section(L"検索バーを追加");
    CardBegin(RH * 3);
    {
        wchar_t t[96];
        SearchBar_BrowserLabel(g_sbBrowser, t, 96);
        RowText(0, RH, L"ブラウザ", L"検索結果を開くブラウザ", 230, TRUE);
        Dropdown(W_DD_BROWSER, RightX(220), RowTop(0, RH) + (RH - 34) / 2, 220, t, TRUE);

        RowText(1, RH, L"検索エンジン", L"検索に使うサービス", 230, TRUE);
        Dropdown(W_DD_ENGINE, RightX(220), RowTop(1, RH) + (RH - 34) / 2, 220, SearchBar_EngineName(g_sbEngine), TRUE);

        wchar_t d[48];
        _snwprintf(d, 48, L"追加済み %d / %d 個", n, SB_LIMIT);
        d[47] = 0;
        RowText(2, RH, L"この組み合わせで追加", d, 110, TRUE);
        Button(W_BTN_ADD, 0, RightX(100), RowTop(2, RH) + (RH - 34) / 2, 100, 34, L"追加", 1, n < SB_LIMIT);
    }
    CardEnd();

    Section(L"デザイン");
    CardBegin(RH);
    {
        RowText(0, RH, L"検索バーのデザイン", L"ネオン・オーロラ・ノワールはドックと同じ配色です。すべての検索バーに反映されます", 230, TRUE);
        Dropdown(W_DD_SBDESIGN, RightX(220), RowTop(0, RH) + (RH - 34) / 2, 220, SearchBar_DesignName(SearchBar_GetDesign()), TRUE);
    }
    CardEnd();

    Section(L"デスクトップにある検索バー");
    int lh = 60;
    CardBegin(n > 0 ? n * lh : 64);
    if (n == 0)
        Txt(L"検索バーはまだありません。上のフォームから追加できます。", CX, g_cardTop, CW, 64, g_fBody, g_pal->sub, FL_C);
    for (int i = 0; i < n; i++)
    {
        int top = g_cardTop + i * lh;
        wchar_t d[160];
        SearchBar_Describe(i, d, 160);
        if (i > 0)
            RR(CX + 18, top, CW - 36, 1, 0, g_pal->sep, 1.0f);
        RR(CX + 18, top + 16, 28, 28, 8, g_pal->accent, g_dark ? 0.28f : 0.14f);

        float mx = CX + 30.5f, my = (float)(top + 29.0f);
        Dot(mx, my, 5.2f, g_pal->accent, 1.0f);
        Dot(mx, my, 3.4f, Mix(g_pal->card, g_pal->accent, g_dark ? 0.28f : 0.14f), 1.0f);
        Ln(mx + 3.8f, my + 3.8f, mx + 7.5f, my + 7.5f, 1.8f, g_pal->accent, 1.0f);
        Txt(d, CX + 58, top, RightX(264) - (CX + 70), lh, g_fBody, g_pal->text, FL_L);
        Txt(L"重なり順", RightX(328), top, 60, lh, g_fSmall, g_pal->sub, FL_C);
        WidgetZOrderControl(WidgetZOrderControlId(WIDGET_ZORDER_SEARCH, i), RightX(260), top + (lh - 34) / 2,
                            SearchBar_GetZOrder(i), TRUE);
        Button(W_BTN_DEL, i, RightX(72), top + (lh - 32) / 2, 72, 32, L"削除", 2, TRUE);
    }
    CardEnd();

    Section(L"配置");
    CardBegin(RH);
    {
        BOOL mv = SearchBar_MoveMode();
        RowText(0, RH, L"検索バーの位置を動かす", mv ? L"移動中です。検索バーをドラッグして好きな場所へ置いてください" : L"オンにすると、検索バーをドラッグで移動できます",
                140, n > 0);
        Button(W_BTN_MOVE, 0, RightX(130), RowTop(0, RH) + (RH - 34) / 2, 130, 34, mv ? L"移動を終了" : L"移動を開始",
               mv ? 1 : 0, n > 0);
    }
    CardEnd();
    WidgetFpsControl(WIDGET_FPS_SEARCH, n > 0);
}

static void PicGlyph(float cx, float cy, uint32_t c)
{
    RRs((int)(cx - 9), (int)(cy - 8), 18, 16, 3, 1.6f, c, 1.0f);
    Dot(cx + 3.6f, cy - 3.2f, 1.9f, c, 1.0f);
    Ln(cx - 6.5f, cy + 4.5f, cx - 2.0f, cy - 0.5f, 1.6f, c, 1.0f);
    Ln(cx - 2.0f, cy - 0.5f, cx + 1.5f, cy + 3.5f, 1.6f, c, 1.0f);
    Ln(cx + 0.0f, cy + 2.0f, cx + 3.0f, cy - 0.5f, 1.6f, c, 1.0f);
    Ln(cx + 3.0f, cy - 0.5f, cx + 6.5f, cy + 4.5f, 1.6f, c, 1.0f);
}

static void PagePhoto(void)
{
    int n = PhotoFrame_Count(), lim = PhotoFrame_Limit();
    Section(L"画像・GIF を追加");
    CardBegin(RH * 2);
    {
        wchar_t lb[24];
        _snwprintf(lb, 24, L"%d px", g_pfNewSize);
        lb[23] = 0;
        RowText(0, RH, L"大きさ", L"長い辺の長さ (縦横比はそのまま)", 300, TRUE);
        Slider(W_SL_PFSIZE, RightX(290), RowTop(0, RH) + (RH - 32) / 2, 290, g_pfNewSize, lb, TRUE);

        wchar_t d[96];
        _snwprintf(d, 96, L"追加済み %d / %d 個  ·  PNG・JPEG・BMP・GIF など", n, lim);
        d[95] = 0;
        RowText(1, RH, L"画像・GIF を選んで追加", d, 140, TRUE);
        Button(W_BTN_PFADD, 0, RightX(130), RowTop(1, RH) + (RH - 34) / 2, 130, 34, L"ファイルを選ぶ", 1, n < lim);
    }
    CardEnd();

    Section(L"デスクトップにある画像・GIF");
    int lh = 80;
    CardBegin(n > 0 ? n * lh : 64);
    if (n == 0)
        Txt(L"画像はまだありません。上の「ファイルを選ぶ」から追加できます。", CX, g_cardTop, CW, 64, g_fBody, g_pal->sub, FL_C);
    for (int i = 0; i < n; i++)
    {
        int top = g_cardTop + i * lh;
        wchar_t nm[MAX_PATH], info[160];
        PhotoFrame_Name(i, nm, MAX_PATH);
        PhotoFrame_Info(i, info, 160);
        if (i > 0)
            RR(CX + 18, top, CW - 36, 1, 0, g_pal->sep, 1.0f);
        RR(CX + 18, top + 8, 28, 28, 8, g_pal->accent, g_dark ? 0.28f : 0.14f);
        PicGlyph(CX + 32.0f, top + 22.0f, g_pal->accent);

        int sx = CX + 58;
        int tw = CW - 70;
        Txt(nm, CX + 58, top + 8, tw, 24, g_fBody, g_pal->text, FL_L);
        Txt(info, CX + 58, top + 31, tw, 20, g_fSmall, g_pal->sub, FL_L);

        int sz = PhotoFrame_GetSize(i);
        wchar_t st[24];
        _snwprintf(st, 24, L"%d px", sz);
        st[23] = 0;
        StepperA(W_STP_PFSIZE, i * 2, sx, top + 44, st, TRUE, sz > 100, sz < 1200);
        WidgetZOrderControl(WidgetZOrderControlId(WIDGET_ZORDER_PHOTO, i), RightX(72 + 12 + 180), top + 44,
                            PhotoFrame_GetZOrder(i), TRUE);
        Button(W_BTN_PFDEL, i, RightX(72), top + 45, 72, 32, L"削除", 2, TRUE);
    }
    CardEnd();

    Section(L"配置");
    CardBegin(RH);
    {
        BOOL mv = PhotoFrame_Movable();
        RowText(0, RH, L"ドラッグで移動できるようにする",
                mv ? L"オフにすると、画像を誤って動かさなくなります" : L"オンにすると、画像をドラッグで好きな場所へ置けます", 60, TRUE);
        Toggle(W_TG_PFMOVE, RightX(44), RowTop(0, RH) + (RH - 24) / 2, mv, TRUE);
    }
    CardEnd();
    WidgetFpsControl(WIDGET_FPS_PHOTO, TRUE);
    Hint(L"デスクトップの画像を右クリックすると、大きさの変更や削除もできます。重なり順は画像ごとに設定できます (初期設定は最奥です)。");
}

static void ClockGlyph(float cx, float cy, uint32_t c, uint32_t bg)
{
    Dot(cx, cy, 9.0f, c, 1.0f);
    Dot(cx, cy, 7.2f, bg, 1.0f);
    Ln(cx, cy, cx, cy - 5.0f, 1.7f, c, 1.0f);
    Ln(cx, cy, cx + 3.6f, cy + 2.0f, 1.7f, c, 1.0f);
}

static void PageClock(void)
{
    BOOL on = Clock_Enabled();
    BOOL dig = Clock_GetStyle() == 0;
    Section(L"時計");
    CardBegin(RH);
    {
        RowText(0, RH, L"デスクトップに時計を表示", L"オンにすると、デスクトップに時計が現れます", 60, TRUE);
        Toggle(W_TG_CLOCK, RightX(44), RowTop(0, RH) + (RH - 24) / 2, on, TRUE);
    }
    CardEnd();

    Section(L"デザイン");
    CardBegin(RH * 7);
    {
        static const wchar_t *const st[] = {L"デジタル", L"アナログ"};
        RowText(0, RH, L"スタイル", L"数字で表示するか、文字盤と針で表示するか", 220, on);
        Segmented(W_SEG_CLSTYLE, RightX(210), RowTop(0, RH) + (RH - 34) / 2, 210, st, 2, Clock_GetStyle(), on);

        RowText(1, RH, L"デザイン", L"ネオン・オーロラ・ノワールはドックと同じ配色です", 230, on);
        Dropdown(W_DD_CLVAR, RightX(220), RowTop(1, RH) + (RH - 34) / 2, 220,
                 Clock_VariantName(Clock_GetStyle(), Clock_GetVariant()), on);

        RowText(2, RH, L"24時間表示",
                dig ? L"オフにすると、午前 / 午後 (AM / PM) の12時間表示になります" : L"アナログ時計では使いません", 60,
                on && dig);
        Toggle(W_TG_CL24, RightX(44), RowTop(2, RH) + (RH - 24) / 2, Clock_Get24h(), on && dig);

        RowText(3, RH, L"秒を表示", L"秒まで表示します (アナログでは秒針。縦並び・分小・7セグでは使いません)", 60, on);
        Toggle(W_TG_CLSEC, RightX(44), RowTop(3, RH) + (RH - 24) / 2, Clock_GetSeconds(), on);

        RowText(4, RH, L"日付を表示", L"月日と曜日を表示します (細字・7セグ・コンクリートでは使いません)", 60, on);
        Toggle(W_TG_CLDATE, RightX(44), RowTop(4, RH) + (RH - 24) / 2, Clock_GetDate(), on);

        wchar_t lb[16];
        _snwprintf(lb, 16, L"%d%%", Clock_GetSize());
        lb[15] = 0;
        RowText(5, RH, L"大きさ", L"時計全体の大きさ", 300, on);
        Slider(W_SL_CLSIZE, RightX(290), RowTop(5, RH) + (RH - 32) / 2, 290, Clock_GetSize(), lb, on);

        _snwprintf(lb, 16, L"%d%%", Clock_GetOpacity());
        lb[15] = 0;
        RowText(6, RH, L"背景の濃さ", L"背景のあるデザインで有効です (薄くすると透けます)", 300, on);
        Slider(W_SL_CLOPA, RightX(290), RowTop(6, RH) + (RH - 32) / 2, 290, Clock_GetOpacity(), lb, on);
    }
    CardEnd();

    Section(L"配置");
    CardBegin(RH * 3);
    {
        BOOL mv = Clock_Movable();
        RowText(0, RH, L"ドラッグで移動できるようにする",
                mv ? L"オフにすると、時計を誤って動かさなくなります" : L"オンにすると、時計をドラッグで好きな場所へ置けます", 60,
                TRUE);
        Toggle(W_TG_CLMOVE, RightX(44), RowTop(0, RH) + (RH - 24) / 2, mv, TRUE);

        RowText(1, RH, L"位置をリセット", L"時計を画面の右上に戻します", 140, on);
        Button(W_BTN_CLRESET, 0, RightX(130), RowTop(1, RH) + (RH - 34) / 2, 130, 34, L"右上に戻す", 0, on);
        WidgetZOrderRow(2, Clock_GetZOrder());
    }
    CardEnd();
    WidgetFpsControl(WIDGET_FPS_CLOCK, on);
    Hint(L"デスクトップの時計を右クリックしても、デザインの変更や非表示ができます。");
}

static void SysMonGlyph(float cx, float cy, uint32_t c, uint32_t bg)
{
    (void)bg;
    static const float hs[3] = {7.0f, 13.0f, 10.0f};
    for (int i = 0; i < 3; i++)
    {
        float x = cx - 8.0f + i * 6.0f;
        FillRRd(x * g_dpi, FY(0) + (cy + 8.0f - hs[i]) * g_dpi, (x + 4.0f) * g_dpi, FY(0) + (cy + 8.0f) * g_dpi,
                1.2f * g_dpi, c, 1.0f);
    }
}

static void PageSysMon(void)
{
    BOOL on = SysMon_Enabled();
    Section(L"システムモニタ");
    CardBegin(RH);
    {
        RowText(0, RH, L"デスクトップにシステムモニタを表示", L"オンにすると、CPU・メモリなどの使用状況がデスクトップに現れます", 60, TRUE);
        Toggle(W_TG_SMON, RightX(44), RowTop(0, RH) + (RH - 24) / 2, on, TRUE);
    }
    CardEnd();

    Section(L"デザイン");
    CardBegin(RH * 4);
    {
        static const wchar_t *const vd[] = {
            L"項目ごとに、横長の棒グラフで使用率を表示します",
            L"項目を横に並べて、円形のメーターで表示します",
            L"文字だけで、1行ずつ表示します",
            L"直近1分ほどの推移を、項目ごとの線グラフで表示します (ネットワークは受信・送信の2本線)",
            L"推移の線の下を塗りつぶした、エリアグラフで表示します",
            L"LED のような細かい区切りのメーターで表示します",
            L"半円のメーター (スピードメーター風) を横に並べて表示します",
            L"縦長の棒を横に並べて表示します",
            L"小さな丸い帯を横一列に並べて、コンパクトに表示します"};
        int var = SysMon_GetVariant();
        RowText(0, RH, L"デザイン", L"9種類から選べます", 230, on);
        Dropdown(W_DD_SMVAR, RightX(220), RowTop(0, RH) + (RH - 34) / 2, 220, SysMon_VariantName(var), on);

        RowText(1, RH, L"このデザインの表示内容", vd[ClampInt(var, 0, 8)], 0, on);

        wchar_t lb[16];
        _snwprintf(lb, 16, L"%d%%", SysMon_GetSize());
        lb[15] = 0;
        RowText(2, RH, L"大きさ", L"モニタ全体の大きさ", 300, on);
        Slider(W_SL_SMSIZE, RightX(290), RowTop(2, RH) + (RH - 32) / 2, 290, SysMon_GetSize(), lb, on);

        _snwprintf(lb, 16, L"%d%%", SysMon_GetOpacity());
        lb[15] = 0;
        RowText(3, RH, L"背景の濃さ", L"薄くすると透けます (ピルは1つずつの背景の濃さ)", 300, on);
        Slider(W_SL_SMOPA, RightX(290), RowTop(3, RH) + (RH - 32) / 2, 290, SysMon_GetOpacity(), lb, on);
    }
    CardEnd();

    Section(L"表示する項目");
    CardBegin(RH * 5);
    {
        RowText(0, RH, L"CPU", L"CPU の使用率", 60, on);
        Toggle(W_TG_SMCPU, RightX(44), RowTop(0, RH) + (RH - 24) / 2, SysMon_GetItem(0), on);
        RowText(1, RH, L"メモリ", L"メモリの使用率と使用量", 60, on);
        Toggle(W_TG_SMMEM, RightX(44), RowTop(1, RH) + (RH - 24) / 2, SysMon_GetItem(1), on);
        RowText(2, RH, L"ディスク", L"Windows があるドライブの使用率と空き容量", 60, on);
        Toggle(W_TG_SMDISK, RightX(44), RowTop(2, RH) + (RH - 24) / 2, SysMon_GetItem(2), on);
        RowText(3, RH, L"ネットワーク", L"受信 (↓) と送信 (↑) の速さ", 60, on);
        Toggle(W_TG_SMNET, RightX(44), RowTop(3, RH) + (RH - 24) / 2, SysMon_GetItem(3), on);

        static const wchar_t *const iv[] = {L"1秒", L"2秒", L"5秒"};
        RowText(4, RH, L"更新間隔", L"短いほど細かく動きますが、わずかに負荷が増えます", 260, on);
        Segmented(W_SEG_SMINT, RightX(180), RowTop(4, RH) + (RH - 34) / 2, 180, iv, 3, SysMon_GetInterval(), on);
    }
    CardEnd();

    Section(L"配置");
    CardBegin(RH * 3);
    {
        BOOL mv = SysMon_Movable();
        RowText(0, RH, L"ドラッグで移動できるようにする",
                mv ? L"オフにすると、モニタを誤って動かさなくなります" : L"オンにすると、モニタをドラッグで好きな場所へ置けます", 60,
                TRUE);
        Toggle(W_TG_SMMOVE, RightX(44), RowTop(0, RH) + (RH - 24) / 2, mv, TRUE);

        RowText(1, RH, L"位置をリセット", L"モニタを初期位置 (画面の右上) に戻します", 140, on);
        Button(W_BTN_SMRESET, 0, RightX(130), RowTop(1, RH) + (RH - 34) / 2, 130, 34, L"初期位置に戻す", 0, on);
        WidgetZOrderRow(2, SysMon_GetZOrder());
    }
    CardEnd();
    WidgetFpsControl(WIDGET_FPS_SYSMON, on);
    Hint(L"最後の1項目は消せません。デスクトップのモニタを右クリックしても、設定を変えられます。");
}

static void MemoGlyph(float cx, float cy, uint32_t c, uint32_t bg)
{
    (void)bg;
    RRs((int)(cx - 8), (int)(cy - 9), 16, 18, 3, 1.6f, c, 1.0f);
    Ln(cx - 4.0f, cy - 3.0f, cx + 4.0f, cy - 3.0f, 1.5f, c, 1.0f);
    Ln(cx - 4.0f, cy + 0.5f, cx + 4.0f, cy + 0.5f, 1.5f, c, 1.0f);
    Ln(cx - 4.0f, cy + 4.0f, cx + 1.0f, cy + 4.0f, 1.5f, c, 1.0f);
}

static void PageMemo(void)
{
    BOOL on = Memo_Enabled();
    Section(L"メモ");
    CardBegin(RH);
    {
        RowText(0, RH, L"デスクトップにメモを表示", L"オンにすると、付箋のようなメモ帳がデスクトップに現れます", 60, TRUE);
        Toggle(W_TG_MEMO, RightX(44), RowTop(0, RH) + (RH - 24) / 2, on, TRUE);
    }
    CardEnd();

    Section(L"内容");
    CardBegin(RH);
    {
        wchar_t d[96];
        int n = Memo_Length();
        if (n > 0)
            _snwprintf(d, 96, L"今のメモ: %d 文字 (本文は memo.txt に保存されます)", n);
        else
            _snwprintf(d, 96, L"まだ何も書かれていません");
        d[95] = 0;
        RowText(0, RH, L"メモを書く", d, 140, on);
        Button(W_BTN_MEMOEDIT, 0, RightX(130), RowTop(0, RH) + (RH - 34) / 2, 130, 34, L"メモを書く", 1, on);
    }
    CardEnd();

    Section(L"見た目");
    CardBegin(RH * 4);
    {
        int des = Memo_GetDesign();
        const wchar_t *const dl[4] = {Memo_DesignName(0), Memo_DesignName(1), Memo_DesignName(2), Memo_DesignName(3)};
        RowText(0, RH, L"デザイン", L"標準は付箋。ネオン・オーロラ・ノワールはドックと同じ配色です", 370, on);
        Segmented(W_SEG_MEMODES, RightX(360), RowTop(0, RH) + (RH - 34) / 2, 360, dl, 4, des, on);

        const wchar_t *const cl[5] = {Memo_ColorName(0), Memo_ColorName(1), Memo_ColorName(2), Memo_ColorName(3),
                                      Memo_ColorName(4)};
        RowText(1, RH, L"色", des == 0 ? L"メモの背景の色" : L"標準デザインのときに選べます", 370, on && des == 0);
        Segmented(W_SEG_MEMOCOL, RightX(360), RowTop(1, RH) + (RH - 34) / 2, 360, cl, 5, Memo_GetColor(),
                  on && des == 0);

        wchar_t lb[16];
        _snwprintf(lb, 16, L"%d%%", Memo_GetFontSize());
        lb[15] = 0;
        RowText(2, RH, L"文字の大きさ", L"メモの文字の大きさ", 300, on);
        Slider(W_SL_MEMOSIZE, RightX(290), RowTop(2, RH) + (RH - 32) / 2, 290, Memo_GetFontSize(), lb, on);

        _snwprintf(lb, 16, L"%d%%", Memo_GetOpacity());
        lb[15] = 0;
        RowText(3, RH, L"背景の濃さ", L"薄くすると透けます", 300, on);
        Slider(W_SL_MEMOOPA, RightX(290), RowTop(3, RH) + (RH - 32) / 2, 290, Memo_GetOpacity(), lb, on);
    }
    CardEnd();

    Section(L"配置");
    CardBegin(RH * 3);
    {
        BOOL mv = Memo_Movable();
        RowText(0, RH, L"ドラッグで移動・サイズ変更できるようにする",
                mv ? L"オフにすると、メモを誤って動かさなくなります"
                   : L"オンにすると、メモをドラッグで動かし、右下の角で大きさを変えられます",
                60, TRUE);
        Toggle(W_TG_MEMOMOVE, RightX(44), RowTop(0, RH) + (RH - 24) / 2, mv, TRUE);

        RowText(1, RH, L"位置をリセット", L"メモを初期位置 (画面の右下) に戻します", 140, on);
        Button(W_BTN_MEMORESET, 0, RightX(130), RowTop(1, RH) + (RH - 34) / 2, 130, 34, L"初期位置に戻す", 0, on);
        WidgetZOrderRow(2, Memo_GetZOrder());
    }
    CardEnd();
    WidgetFpsControl(WIDGET_FPS_MEMO, on);
    Hint(L"デスクトップのメモをダブルクリックすると書き込めます (外をクリックするか Esc で終わります)。メモを右クリックしても、色や大きさを変えられます。");
}

static void ViewGlyph(float cx, float cy, uint32_t c, uint32_t bg)
{
    (void)bg;
    RRs((int)(cx - 9), (int)(cy - 8), 18, 16, 3, 1.6f, c, 1.0f);
    Ln(cx - 9.0f, cy - 3.0f, cx + 9.0f, cy - 3.0f, 1.5f, c, 1.0f);
    Dot(cx - 4.5f, cy + 2.5f, 1.5f, c, 1.0f);
    Dot(cx, cy + 2.5f, 1.5f, c, 1.0f);
    Dot(cx + 4.5f, cy + 2.5f, 1.5f, c, 1.0f);
}

static void PageViewfolder(void)
{
    BOOL on = Viewfolder_Enabled();
    Section(L"ビュー");
    CardBegin(RH);
    {
        RowText(0, RH, L"デスクトップにビューを表示", L"オフにすると、作ったビューをすべて隠します (登録した内容は残ります)", 60,
                TRUE);
        Toggle(W_TG_VF, RightX(44), RowTop(0, RH) + (RH - 24) / 2, on, TRUE);
    }
    CardEnd();

    Section(L"ビューを追加");
    CardBegin(RH * 2);
    {
        RowText(0, RH, L"フォルダー", L"ファイルやフォルダーをドロップして登録する、空のビューを作ります", 200, TRUE);
        Button(W_BTN_VFNEW, 0, RightX(190), RowTop(0, RH) + (RH - 34) / 2, 190, 34, L"フォルダーを追加", 1, TRUE);

        RowText(1, RH, L"実際のフォルダーの表示", L"実在するフォルダーを選んで、その中身をそのまま表示するビューを作ります", 200, TRUE);
        Button(W_BTN_VFNEWFOLDER, 0, RightX(190), RowTop(1, RH) + (RH - 34) / 2, 190, 34, L"フォルダーを選んで表示", 0,
               TRUE);
    }
    CardEnd();

    Section(L"ビューの一覧");
    {
        int n = Viewfolder_Count();
        if (n == 0)
        {
            CardBegin(RH);
            RowText(0, RH, L"まだビューがありません", L"上のボタンか、Ctrl+Alt+V (マウスの位置に作成) で追加できます", 0, FALSE);
            CardEnd();
        }
        /* 1つのビューにつき1枚のカード (2行): 1行目 = 番号・名前・操作 / 2行目 = ピン留めと重なり順
           ビューごとにカードを分けて番号を付けることで、同じ名前のビューが並んでも見分けられる */
        for (int i = 0; i < n; i++)
        {
            wchar_t nm[64], dt[MAX_PATH + 32], num[16];
            Viewfolder_Name(i, nm, 64);
            Viewfolder_Detail(i, dt, MAX_PATH + 32);
            _snwprintf(num, 16, L"%d", i + 1);
            num[15] = 0;

            CardBegin(RH * 2);
            int top0 = RowTop(0, RH);

            /* 1行目: 番号バッジ + 名前 + 詳細 + 操作ボタン */
            RR(CX + 18, top0 + 16, 28, 28, 8, g_pal->accent, g_dark ? 0.28f : 0.14f);
            Txt(num, CX + 18, top0 + 16, 28, 28, g_fBody, g_pal->accent, FL_C);
            {
                int tw = RightX(200) - (CX + 58) - 8;
                Txt(nm, CX + 58, top0 + 11, tw, 22, g_fBody, g_pal->text, FL_L);
                Txt(dt, CX + 58, top0 + 33, tw, 20, g_fSmall, g_pal->sub, FL_L);
            }
            Button(W_BTN_VFREN, i, RightX(188), top0 + (RH - 34) / 2, 88, 34, L"名前を変更", 0, TRUE);
            Button(W_BTN_VFDEL, i, RightX(88), top0 + (RH - 34) / 2, 88, 34, L"削除", 0, TRUE);

            /* 2行目: 左に説明、右に「ピン留め [スイッチ]　重なり順 [最前列|最奥]」を横並びで配置 */
            int top1 = RowTop(1, RH);
            RowText(1, RH, L"表示設定", L"ピン留め: 移動と大きさの変更をロック (巻き上げは可) / 重なり順: 最前列=常に手前、最奥=他のウィンドウの背面", 400, TRUE);
            Txt(L"ピン留め", RightX(390), top1, 60, RH, g_fSmall, g_pal->sub, FL_C);
            ToggleA(W_TG_VFPIN, i, RightX(322), top1 + (RH - 24) / 2, Viewfolder_GetPinned(i), TRUE);
            Txt(L"重なり順", RightX(248), top1, 60, RH, g_fSmall, g_pal->sub, FL_C);
            WidgetZOrderControl(WidgetZOrderControlId(WIDGET_ZORDER_VIEW, i), RightX(180), top1 + (RH - 34) / 2,
                                Viewfolder_GetZOrder(i), TRUE);
            CardEnd();
            g_y -= 8; /* ビュー同士のカードは少し詰めて、ひとまとまりに見せる */
        }
        if (n > 0)
            g_y += 8;
    }

    Section(L"見た目");
    CardBegin(RH * 2);
    {
        const wchar_t *const dl[4] = {Viewfolder_DesignName(0), Viewfolder_DesignName(1), Viewfolder_DesignName(2),
                                      Viewfolder_DesignName(3)};
        RowText(0, RH, L"デザイン", L"ネオン・オーロラ・ノワールはドックと同じ配色です (すべてのビューに適用)", 370, on);
        Segmented(W_SEG_VFDES, RightX(360), RowTop(0, RH) + (RH - 34) / 2, 360, dl, 4, Viewfolder_GetDesign(), on);

        wchar_t lb[16];
        _snwprintf(lb, 16, L"%d%%", Viewfolder_GetOpacity());
        lb[15] = 0;
        RowText(1, RH, L"背景の濃さ", L"薄くすると透けます (すべてのビューに共通)", 300, on);
        Slider(W_SL_VFOPA, RightX(290), RowTop(1, RH) + (RH - 32) / 2, 290, Viewfolder_GetOpacity(), lb, on);
    }
    CardEnd();
    WidgetFpsControl(WIDGET_FPS_VIEW, on);
    Hint(L"ビューはタイトルバーのドラッグで移動、右下の角で大きさを変えられます。ダブルクリックで巻き上げ、右クリックで名前の変更・ピン留め・ビューごとのデザイン変更ができます。削除してもファイル自体は消えません。");
}

static void WeatherGlyph(float cx, float cy, uint32_t c, uint32_t bg)
{
    Dot(cx - 4.5f, cy - 4.5f, 3.6f, c, 1.0f);
    Ln(cx - 4.5f, cy - 10.5f, cx - 4.5f, cy - 8.8f, 1.5f, c, 1.0f);
    Ln(cx - 10.5f, cy - 4.5f, cx - 8.8f, cy - 4.5f, 1.5f, c, 1.0f);
    Ln(cx - 8.8f, cy - 8.8f, cx - 7.6f, cy - 7.6f, 1.5f, c, 1.0f);
    Dot(cx + 1.0f, cy + 1.0f, 6.0f, bg, 1.0f);
    Dot(cx - 1.5f, cy + 3.0f, 4.0f, c, 1.0f);
    Dot(cx + 2.5f, cy + 0.5f, 5.0f, c, 1.0f);
    Dot(cx + 7.0f, cy + 3.5f, 3.4f, c, 1.0f);
    Ln(cx - 1.5f, cy + 6.4f, cx + 7.0f, cy + 6.4f, 3.4f, c, 1.0f);
}

static void PageWeather(void)
{
    BOOL on = Weather_Enabled();
    int var = Weather_GetVariant();
    Section(L"天気");
    CardBegin(RH);
    {
        RowText(0, RH, L"デスクトップに天気を表示", L"オンにすると、デスクトップに天気と気温が現れます", 60, TRUE);
        Toggle(W_TG_WEATHER, RightX(44), RowTop(0, RH) + (RH - 24) / 2, on, TRUE);
    }
    CardEnd();

    Section(L"場所");
    CardBegin(RH * 2);
    {
        wchar_t lb[96];
        Weather_LocLabel(lb, 96);
        RowText(0, RH, L"場所", L"リストの最後で緯度・経度も指定できます", 250, TRUE);
        Dropdown(W_DD_WCITY, RightX(240), RowTop(0, RH) + (RH - 34) / 2, 240, lb, TRUE);

        double la, lo;
        Weather_GetLatLon(&la, &lo);
        wchar_t d[96];
        _snwprintf(d, 96, L"いまの場所: 緯度 %.4f  /  経度 %.4f", la, lo);
        d[95] = 0;
        RowText(1, RH, L"緯度・経度を入力", d, 140, TRUE);
        Button(W_BTN_WCOORD, 0, RightX(130), RowTop(1, RH) + (RH - 34) / 2, 130, 34, L"入力する…", 0, TRUE);
    }
    CardEnd();

    Section(L"デザイン");
    CardBegin(RH * 5);
    {
        static const wchar_t *const vd[] = {
            L"天気・気温・湿度・最高/最低気温を、カードにまとめて表示します",
            L"背景なしで、天気アイコンと大きな気温・場所・天気だけを表示します",
            L"いまの天気に加えて、今日から5日分の予報 (天気と最高/最低気温) を表示します",
            L"縦長のカードに、気温・天気・最高/最低・湿度・風を表示します",
            L"小さな丸い帯に、アイコンと気温・場所だけを表示します",
            L"いまの天気と、今日から5日分の予報を縦に並べて表示します",
            L"青い背景のカードに、天気・気温・湿度・最高/最低を表示します",
            L"背景なしで、大きな天気アイコンと気温・天気・場所を表示します",
            L"背景なしで、気温だけをとても大きく表示します"};
        static const wchar_t *const un[] = {L"℃", L"℉"};
        RowText(0, RH, L"デザイン", L"デザインごとに表示される内容が変わります", 230, on);
        Dropdown(W_DD_WVAR, RightX(220), RowTop(0, RH) + (RH - 34) / 2, 220, Weather_VariantName(var), on);

        RowText(1, RH, L"このデザインの表示内容", vd[ClampInt(var, 0, 8)], 0, on);

        RowText(2, RH, L"気温の単位", L"摂氏 (℃) か華氏 (℉) か", 150, on);
        Segmented(W_SEG_WUNIT, RightX(140), RowTop(2, RH) + (RH - 34) / 2, 140, un, 2, Weather_GetUnit(), on);

        wchar_t lb[16];
        _snwprintf(lb, 16, L"%d%%", Weather_GetSize());
        lb[15] = 0;
        RowText(3, RH, L"大きさ", L"天気ウィジェット全体の大きさ", 300, on);
        Slider(W_SL_WSIZE, RightX(290), RowTop(3, RH) + (RH - 32) / 2, 290, Weather_GetSize(), lb, on);

        _snwprintf(lb, 16, L"%d%%", Weather_GetOpacity());
        lb[15] = 0;
        RowText(4, RH, L"背景の濃さ", L"背景があるデザインで有効です", 300, on);
        Slider(W_SL_WOPA, RightX(290), RowTop(4, RH) + (RH - 32) / 2, 290, Weather_GetOpacity(), lb, on);
    }
    CardEnd();

    Section(L"更新");
    CardBegin(RH);
    {
        wchar_t st[96];
        Weather_Status(st, 96);
        RowText(0, RH, L"天気データ", st, 140, on);
        Button(W_BTN_WREFRESH, 0, RightX(130), RowTop(0, RH) + (RH - 34) / 2, 130, 34, L"今すぐ更新", 0, on);
    }
    CardEnd();

    Section(L"配置");
    CardBegin(RH * 3);
    {
        BOOL mv = Weather_Movable();
        RowText(0, RH, L"ドラッグで移動できるようにする",
                mv ? L"オフにすると、天気を誤って動かさなくなります" : L"オンにすると、天気をドラッグで好きな場所へ置けます", 60,
                TRUE);
        Toggle(W_TG_WMOVE, RightX(44), RowTop(0, RH) + (RH - 24) / 2, mv, TRUE);

        RowText(1, RH, L"位置をリセット", L"天気を画面の左上に戻します", 140, on);
        Button(W_BTN_WRESET, 0, RightX(130), RowTop(1, RH) + (RH - 34) / 2, 130, 34, L"左上に戻す", 0, on);
        WidgetZOrderRow(2, Weather_GetZOrder());
    }
    CardEnd();
    WidgetFpsControl(WIDGET_FPS_WEATHER, on);
    Hint(L"天気は Open-Meteo (open-meteo.com) からインターネット経由で取得し、30分ごとに更新します。デスクトップの天気を右クリックしても、デザイン・場所・単位を変えられます。");
}

static void CurrencyGlyph(float cx, float cy, uint32_t c, uint32_t bg)
{
    Dot(cx, cy, 9.5f, c, 1.0f);
    Dot(cx, cy, 7.9f, bg, 1.0f);
    Ln(cx - 3.6f, cy - 4.6f, cx, cy + 0.4f, 1.7f, c, 1.0f);
    Ln(cx + 3.6f, cy - 4.6f, cx, cy + 0.4f, 1.7f, c, 1.0f);
    Ln(cx, cy + 0.4f, cx, cy + 5.2f, 1.7f, c, 1.0f);
    Ln(cx - 3.4f, cy + 1.2f, cx + 3.4f, cy + 1.2f, 1.4f, c, 1.0f);
    Ln(cx - 3.4f, cy + 3.4f, cx + 3.4f, cy + 3.4f, 1.4f, c, 1.0f);
}

static void PageCurrency(void)
{
    BOOL master = Currency_Enabled();
    BOOL on = master && Currency_WidgetOn();
    int var = Currency_GetVariant();
    int nw = Currency_WidgetCount(), sel = Currency_GetSelected();
    Section(L"通貨レート");
    CardBegin(RH);
    {
        RowText(0, RH, L"デスクトップに通貨レートを表示", L"オンにすると、仮想通貨の価格と値動きがデスクトップに現れます (全ウィジェットまとめて)", 60, TRUE);
        Toggle(W_TG_CC, RightX(44), RowTop(0, RH) + (RH - 24) / 2, master, TRUE);
    }
    CardEnd();

    Section(L"ウィジェット (最大8個を同時に表示)");
    CardBegin(RH * 3);
    {
        static const wchar_t *const wl[8] = {L"1", L"2", L"3", L"4", L"5", L"6", L"7", L"8"};
        int sw = nw * 52;
        RowText(0, RH, L"編集するウィジェット", L"番号を選ぶと、下の設定がそのウィジェットだけに効きます (右クリックしたウィジェットも選ばれます)", sw + 10, master);
        Segmented(W_SEG_CCWSEL, RightX(sw), RowTop(0, RH) + (RH - 34) / 2, sw, wl, nw, sel, master);

        wchar_t d[96];
        _snwprintf(d, 96, L"ウィジェット %d を、デスクトップに出す / 消す", sel + 1);
        d[95] = 0;
        RowText(1, RH, L"このウィジェットを表示", d, 60, master);
        Toggle(W_TG_CCWON, RightX(44), RowTop(1, RH) + (RH - 24) / 2, Currency_WidgetOn(), master);

        _snwprintf(d, 96, L"いま %d 個 / 最大 8 個。「追加」は編集中のウィジェットを複製します", nw);
        d[95] = 0;
        RowText(2, RH, L"ウィジェットの数", d, 220, master);
        Button(W_BTN_CCWDEL, 0, RightX(100), RowTop(2, RH) + (RH - 34) / 2, 100, 34, L"削除", 0, master && nw > 1);
        Button(W_BTN_CCWADD, 0, RightX(100) - 110, RowTop(2, RH) + (RH - 34) / 2, 100, 34, L"追加", 0, master && nw < 8);
    }
    CardEnd();

    wchar_t sh[64];
    _snwprintf(sh, 64, L"デザイン (ウィジェット %d)", sel + 1);
    sh[63] = 0;
    Section(sh);
    CardBegin(RH * 6);
    {
        static const wchar_t *const vd[] = {
            L"メイン通貨1つの価格・増減率・選んだ期間のチャートを、カードにまとめて表示します",
            L"選んだ通貨 (最大5つ) の価格と増減率を、縦のリストで表示します",
            L"リストに加えて、通貨ごとに選んだ期間の小さなチャートを表示します (最大5つ)",
            L"メイン通貨1つの選んだ期間のチャートと、24時間の高値/安値を大きく表示します",
            L"選んだ通貨 (最大4つ) を、横一列に並べて表示します",
            L"メイン通貨1つの価格と増減率だけを、小さな帯で表示します",
            L"背景なしで、メイン通貨1つの価格を大きく表示します",
            L"背景なしで、選んだ通貨 (最大6つ) を並べて表示します"};
        RowText(0, RH, L"デザイン", L"8種類から選べます", 270, on);
        Dropdown(W_DD_CCVAR, RightX(260), RowTop(0, RH) + (RH - 34) / 2, 260, Currency_VariantName(var), on);

        RowText(1, RH, L"このデザインの表示内容", vd[ClampInt(var, 0, 7)], 0, on);

        BOOL themed = var <= 5;
        static const wchar_t *const th[4] = {L"スタンダード", L"ネオン", L"オーロラ", L"ノワール"};
        RowText(2, RH, L"テーマ (背景の配色)", themed ? L"背景があるデザインに適用されます" : L"このデザインは背景がないため、テーマは使いません", 400, on);
        Segmented(W_SEG_CCTHEME, RightX(390), RowTop(2, RH) + (RH - 34) / 2, 390, th, 4, Currency_GetTheme(), on && themed);

        static const wchar_t *const rg[6] = {L"1日", L"7日", L"1か月", L"1年", L"5年", L"全期間"};
        RowText(3, RH, L"チャートの期間", L"カード・ウォッチ・チャート(大)で使います", 480, on);
        Segmented(W_SEG_CCRANGE, RightX(470), RowTop(3, RH) + (RH - 34) / 2, 470, rg, 6, Currency_GetRange(), on);

        wchar_t lb[16];
        _snwprintf(lb, 16, L"%d%%", Currency_GetSize());
        lb[15] = 0;
        RowText(4, RH, L"大きさ", L"レートウィジェット全体の大きさ", 300, on);
        Slider(W_SL_CCSIZE, RightX(290), RowTop(4, RH) + (RH - 32) / 2, 290, Currency_GetSize(), lb, on);

        _snwprintf(lb, 16, L"%d%%", Currency_GetOpacity());
        lb[15] = 0;
        RowText(5, RH, L"背景の濃さ", L"背景があるデザインで有効です (薄くすると透けます)", 300, on);
        Slider(W_SL_CCOPA, RightX(290), RowTop(5, RH) + (RH - 32) / 2, 290, Currency_GetOpacity(), lb, on);
    }
    CardEnd();

    Section(L"表示内容");
    CardBegin(RH * 3);
    {
        static const wchar_t *const vs[2] = {L"円 (JPY)", L"ドル (USD)"};
        RowText(0, RH, L"換算先", L"価格を円とドルのどちらで表示するか (全ウィジェット共通)", 250, on);
        Segmented(W_SEG_CCVS, RightX(240), RowTop(0, RH) + (RH - 34) / 2, 240, vs, 2, Currency_GetVs(), on);

        static const wchar_t *const ud[2] = {L"上昇=緑 下降=赤", L"上昇=赤 下降=緑"};
        RowText(1, RH, L"上昇・下降の色", L"日本の株式アプリのように、上昇を赤にもできます", 360, on);
        Segmented(W_SEG_CCUD, RightX(340), RowTop(1, RH) + (RH - 34) / 2, 340, ud, 2, Currency_GetUpDown(), on);

        int mi = Currency_GetMain();
        wchar_t lb[64];
        _snwprintf(lb, 64, L"%s  %s", Currency_CoinName(mi), Currency_CoinFullName(mi));
        lb[63] = 0;
        RowText(2, RH, L"メイン通貨", L"カード・チャート・ミニ・細字など、1通貨だけ見せるデザインで表示します", 250, on);
        Dropdown(W_DD_CCMAIN, RightX(240), RowTop(2, RH) + (RH - 34) / 2, 240, lb, on);
    }
    CardEnd();

    Section(L"通貨の追加");
    CardBegin(RH);
    {
        wchar_t d[96];
        _snwprintf(d, 96, L"CoinGecko に載っている通貨を検索して、一覧に加えます (いま %d 通貨 / 最大 30)", Currency_CoinCount());
        d[95] = 0;
        RowText(0, RH, L"通貨を検索して追加", d, 150, TRUE);
        Button(W_BTN_CCSEARCH, 0, RightX(130), RowTop(0, RH) + (RH - 34) / 2, 130, 34, L"検索して追加…", 0, TRUE);
    }
    CardEnd();

    Section(L"表示する通貨 (複数表示のデザイン)");
    int nc = Currency_CoinCount();
    CardBegin(RH * nc);
    {
        for (int i = 0; i < nc; i++)
        {
            wchar_t t[64];
            _snwprintf(t, 64, L"%s  %s", Currency_CoinName(i), Currency_CoinFullName(i));
            t[63] = 0;
            BOOL cu = Currency_CoinIsCustom(i);
            RowText(i, RH, t, i == Currency_GetMain() ? L"メイン通貨でもあります" : (cu ? L"検索して追加した通貨" : L""), cu ? 150 : 60, on);
            ToggleA(W_TG_CCOIN, i, RightX(44), RowTop(i, RH) + (RH - 24) / 2, Currency_CoinSelected(i), on);
            if (cu)
                Button(W_BTN_CCDEL, i, RightX(44) - 12 - 76, RowTop(i, RH) + (RH - 32) / 2, 76, 32, L"削除", 0, TRUE);
        }
    }
    CardEnd();
    Hint(L"何も選ばないときは、メイン通貨だけを表示します。リストやボードなどは、一覧の上から順に、最大件数まで並びます。追加した通貨は「削除」で一覧から外せます (標準の12通貨は外せません)。");

    Section(L"更新");
    CardBegin(RH);
    {
        wchar_t st[96];
        Currency_Status(st, 96);
        RowText(0, RH, L"レートデータ", st, 140, on);
        Button(W_BTN_CCREFRESH, 0, RightX(130), RowTop(0, RH) + (RH - 34) / 2, 130, 34, L"今すぐ更新", 0, on);
    }
    CardEnd();

    Section(L"配置");
    CardBegin(RH * 3);
    {
        BOOL mv = Currency_Movable();
        RowText(0, RH, L"ドラッグで移動できるようにする",
                mv ? L"オフにすると、レートを誤って動かさなくなります" : L"オンにすると、レートをドラッグで好きな場所へ置けます", 60,
                TRUE);
        Toggle(W_TG_CCMOVE, RightX(44), RowTop(0, RH) + (RH - 24) / 2, mv, TRUE);

        RowText(1, RH, L"位置をリセット", L"編集中のウィジェットを初期位置 (画面の右下) に戻します", 140, on);
        Button(W_BTN_CCRESET, 0, RightX(130), RowTop(1, RH) + (RH - 34) / 2, 130, 34, L"初期位置に戻す", 0, on);
        WidgetZOrderRow(2, Currency_GetZOrder(sel));
    }
    CardEnd();
    WidgetFpsControl(WIDGET_FPS_CURRENCY, on);
    Hint(L"レートは CoinGecko (coingecko.com) から、5年・全期間のチャートは CryptoCompare から、インターネット経由で取得します (価格は5分ごとに更新。1か月以上のチャートは古くなったときだけ取り直します) (無料枠の制限があるため、手動更新は15秒に1回まで)。表示は情報提供のみで、投資の助言ではありません。デスクトップのレートを右クリックしても設定を変えられます。");
}

static void StockGlyph(float cx, float cy, uint32_t c)
{
    Ln(cx - 8, cy - 7, cx - 8, cy + 7, 1.6f, c, 1.0f);
    Ln(cx - 8, cy + 7, cx + 8, cy + 7, 1.6f, c, 1.0f);
    Ln(cx - 5, cy + 3, cx - 1, cy - 2, 1.8f, c, 1.0f);
    Ln(cx - 1, cy - 2, cx + 2, cy + 1, 1.8f, c, 1.0f);
    Ln(cx + 2, cy + 1, cx + 7, cy - 6, 1.8f, c, 1.0f);
}

static void PageStock(void)
{
    BOOL master = Stock_Enabled();
    BOOL on = master && Stock_WidgetOn();
    int var = Stock_GetVariant();
    int nw = Stock_WidgetCount(), sel = Stock_GetSelected();
    Section(L"株価");
    CardBegin(RH);
    {
        RowText(0, RH, L"デスクトップに株価を表示", L"オンにすると、株価と値動きがデスクトップに現れます (全ウィジェットまとめて)", 60, TRUE);
        Toggle(W_TG_ST, RightX(44), RowTop(0, RH) + (RH - 24) / 2, master, TRUE);
    }
    CardEnd();

    Section(L"ウィジェット (最大8個を同時に表示)");
    CardBegin(RH * 3);
    {
        static const wchar_t *const wl[8] = {L"1", L"2", L"3", L"4", L"5", L"6", L"7", L"8"};
        int sw = nw * 52;
        RowText(0, RH, L"編集するウィジェット", L"番号を選ぶと、下の設定がそのウィジェットだけに効きます (右クリックしたウィジェットも選ばれます)", sw + 10, master);
        Segmented(W_SEG_STWSEL, RightX(sw), RowTop(0, RH) + (RH - 34) / 2, sw, wl, nw, sel, master);

        wchar_t d[96];
        _snwprintf(d, 96, L"ウィジェット %d を、デスクトップに出す / 消す", sel + 1);
        d[95] = 0;
        RowText(1, RH, L"このウィジェットを表示", d, 60, master);
        Toggle(W_TG_STWON, RightX(44), RowTop(1, RH) + (RH - 24) / 2, Stock_WidgetOn(), master);

        _snwprintf(d, 96, L"いま %d 個 / 最大 8 個。「追加」は編集中のウィジェットを複製します", nw);
        d[95] = 0;
        RowText(2, RH, L"ウィジェットの数", d, 220, master);
        Button(W_BTN_STWDEL, 0, RightX(100), RowTop(2, RH) + (RH - 34) / 2, 100, 34, L"削除", 0, master && nw > 1);
        Button(W_BTN_STWADD, 0, RightX(100) - 110, RowTop(2, RH) + (RH - 34) / 2, 100, 34, L"追加", 0, master && nw < 8);
    }
    CardEnd();

    wchar_t sh[64];
    _snwprintf(sh, 64, L"デザイン (ウィジェット %d)", sel + 1);
    sh[63] = 0;
    Section(sh);
    CardBegin(RH * 6);
    {
        static const wchar_t *const vd[] = {
            L"メイン銘柄1つの価格・増減率・選んだ期間のチャートを、カードにまとめて表示します",
            L"選んだ銘柄 (最大5つ) の価格と増減率を、縦のリストで表示します",
            L"リストに加えて、銘柄ごとに選んだ期間の小さなチャートを表示します (最大5つ)",
            L"メイン銘柄1つの選んだ期間のチャートと、当日の高値/安値を大きく表示します",
            L"選んだ銘柄 (最大4つ) を、横一列に並べて表示します",
            L"メイン銘柄1つの価格と増減率だけを、小さな帯で表示します",
            L"背景なしで、メイン銘柄1つの価格を大きく表示します",
            L"背景なしで、選んだ銘柄 (最大6つ) を並べて表示します"};
        RowText(0, RH, L"デザイン", L"8種類から選べます", 270, on);
        Dropdown(W_DD_STVAR, RightX(260), RowTop(0, RH) + (RH - 34) / 2, 260, Stock_VariantName(var), on);

        RowText(1, RH, L"このデザインの表示内容", vd[ClampInt(var, 0, 7)], 0, on);

        BOOL themed = var <= 5;
        static const wchar_t *const th[4] = {L"スタンダード", L"ネオン", L"オーロラ", L"ノワール"};
        RowText(2, RH, L"テーマ (背景の配色)", themed ? L"背景があるデザインに適用されます" : L"このデザインは背景がないため、テーマは使いません", 400, on);
        Segmented(W_SEG_STTHEME, RightX(390), RowTop(2, RH) + (RH - 34) / 2, 390, th, 4, Stock_GetTheme(), on && themed);

        static const wchar_t *const rg[6] = {L"1日", L"5日", L"1か月", L"1年", L"5年", L"全期間"};
        RowText(3, RH, L"チャートの期間", L"カード・ウォッチ・チャート(大)で使います", 480, on);
        Segmented(W_SEG_STRANGE, RightX(470), RowTop(3, RH) + (RH - 34) / 2, 470, rg, 6, Stock_GetRange(), on);

        wchar_t lb[16];
        _snwprintf(lb, 16, L"%d%%", Stock_GetSize());
        lb[15] = 0;
        RowText(4, RH, L"大きさ", L"株価ウィジェット全体の大きさ", 300, on);
        Slider(W_SL_STSIZE, RightX(290), RowTop(4, RH) + (RH - 32) / 2, 290, Stock_GetSize(), lb, on);

        _snwprintf(lb, 16, L"%d%%", Stock_GetOpacity());
        lb[15] = 0;
        RowText(5, RH, L"背景の濃さ", L"背景があるデザインで有効です (薄くすると透けます)", 300, on);
        Slider(W_SL_STOPA, RightX(290), RowTop(5, RH) + (RH - 32) / 2, 290, Stock_GetOpacity(), lb, on);
    }
    CardEnd();

    Section(L"表示内容");
    CardBegin(RH * 2);
    {
        static const wchar_t *const ud[2] = {L"上昇=緑 下降=赤", L"上昇=赤 下降=緑"};
        RowText(0, RH, L"上昇・下降の色", L"日本の株式アプリのように、上昇を赤にもできます", 360, on);
        Segmented(W_SEG_STUD, RightX(340), RowTop(0, RH) + (RH - 34) / 2, 340, ud, 2, Stock_GetUpDown(), on);

        int mi = Stock_GetMain();
        wchar_t lb[64];
        _snwprintf(lb, 64, L"%s  %s", Stock_SymName(mi), Stock_SymFullName(mi));
        lb[63] = 0;
        RowText(1, RH, L"メイン銘柄", L"カード・チャート・ミニ・細字など、1銘柄だけ見せるデザインで表示します", 250, on);
        Dropdown(W_DD_STMAIN, RightX(240), RowTop(1, RH) + (RH - 34) / 2, 240, lb, on);
    }
    CardEnd();

    Section(L"銘柄の追加");
    CardBegin(RH);
    {
        wchar_t d[96];
        _snwprintf(d, 96, L"証券コードや会社名で検索して、一覧に加えます (いま %d 銘柄 / 最大 30)", Stock_SymCount());
        d[95] = 0;
        RowText(0, RH, L"銘柄を検索して追加", d, 150, TRUE);
        Button(W_BTN_STSEARCH, 0, RightX(130), RowTop(0, RH) + (RH - 34) / 2, 130, 34, L"検索して追加…", 0, TRUE);
    }
    CardEnd();

    Section(L"表示する銘柄 (複数表示のデザイン)");
    int nc = Stock_SymCount();
    CardBegin(RH * nc);
    {
        for (int i = 0; i < nc; i++)
        {
            wchar_t t[64];
            _snwprintf(t, 64, L"%s  %s", Stock_SymName(i), Stock_SymFullName(i));
            t[63] = 0;
            BOOL cu = Stock_SymIsCustom(i);
            RowText(i, RH, t, i == Stock_GetMain() ? L"メイン銘柄でもあります" : (cu ? L"検索して追加した銘柄" : L""), cu ? 150 : 60, on);
            ToggleA(W_TG_STSYM, i, RightX(44), RowTop(i, RH) + (RH - 24) / 2, Stock_SymSelected(i), on);
            if (cu)
                Button(W_BTN_STDEL, i, RightX(44) - 12 - 76, RowTop(i, RH) + (RH - 32) / 2, 76, 32, L"削除", 0, TRUE);
        }
    }
    CardEnd();
    Hint(L"何も選ばないときは、メイン銘柄だけを表示します。リストやボードなどは、一覧の上から順に、最大件数まで並びます。追加した銘柄は「削除」で一覧から外せます (標準の12銘柄は外せません)。");

    Section(L"更新");
    CardBegin(RH);
    {
        wchar_t st[96];
        Stock_Status(st, 96);
        RowText(0, RH, L"株価データ", st, 140, on);
        Button(W_BTN_STREFRESH, 0, RightX(130), RowTop(0, RH) + (RH - 34) / 2, 130, 34, L"今すぐ更新", 0, on);
    }
    CardEnd();

    Section(L"配置");
    CardBegin(RH * 3);
    {
        BOOL mv = Stock_Movable();
        RowText(0, RH, L"ドラッグで移動できるようにする",
                mv ? L"オフにすると、株価を誤って動かさなくなります" : L"オンにすると、株価をドラッグで好きな場所へ置けます", 60,
                TRUE);
        Toggle(W_TG_STMOVE, RightX(44), RowTop(0, RH) + (RH - 24) / 2, mv, TRUE);

        RowText(1, RH, L"位置をリセット", L"編集中のウィジェットを初期位置 (画面の左下) に戻します", 140, on);
        Button(W_BTN_STRESET, 0, RightX(130), RowTop(1, RH) + (RH - 34) / 2, 130, 34, L"初期位置に戻す", 0, on);
        WidgetZOrderRow(2, Stock_GetZOrder(sel));
    }
    CardEnd();
    WidgetFpsControl(WIDGET_FPS_STOCK, on);
    Hint(L"株価は Yahoo Finance からインターネット経由で取得し、5分ごとに更新します (手動更新は15秒に1回まで)。公式の API ではないため取得できなくなることがあり、遅れのある値の場合もあります。価格は各銘柄の取引通貨で表示します。情報提供のみで、投資の助言ではありません。");
}

static void WallpaperGlyph(float cx, float cy, uint32_t c, uint32_t bg)
{
    Dot(cx, cy - 1.0f, 9.0f, c, 1.0f);
    Dot(cx, cy - 1.0f, 7.4f, bg, 1.0f);
    Ln(cx - 5.0f, cy + 1.0f, cx - 2.0f, cy - 2.5f, 1.6f, c, 1.0f);
    Ln(cx - 2.0f, cy - 2.5f, cx + 1.5f, cy + 1.0f, 1.6f, c, 1.0f);
    Ln(cx + 1.5f, cy + 1.0f, cx + 5.0f, cy - 2.0f, 1.6f, c, 1.0f);
}

static void PageWallpaper(void)
{
    BOOL on = Wallpaper_Enabled();
    int kind = Wallpaper_GetKind();
    Section(L"壁紙（試験的）");
    CardBegin(RH);
    {
        RowText(0, RH, L"壁紙（試験的）を使う", L"初期状態はオフです。選択は次回起動にも引き継がれます。", 60, TRUE);
        Toggle(W_TG_WALL, RightX(44), RowTop(0, RH) + (RH - 24) / 2, on, TRUE);
    }
    CardEnd();

    Section(L"種類");
    CardBegin(RH * 3);
    {
        wchar_t d[MAX_PATH + 16];
        RowText(0, RH, L"壁紙の種類", L"内蔵アニメ・画像・GIF・動画 (mp4) から選べます", 230, on);
        Dropdown(W_DD_WALLKIND, RightX(220), RowTop(0, RH) + (RH - 34) / 2, 220, Wallpaper_KindName(kind), on);

        Wallpaper_FileLabel(d, MAX_PATH + 16);
        RowText(1, RH, L"画像・GIF", d, 140, on);
        Button(W_BTN_WALLFILE, 0, RightX(130), RowTop(1, RH) + (RH - 34) / 2, 130, 34, L"ファイルを選ぶ", 1, on);

        Wallpaper_VideoLabel(d, MAX_PATH + 16);
        RowText(2, RH, L"動画 (mp4)", d, 140, on);
        Button(W_BTN_WALLVIDEO, 0, RightX(130), RowTop(2, RH) + (RH - 34) / 2, 130, 34, L"ファイルを選ぶ", 1, on);
    }
    CardEnd();

    Section(L"動き");
    CardBegin(RH * 3);
    {
        static const wchar_t *const sp[] = {L"ゆっくり", L"ふつう", L"はやい"};
        wchar_t fps[24];
        _snwprintf(fps, 24, L"%d FPS", Wallpaper_GetFps());
        fps[23] = 0;
        WidgetFpsModeControl(WIDGET_FPS_WALLPAPER, 0, on);
        RowText(1, RH, L"フレームレート (fps)", L"5〜120 FPS。高いほどなめらかですが、CPU を多く使います", 290, on);
        Slider(W_SL_FPS_WALLPAPER, RightX(280), RowTop(1, RH) + (RH - 32) / 2, 280, Wallpaper_GetFps(), fps, on);
        RowText(2, RH, L"速さ", L"内蔵アニメの動く速さ (GIF・動画は元の速さのまま)", 230, on);
        Segmented(W_SEG_WALLSPD, RightX(210), RowTop(2, RH) + (RH - 34) / 2, 210, sp, 3, Wallpaper_GetSpeed(), on);
    }
    CardEnd();
    Hint(L"フルスクリーンのゲーム・動画・プレゼンが前面にあるときは、自動で一時停止します。オフにすると元の壁紙に戻ります。");
}

static void NewsGlyph(float cx, float cy, uint32_t c, uint32_t bg)
{
    FillRRd(F(0) + (cx - 9) * g_dpi, FY(0) + (cy - 7) * g_dpi, (cx + 9) * g_dpi, FY(0) + (cy + 7) * g_dpi, 2.5f * g_dpi,
            c, 1.0f);
    Ln(cx - 5.5f, cy - 3.0f, cx + 5.5f, cy - 3.0f, 1.6f, bg, 1.0f);
    Ln(cx - 5.5f, cy + 0.5f, cx + 5.5f, cy + 0.5f, 1.2f, bg, 1.0f);
    Ln(cx - 5.5f, cy + 3.5f, cx + 0.5f, cy + 3.5f, 1.2f, bg, 1.0f);
}

static void GitHubGlyph(float cx, float cy, uint32_t c, uint32_t bg)
{
    Dot(cx, cy, 9.0f, c, 1.0f);
    Dot(cx, cy, 6.2f, bg, 1.0f);
    Ln(cx - 3.5f, cy + 2.5f, cx + 3.5f, cy + 2.5f, 1.4f, c, 1.0f);
    Ln(cx - 1.5f, cy - 4.0f, cx - 1.5f, cy + 2.5f, 1.4f, c, 1.0f);
    Ln(cx + 1.5f, cy - 4.0f, cx + 1.5f, cy + 2.5f, 1.4f, c, 1.0f);
}

static void PageGitHub(void)
{
    BOOL on = GitHub_Enabled();
    Section(L"GitHub");
    CardBegin(RH);
    {
        RowText(0, RH, L"デスクトップにGitHubを表示", L"公開リポジトリの概要とスター数を表示します", 60, TRUE);
        Toggle(W_TG_GITHUB, RightX(44), RowTop(0, RH) + (RH - 24) / 2, on, TRUE);
    }
    CardEnd();

    Section(L"リポジトリ");
    CardBegin(RH * 2);
    {
        wchar_t repo[128];
        GitHub_RepositoryLabel(repo, 128);
        RowText(0, RH, L"公開リポジトリ", repo, 140, on);
        Button(W_BTN_GHREPO, 0, RightX(130), RowTop(0, RH) + (RH - 34) / 2, 130, 34,
               L"リポジトリを変更", 0, on);

        wchar_t status[96];
        GitHub_Status(status, 96);
        RowText(1, RH, L"リポジトリのデータ", status, 140, on);
        Button(W_BTN_GHREFRESH, 0, RightX(130), RowTop(1, RH) + (RH - 34) / 2, 130, 34,
               L"今すぐ更新", 0, on);
    }
    CardEnd();

    Section(L"デザイン");
    CardBegin(RH * 4);
    {
        wchar_t label[16];
        _snwprintf(label, 16, L"%d%%", GitHub_GetSize());
        label[15] = 0;
        RowText(0, RH, L"大きさ", L"GitHubウィジェット全体の大きさ", 300, on);
        Slider(W_SL_GHSIZE, RightX(290), RowTop(0, RH) + (RH - 32) / 2, 290,
               GitHub_GetSize(), label, on);

        _snwprintf(label, 16, L"%d%%", GitHub_GetOpacity());
        label[15] = 0;
        RowText(1, RH, L"背景の濃さ", L"カードの背景の濃さ", 300, on);
        Slider(W_SL_GHOPA, RightX(290), RowTop(1, RH) + (RH - 32) / 2, 290,
               GitHub_GetOpacity(), label, on);

        static const wchar_t *const widgetStyles[] = {L"標準", L"ライト", L"ネオン", L"オーロラ"};
        RowText(2, RH, L"ウィジェットのデザイン", L"カードの配色と文字色を切り替えます", 250, on);
        Segmented(W_SEG_GHSTYLE, RightX(246), RowTop(2, RH) + (RH - 34) / 2, 246,
                  widgetStyles, 4, GitHub_GetWidgetDesign(), on);

        static const wchar_t *const graphStyles[] = {L"GitHub", L"Ocean", L"Aurora", L"Sunset"};
        RowText(3, RH, L"Contribution Graph", L"活動グラフの配色を切り替えます", 250, on);
        Segmented(W_SEG_GHGRAPHSTYLE, RightX(246), RowTop(3, RH) + (RH - 34) / 2, 246,
                  graphStyles, 4, GitHub_GetGraphDesign(), on);
    }
    CardEnd();

    Section(L"配置");
    CardBegin(RH * 3);
    {
        BOOL movable = GitHub_Movable();
        RowText(0, RH, L"ドラッグで移動できるようにする",
                movable ? L"オフにすると、GitHubを誤って動かさなくなります"
                        : L"オンにすると、GitHubをドラッグで好きな場所へ置けます",
                60, TRUE);
        Toggle(W_TG_GHMOVE, RightX(44), RowTop(0, RH) + (RH - 24) / 2, movable, TRUE);

        RowText(1, RH, L"位置をリセット", L"GitHubを初期位置に戻します", 140, on);
        Button(W_BTN_GHRESET, 0, RightX(130), RowTop(1, RH) + (RH - 34) / 2, 130, 34,
               L"初期位置に戻す", 0, on);
        WidgetZOrderRow(2, GitHub_GetZOrder());
    }
    CardEnd();
    Hint(L"GitHub APIと公開プロフィールページからリポジトリ情報とContribution Graphを取得し、30分ごとに更新します。プライベートリポジトリやログインは未対応です。");
}

static void PageNews(void)
{
    BOOL on = News_Enabled();
    Section(L"ニュース");
    CardBegin(RH);
    {
        RowText(0, RH, L"デスクトップにニュースを表示", L"オンにすると、デスクトップに最新ニュースの見出しが並びます", 60, TRUE);
        Toggle(W_TG_NEWS, RightX(44), RowTop(0, RH) + (RH - 24) / 2, on, TRUE);
    }
    CardEnd();

    Section(L"内容");
    CardBegin(RH * 2);
    {
        static const wchar_t *const cn[] = {L"3件", L"5件", L"7件", L"10件"};
        RowText(0, RH, L"配信元", L"Google ニュース・Yahoo!・BBC・Guardian などから選べます", 250, on);
        Dropdown(W_DD_NWSRC, RightX(240), RowTop(0, RH) + (RH - 34) / 2, 240, News_SourceName(News_GetSource()), on);

        RowText(1, RH, L"見出しの数", L"デスクトップに並べる見出しの件数", 290, on);
        Segmented(W_SEG_NWCNT, RightX(280), RowTop(1, RH) + (RH - 34) / 2, 280, cn, 4, News_GetCountIdx(), on);
    }
    CardEnd();

    Section(L"カード・サムネイル");
    CardBegin(RH * 3);
    {
        BOOL th = News_GetThumbs();
        RowText(0, RH, L"カードの形", L"角丸・四角・枠線のみなどのほか、ネオン・オーロラ・ノワール (ドックと同じ配色) が選べます", 250, on);
        Dropdown(W_DD_NWCARD, RightX(240), RowTop(0, RH) + (RH - 34) / 2, 240, News_CardStyleName(News_GetCardStyle()), on);

        RowText(1, RH, L"サムネイル画像を表示",
                th ? L"記事の画像を見出しの横に表示します (画像が付いている配信元のみ)" : L"オンにすると、記事の画像を見出しの横に表示します", 60, on);
        Toggle(W_TG_NWTHUMB, RightX(44), RowTop(1, RH) + (RH - 24) / 2, th, on);

        RowText(2, RH, L"サムネイルの形", L"角丸・円・四角・スクイークル・六角形・横長から選べます", 250, on && th);
        Dropdown(W_DD_NWSHAPE, RightX(240), RowTop(2, RH) + (RH - 34) / 2, 240, News_ThumbShapeName(News_GetThumbShape()), on && th);
    }
    CardEnd();

    Section(L"デザイン");
    CardBegin(RH * 2);
    {
        wchar_t lb[16];
        _snwprintf(lb, 16, L"%d%%", News_GetSize());
        lb[15] = 0;
        RowText(0, RH, L"大きさ", L"ニュースウィジェット全体の大きさ", 300, on);
        Slider(W_SL_NWSIZE, RightX(290), RowTop(0, RH) + (RH - 32) / 2, 290, News_GetSize(), lb, on);

        _snwprintf(lb, 16, L"%d%%", News_GetOpacity());
        lb[15] = 0;
        RowText(1, RH, L"背景の濃さ", L"カードの背景の濃さ", 300, on);
        Slider(W_SL_NWOPA, RightX(290), RowTop(1, RH) + (RH - 32) / 2, 290, News_GetOpacity(), lb, on);
    }
    CardEnd();

    Section(L"更新");
    CardBegin(RH);
    {
        wchar_t st[96];
        News_Status(st, 96);
        RowText(0, RH, L"ニュースデータ", st, 140, on);
        Button(W_BTN_NWREFRESH, 0, RightX(130), RowTop(0, RH) + (RH - 34) / 2, 130, 34, L"今すぐ更新", 0, on);
    }
    CardEnd();

    Section(L"配置");
    CardBegin(RH * 3);
    {
        BOOL mv = News_Movable();
        RowText(0, RH, L"ドラッグで移動できるようにする",
                mv ? L"オフにすると、ニュースを誤って動かさなくなります" : L"オンにすると、ニュースをドラッグで好きな場所へ置けます", 60,
                TRUE);
        Toggle(W_TG_NWMOVE, RightX(44), RowTop(0, RH) + (RH - 24) / 2, mv, TRUE);

        RowText(1, RH, L"位置をリセット", L"ニュースを初期の位置に戻します", 140, on);
        Button(W_BTN_NWRESET, 0, RightX(130), RowTop(1, RH) + (RH - 34) / 2, 130, 34, L"初期位置に戻す", 0, on);
        WidgetZOrderRow(2, News_GetZOrder());
    }
    CardEnd();
    WidgetFpsControl(WIDGET_FPS_NEWS, on);
    Hint(L"ニュースは各配信元の RSS からインターネット経由で取得し、15分ごとに更新します。好きな RSS を足すには、exe と同じフォルダの news.ini の custom_url に https の URL を書いて、アプリを再起動してください (一覧の最後に出ます)。");
}

static void CalendarGlyph(float cx, float cy, uint32_t c, uint32_t bg)
{
    FillRRd(F(0) + (cx - 9) * g_dpi, FY(0) + (cy - 8) * g_dpi, (cx + 9) * g_dpi, FY(0) + (cy + 8) * g_dpi, 2.5f * g_dpi,
            c, 1.0f);
    Ln(cx - 9, cy - 3.0f, cx + 9, cy - 3.0f, 1.2f, bg, 1.0f);
    Ln(cx - 4.5f, cy - 10, cx - 4.5f, cy - 6, 1.8f, c, 1.0f);
    Ln(cx + 4.5f, cy - 10, cx + 4.5f, cy - 6, 1.8f, c, 1.0f);
    for (int j = 0; j < 2; j++)
        for (int i = 0; i < 3; i++)
            Dot(cx - 4.5f + i * 4.5f, cy + 1.0f + j * 4.0f, 1.1f, bg, 1.0f);
}

static void PageCalendar(void)
{
    BOOL on = Calendar_Enabled();
    Section(L"カレンダー");
    CardBegin(RH);
    {
        RowText(0, RH, L"デスクトップにカレンダーを表示", L"オンにすると、デスクトップに今月のカレンダーが表示されます", 60, TRUE);
        Toggle(W_TG_CAL, RightX(44), RowTop(0, RH) + (RH - 24) / 2, on, TRUE);
    }
    CardEnd();

    Section(L"表示");
    CardBegin(RH * 3);
    {
        static const wchar_t *const ws[] = {L"日曜はじまり", L"月曜はじまり"};
        BOOL hol = Calendar_GetHolidays();
        RowText(0, RH, L"デザイン", L"カード・背景なし (白)・ネオン・オーロラ・ノワールから選べます", 250, on);
        Dropdown(W_DD_CALVAR, RightX(240), RowTop(0, RH) + (RH - 34) / 2, 240, Calendar_VariantName(Calendar_GetVariant()), on);

        RowText(1, RH, L"週の始まり", L"カレンダーの左端にくる曜日", 290, on);
        Segmented(W_SEG_CALWS, RightX(280), RowTop(1, RH) + (RH - 34) / 2, 280, ws, 2, Calendar_GetWeekStart(), on);

        RowText(2, RH, L"祝日を色分けする",
                hol ? L"日本の祝日 (振替休日・国民の休日を含む) を赤く表示します" : L"オンにすると、日本の祝日を赤く表示します", 60, on);
        Toggle(W_TG_CALHOL, RightX(44), RowTop(2, RH) + (RH - 24) / 2, hol, on);
    }
    CardEnd();

    Section(L"デザイン");
    CardBegin(RH * 2);
    {
        wchar_t lb[16];
        _snwprintf(lb, 16, L"%d%%", Calendar_GetSize());
        lb[15] = 0;
        RowText(0, RH, L"大きさ", L"カレンダー全体の大きさ", 300, on);
        Slider(W_SL_CALSIZE, RightX(290), RowTop(0, RH) + (RH - 32) / 2, 290, Calendar_GetSize(), lb, on);

        _snwprintf(lb, 16, L"%d%%", Calendar_GetOpacity());
        lb[15] = 0;
        RowText(1, RH, L"背景の濃さ", L"カレンダーの背景の濃さ", 300, on);
        Slider(W_SL_CALOPA, RightX(290), RowTop(1, RH) + (RH - 32) / 2, 290, Calendar_GetOpacity(), lb, on);
    }
    CardEnd();

    Section(L"日付の色・メモ");
    CardBegin(RH);
    {
        wchar_t st[64];
        int nn = Calendar_NoteCount();
        _snwprintf(st, 64, nn > 0 ? L"色やメモを付けた日: %d 日" : L"まだ色やメモを付けた日はありません", nn);
        st[63] = 0;
        RowText(0, RH, L"登録した色・メモ", st, 140, TRUE);
        Button(W_BTN_CALCLEAR, 0, RightX(130), RowTop(0, RH) + (RH - 34) / 2, 130, 34, L"すべて消す", 0, nn > 0);
    }
    CardEnd();

    Section(L"配置");
    CardBegin(RH * 3);
    {
        BOOL mv = Calendar_Movable();
        RowText(0, RH, L"ドラッグで移動できるようにする",
                mv ? L"オフにすると、カレンダーを誤って動かさなくなります" : L"オンにすると、カレンダーをドラッグで好きな場所へ置けます", 60,
                TRUE);
        Toggle(W_TG_CALMOVE, RightX(44), RowTop(0, RH) + (RH - 24) / 2, mv, TRUE);

        RowText(1, RH, L"位置をリセット", L"カレンダーを初期の位置に戻します", 140, on);
        Button(W_BTN_CALRESET, 0, RightX(130), RowTop(1, RH) + (RH - 34) / 2, 130, 34, L"初期位置に戻す", 0, on);
        WidgetZOrderRow(2, Calendar_GetZOrder());
    }
    CardEnd();
    WidgetFpsControl(WIDGET_FPS_CALENDAR, on);
    Hint(L"日付をダブルクリック (または右クリック →「メモ・色を編集」) すると、その日に色とメモを付けられます。メモのある日には小さな点が付き、マウスを重ねるとメモが表示されます。色・メモは exe と同じフォルダの calendar_notes.txt、そのほかの設定は calendar.ini に保存されます。祝日は内蔵の計算で表示するので、インターネット接続は不要です。");
}

/* 操作方法: 1行 = 操作の名前・説明 (2行まで折り返し) + 右側に操作 (キー / マウス) をラベルで表示 */
#define HOW_RH 76

static int HowTextW(HFONT f, const wchar_t *s)
{
    SIZE sz;
    HGDIOBJ old = SelectObject(g_mem, f);
    sz.cx = 0;
    GetTextExtentPoint32W(g_mem, s, (int)wcslen(s), &sz);
    SelectObject(g_mem, old);
    return (int)(sz.cx / g_dpi + 0.5f);
}

typedef struct
{
    wchar_t t[48];
    wchar_t sep; /* このラベルの後ろの区切り ('+' か '/'、無ければ 0) */
    BOOL key;    /* キーボードのキー (Ctrl / Alt など) なら TRUE、マウス操作などなら FALSE */
    int w;
} HowTok;

/* "Ctrl + ドラッグ" や "ドラッグ / 右クリック" を、ラベルごとに分ける */
static int HowParse(const wchar_t *keys, HowTok *tk, int max)
{
    int n = 0;
    const wchar_t *p = keys;
    while (*p && n < max)
    {
        HowTok *t = &tk[n];
        int len = 0;
        t->sep = 0;
        while (*p)
        {
            if (p[0] == L' ' && (p[1] == L'+' || p[1] == L'/') && p[2] == L' ')
            {
                t->sep = p[1];
                p += 3;
                break;
            }
            if (len < 47)
                t->t[len++] = *p;
            p++;
        }
        t->t[len] = 0;
        t->key = !wcscmp(t->t, L"Ctrl") || !wcscmp(t->t, L"Alt") || !wcscmp(t->t, L"Shift") || !wcscmp(t->t, L"V") ||
                 !wcscmp(t->t, L"Esc");
        wcsncpy(t->t, Locale_Translate(t->t), 47);
        t->t[47] = 0;
        t->w = HowTextW(g_fSec, t->t) + 24;
        n++;
    }
    return n;
}

static int HowChipsWidth(const HowTok *tk, int n)
{
    int w = 0;
    for (int i = 0; i < n; i++)
        w += tk[i].w + (tk[i].sep ? 18 : 0);
    return w;
}

static void HowRow(int i, const wchar_t *title, const wchar_t *desc, const wchar_t *keys)
{
    int top = RowTop(i, HOW_RH);
    if (g_sqCollect)
    {
        SqAdd(title, desc, g_sqSecNow, top, HOW_RH);
        return;
    }
    if (g_flashPage == g_page && g_flashY == top)
    {
        float fa = SqFlashAlpha();
        if (fa > 0)
            RR(CX + 6, top + 3, CW - 12, HOW_RH - 6, 9, g_pal->accent, 0.22f * fa);
    }
    if (i > 0)
        RR(CX + 18, top, CW - 36, 1, 0, g_pal->sep, 1.0f);

    HowTok tk[6];
    int n = HowParse(keys, tk, 6);
    int cw = HowChipsWidth(tk, n);

    /* 左: 名前と説明。 説明は2行まで折り返し、全体を行の中央に置く */
    int w = CW - 36 - cw - 28;
    int lines = HowTextW(g_fSmall, Locale_Translate(desc)) <= w ? 1 : 2;
    int block = 24 + lines * 19;
    int ty = top + (HOW_RH - block) / 2;
    Txt(title, CX + 18, ty, w, 24, g_fBody, g_pal->text, FL_L);
    Txt(desc, CX + 18, ty + 25, w, lines * 19, g_fSmall, g_pal->sub, lines == 1 ? FL_L : FL_W);

    /* 右: 操作のラベル。 キーはキーキャップ風、マウス操作などは色つきのラベル */
    int x = RightX(cw), cy = top + (HOW_RH - 28) / 2;
    for (int k = 0; k < n; k++)
    {
        if (tk[k].key)
        {
            RR(x, cy, tk[k].w, 28, 8, g_pal->fieldHover, 1.0f);
            RRs(x, cy, tk[k].w, 28, 8, 1.0f, g_pal->sub, 0.4f);
            Txt(tk[k].t, x, cy, tk[k].w, 28, g_fSec, g_pal->text, FL_C);
        }
        else
        {
            RR(x, cy, tk[k].w, 28, 14, g_pal->accent, g_dark ? 0.22f : 0.14f);
            AuroraFrame(x, cy, tk[k].w, 28, 14, 0.45f);
            Txt(tk[k].t, x, cy, tk[k].w, 28, g_fSec, g_pal->accent, FL_C);
        }
        x += tk[k].w;
        if (tk[k].sep)
        {
            wchar_t sp[2] = {tk[k].sep, 0};
            Txt(sp, x, cy, 18, 28, g_fSmall, g_pal->sub, FL_C);
            x += 18;
        }
    }
}

static void PageHowto(void)
{
    Section(L"ウィジェット共通");
    CardBegin(HOW_RH * 3);
    HowRow(0, L"移動する", L"「ドラッグで移動できるようにする」がオンのウィジェットを、つかんで動かします", L"ドラッグ");
    HowRow(1, L"ほかのウィジェットにそろえる", L"Shift を押しながら動かすと、近くのウィジェットや画面の端に吸い付き、そろった位置にガイド線が出ます", L"Shift + ドラッグ");
    HowRow(2, L"メニューを開く", L"デザインや大きさの変更、非表示などは、ウィジェットの右クリックメニューから行えます", L"右クリック");
    CardEnd();

    Section(L"ドック・ランチャー");
    CardBegin(HOW_RH * 7);
    HowRow(0, L"アプリを起動する", L"ドックのアイコンをクリックします。中ボタンのクリックでも起動できます", L"クリック");
    HowRow(1, L"アプリを追加する", L"ファイルやフォルダをドックへドラッグ&ドロップします", L"ドロップ");
    HowRow(2, L"アプリを外す", L"ドックの外へドラッグするか、アイコンを右クリックして選びます", L"ドラッグ / 右クリック");
    HowRow(3, L"ドックを動かす", L"Ctrl を押しながらドラッグします。別のモニターへ動かすと、表示先も切り替わります", L"Ctrl + ドラッグ");
    HowRow(4, L"アイコンを回す", L"全円のドックでは、ホイールを回すとアイコンが1個ぶん回ります", L"ホイール");
    HowRow(5, L"ランチャーを開閉する", L"設定したショートカットキーで、どのアプリを使っていても開閉できます", L"ショートカットキー");
    HowRow(6, L"ランチャーのアプリを整理する", L"ランチャーを開いて、右クリックメニューから追加・削除・並べ替えを行います", L"右クリック");
    CardEnd();

    Section(L"各ウィジェット");
    CardBegin(HOW_RH * 7);
    HowRow(0, L"ビューを作る", L"マウスの位置に新しいビューを作ります。ほかのアプリがこのキーを使っているときは、「ビュー」ページから作れます", L"Ctrl + Alt + V");
    HowRow(1, L"ビューを動かす・大きさを変える", L"タイトルバーをドラッグして移動、右下の角をドラッグして大きさを変えます", L"ドラッグ");
    HowRow(2, L"ビューを巻き上げる", L"ダブルクリックで巻き上げます。右クリックで名前の変更・ピン留め・デザイン変更ができます", L"ダブルクリック");
    HowRow(3, L"メモを書く", L"メモをダブルクリックして書き込みます。外をクリックするか Esc で終わります", L"ダブルクリック");
    HowRow(4, L"カレンダーに色とメモを付ける", L"日付をダブルクリックします。ホイールを回すと、月が切り替わります", L"ダブルクリック");
    HowRow(5, L"検索バーを動かす", L"「検索バー」ページで「移動を開始」を押し、ドラッグして置きます。移動中の右クリックで解除します", L"移動を開始");
    HowRow(6, L"検索バーの文字を全選択する", L"入力欄をダブルクリックします", L"ダブルクリック");
    CardEnd();

    Section(L"設定画面");
    CardBegin(HOW_RH * 2);
    HowRow(0, L"項目を探す", L"左のメニューの検索欄に入力すると、すべてのページから設定項目を探せます", L"検索欄に入力");
    HowRow(1, L"スクロールする", L"ホイールで、設定の内容や左のメニューをスクロールできます", L"ホイール");
    CardEnd();

    Hint(L"ウィジェットを動かせないときは、そのウィジェットのページで「ドラッグで移動できるようにする」がオンになっているか確認してください。");
}

static const wchar_t *const kNavName[PAGE_COUNT] = {L"全般", L"ドック", L"ランチャー", L"検索バー", L"画像・GIF追加", L"時計", L"天気", L"壁紙（試験的）", L"システムモニタ", L"メモ", L"ビュー", L"通貨", L"GitHub", L"ニュース", L"カレンダー", L"株価", L"操作方法", L"アプリ情報"};
static const wchar_t *const kPageSub[PAGE_COUNT] = {
    L"使う機能の切り替えと、アプリ全体の設定です。",
    L"画面の端に置く、アプリのランチバーの設定です。",
    L"全画面で開くアプリ一覧の設定です。",
    L"デスクトップに置ける検索バーを管理します。",
    L"デスクトップに置く画像・GIF アニメを管理します。",
    L"デスクトップに置く時計ウィジェットの設定です。",
    L"デスクトップに置く天気・気温ウィジェットの設定です。",
    L"デスクトップの壁紙を動かします (内蔵アニメ / 画像・GIF)。",
    L"CPU・メモリ・ディスク・ネットワークの使用状況を表示します。",
    L"デスクトップに置く、付箋のようなメモ帳の設定です。",
    L"デスクトップに置く、ファイルをまとめるビュー (フォルダー) を管理します。",
    L"デスクトップに置く、仮想通貨のレート (価格・値動き・チャート) の設定です。",
    L"デスクトップに置く、公開GitHubリポジトリの概要とスター数の設定です。",
    L"デスクトップに置く、最新ニュースの見出し一覧の設定です。",
    L"デスクトップに置く、月のカレンダー (日本の祝日つき) の設定です。",
    L"デスクトップに置く、株価 (価格・値動き・チャート) の設定です。",
    L"ウィジェットやドック、設定画面の基本的な操作をまとめています。",
    L"PromDock のバージョン、開発者、ライセンスとコミュニティ情報です。"};

static void NavIcon(int page, float cx, float cy, uint32_t c, uint32_t bg)
{
    switch (page)
    {
    case PAGE_GENERAL:
        for (int i = 0; i < 3; i++)
        {
            float y = cy - 6 + i * 6;
            Ln(cx - 8, y, cx + 8, y, 1.7f, c, 1.0f);
            Dot(cx + (i == 1 ? 3.0f : (i == 0 ? -3.0f : 1.0f)), y, 2.6f, c, 1.0f);
        }
        break;
    case PAGE_DOCK:
        FillRRd(F(0) + (cx - 9) * g_dpi, FY(0) + (cy + 2) * g_dpi, (cx + 9) * g_dpi, FY(0) + (cy + 8) * g_dpi,
                3 * g_dpi, c, 1.0f);
        for (int i = 0; i < 3; i++)
            FillRRd((cx - 7 + i * 5.6f) * g_dpi, FY(0) + (cy - 7) * g_dpi, (cx - 7 + i * 5.6f + 4) * g_dpi,
                    FY(0) + (cy - 3) * g_dpi, 1.2f * g_dpi, c, 1.0f);
        break;
    case PAGE_LAUNCHER:
        for (int j = 0; j < 3; j++)
            for (int i = 0; i < 3; i++)
                FillRRd((cx - 8 + i * 6.0f) * g_dpi, FY(0) + (cy - 8 + j * 6.0f) * g_dpi,
                        (cx - 8 + i * 6.0f + 4) * g_dpi, FY(0) + (cy - 8 + j * 6.0f + 4) * g_dpi, 1.3f * g_dpi, c,
                        1.0f);
        break;
    case PAGE_PHOTO:
        PicGlyph(cx, cy, c);
        break;
    case PAGE_CLOCK:
        ClockGlyph(cx, cy, c, bg);
        break;
    case PAGE_WEATHER:
        WeatherGlyph(cx, cy, c, bg);
        break;
    case PAGE_WALLPAPER:
        WallpaperGlyph(cx, cy, c, bg);
        break;
    case PAGE_SYSMON:
        SysMonGlyph(cx, cy, c, bg);
        break;
    case PAGE_MEMO:
        MemoGlyph(cx, cy, c, bg);
        break;
    case PAGE_VIEW:
        ViewGlyph(cx, cy, c, bg);
        break;
    case PAGE_CURRENCY:
        CurrencyGlyph(cx, cy, c, bg);
        break;
    case PAGE_GITHUB:
        GitHubGlyph(cx, cy, c, bg);
        break;
    case PAGE_STOCK:
        StockGlyph(cx, cy, c);
        break;
    case PAGE_NEWS:
        NewsGlyph(cx, cy, c, bg);
        break;
    case PAGE_CALENDAR:
        CalendarGlyph(cx, cy, c, bg);
        break;
    case PAGE_HOWTO: /* マウス */
        StrokeRRd((cx - 5.6f) * g_dpi, FY(0) + (cy - 8.2f) * g_dpi, (cx + 5.6f) * g_dpi, FY(0) + (cy + 8.2f) * g_dpi,
                  5.6f * g_dpi, 1.6f * g_dpi, c, 1.0f);
        Ln(cx - 4.8f, cy - 2.0f, cx + 4.8f, cy - 2.0f, 1.5f, c, 1.0f);
        Ln(cx, cy - 7.2f, cx, cy - 2.0f, 1.5f, c, 1.0f);
        break;
    case PAGE_ABOUT:
        Dot(cx, cy, 8.5f, c, 1.0f);
        Dot(cx, cy, 6.5f, bg, 1.0f);
        Dot(cx, cy - 3.2f, 1.1f, c, 1.0f);
        Ln(cx, cy - 0.5f, cx, cy + 4.0f, 1.8f, c, 1.0f);
        break;
    default:
        Dot(cx - 2, cy - 2, 6.2f, c, 1.0f);
        Dot(cx - 2, cy - 2, 4.4f, bg, 1.0f);
        Ln(cx + 2.6f, cy + 2.6f, cx + 8, cy + 8, 2.0f, c, 1.0f);
        break;
    }
}

static void DrawPageBody(int p)
{
    if (p == PAGE_GITHUB)
        p = PAGE_GENERAL;
    switch (p)
    {
    case PAGE_GENERAL:
        PageGeneral();
        break;
    case PAGE_DOCK:
        PageDock();
        break;
    case PAGE_LAUNCHER:
        PageLauncher();
        break;
    case PAGE_PHOTO:
        PagePhoto();
        break;
    case PAGE_CLOCK:
        PageClock();
        break;
    case PAGE_WEATHER:
        PageWeather();
        break;
    case PAGE_WALLPAPER:
        PageWallpaper();
        break;
    case PAGE_SYSMON:
        PageSysMon();
        break;
    case PAGE_MEMO:
        PageMemo();
        break;
    case PAGE_VIEW:
        PageViewfolder();
        break;
    case PAGE_CURRENCY:
        PageCurrency();
        break;
    case PAGE_GITHUB:
        PageGitHub();
        break;
    case PAGE_STOCK:
        PageStock();
        break;
    case PAGE_NEWS:
        PageNews();
        break;
    case PAGE_CALENDAR:
        PageCalendar();
        break;
    case PAGE_HOWTO:
        PageHowto();
        break;
    case PAGE_ABOUT:
        PageAbout();
        break;
    default:
        PageSearch();
        break;
    }
}

static void SqBuild(void)
{
    RECT sc = g_clip;
    int so = g_oy, soDev = g_oyDev, sg = g_y, sct = g_cardTop, sch = g_cardH, sn = g_nhit;
    BOOL sic = g_inContent;
    g_sqN = 0;
    g_sqCollect = TRUE;
    g_clip.left = g_clip.top = g_clip.right = g_clip.bottom = 0;
    g_oy = 0;
    g_oyDev = 0;
    g_inContent = TRUE;
    for (int p = 0; p < PAGE_COUNT; p++)
    {
        g_sqPage = p;
        g_sqSecNow[0] = 0;
        SqFold(kNavName[p], g_sqFPage[p], 24);
        SqAdd(kNavName[p], kPageSub[p], L"", 0, -1);
        g_y = 4;
        DrawPageBody(p);
        g_sqContentH[p] = g_y + 8;
    }
    g_sqCollect = FALSE;
    g_sqDirty = FALSE;
    g_clip = sc;
    g_oy = so;
    g_oyDev = soDev;
    g_y = sg;
    g_cardTop = sct;
    g_cardH = sch;
    g_nhit = sn;
    g_inContent = sic;
}

static void SqSearch(void)
{
    g_sqResN = 0;
    wchar_t fq[64];
    SqFold(g_sqQ, fq, 64);
    wchar_t *terms[8];
    int nt = 0;
    wchar_t *p = fq;
    while (*p && nt < 8)
    {
        while (*p == L' ' || *p == 0x3000)
            p++;
        if (!*p)
            break;
        terms[nt++] = p;
        while (*p && *p != L' ' && *p != 0x3000)
            p++;
        if (*p)
            *p++ = 0;
    }
    if (!nt)
        return;
    int score[SQ_RES];
    for (int i = 0; i < g_sqN; i++)
    {
        const SqEntry *e = &g_sq[i];
        int sc = 0;
        BOOL ok = TRUE;
        for (int t = 0; t < nt && ok; t++)
        {
            int v = 0;
            if (wcsstr(e->ft, terms[t]))
                v = wcsncmp(e->ft, terms[t], wcslen(terms[t])) == 0 ? 8 : 6;
            else if (e->fs[0] && wcsstr(e->fs, terms[t]))
                v = 3;
            else if (wcsstr(g_sqFPage[e->page], terms[t]))
                v = 2;
            else if (wcsstr(e->fd, terms[t]))
                v = 1;
            if (!v)
                ok = FALSE;
            sc += v;
        }
        if (!ok)
            continue;
        if (e->rh < 0)
            sc += 2;
        int pos = g_sqResN;
        while (pos > 0 && score[pos - 1] < sc)
            pos--;
        if (pos >= SQ_RES)
            continue;
        int last = g_sqResN < SQ_RES ? g_sqResN : SQ_RES - 1;
        for (int k = last; k > pos; k--)
        {
            g_sqRes[k] = g_sqRes[k - 1];
            score[k] = score[k - 1];
        }
        g_sqRes[pos] = i;
        score[pos] = sc;
        if (g_sqResN < SQ_RES)
            g_sqResN++;
    }
}

static void NavReveal(int n)
{
    int t = NavY(NavPos(n)), b = t + NAV_H, viewH = NAV_VIEW_H;
    int maxScr = NAV_TOTAL > viewH ? NAV_TOTAL - viewH : 0;
    if (t - 4 < g_navTop)
        g_navTop = t - 4;
    else if (b + 4 > g_navTop + viewH)
        g_navTop = b + 4 - viewH;
    g_navTop = ClampInt(g_navTop, 0, maxScr);
}

static void SqRevealRes(void)
{
    int viewH = NAV_VIEW_H, total = g_sqResN * SQ_ROW_PITCH - (SQ_ROW_PITCH - SQ_ROW_H);
    int maxScr = total > viewH ? total - viewH : 0;
    int t = g_sqCur * SQ_ROW_PITCH, b = t + SQ_ROW_H;
    if (t - 4 < g_sqTop)
        g_sqTop = t - 4;
    else if (b + 4 > g_sqTop + viewH)
        g_sqTop = b + 4 - viewH;
    g_sqTop = ClampInt(g_sqTop, 0, maxScr);
}

static void NavFade(int y, int dir)
{
    for (int k = 0; k < 14; k++)
    {
        int ky = dir > 0 ? y + k : y - k;
        RR(0, ky, SIDE_W - 1, 1, 0, SideColorAt(S(ky)), 1.0f - k / 14.0f);
    }
}

static void NavScrollDeco(float sc, int maxScr, int viewH, int total, int listT, int listB)
{
    if (maxScr <= 0)
        return;
    if (sc > 1.0f)
        NavFade(listT, 1);
    if (sc < maxScr - 1.0f)
        NavFade(listB - 1, -1);
    float th = fmaxf(28.0f, (float)viewH * viewH / total);
    float ty = NAV_TOP + (viewH - th) * sc / (float)maxScr;
    FillRRd(F(SIDE_W - 8), ty * g_dpi, F(SIDE_W - 5), (ty + th) * g_dpi, 1.5f * g_dpi, g_pal->sub, 0.45f);
}

static void DrawSearchField(void)
{
    int x = 14, y = SQ_TOP, w = SIDE_W - 28, h = 32;
    BOOL hv = IsHover(W_SQFIELD, 0);
    uint32_t fb = (hv && !g_sqFocus) ? g_pal->fieldHover : g_pal->field;
    RR(x, y, w, h, 10, fb, 1.0f);
    if (g_sqFocus)
        RRs(x, y, w, h, 10, 1.5f, g_pal->accent, 1.0f);
    else
        RRs(x, y, w, h, 10, 1.0f, g_pal->border, 1.0f);

    float mx = (float)(x + 18), my = y + h * 0.5f;
    uint32_t ic = g_sqFocus ? g_pal->accent : g_pal->sub;
    Dot(mx - 1.5f, my - 1.5f, 5.2f, ic, 1.0f);
    Dot(mx - 1.5f, my - 1.5f, 3.6f, fb, 1.0f);
    Ln(mx + 2.4f, my + 2.4f, mx + 6.5f, my + 6.5f, 1.7f, ic, 1.0f);

    int tx = x + 34, tw = w - 34 - (g_sqLen > 0 ? 30 : 10);
    SIZE a = {0, 0};
    SelectObject(g_mem, g_fBody);
    if (g_sqCaret > 0)
        GetTextExtentPoint32W(g_mem, g_sqQ, g_sqCaret, &a);
    int offDev = a.cx > S(tw) ? a.cx - S(tw) : 0;
    RECT keep = g_clip;
    if (g_clip.left < S(tx))
        g_clip.left = S(tx);
    if (g_clip.right > S(tx + tw))
        g_clip.right = S(tx + tw);
    if (g_sqLen == 0)
        Txt(L"設定を検索", tx, y, tw, h, g_fBody, g_pal->sub, FL_L);
    else
        Txt(g_sqQ, tx - (int)(offDev / g_dpi + 0.5f), y, 1200, h, g_fBody, g_pal->text, DT_LEFT | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
    g_sqCaretX = S(tx) + a.cx - offDev;
    g_sqCaretY = S(y + 6);
    if (g_sqFocus)
        FillRRd((float)g_sqCaretX, (float)S(y + 7), (float)g_sqCaretX + fmaxf(1.0f, g_dpi), (float)S(y + h - 7), 0, g_pal->text, 1.0f);
    g_clip = keep;

    AddHit(x, y, g_sqLen > 0 ? w - 32 : w, h, W_SQFIELD, 0, TRUE, FALSE, 10);
    if (g_sqLen > 0)
    {
        float cx = (float)(x + w - 18);
        BOOL ch = IsHover(W_SQCLEAR, 0);
        Dot(cx, my, 8.0f, g_pal->sub, ch ? 0.5f : 0.28f);
        Ln(cx - 2.8f, my - 2.8f, cx + 2.8f, my + 2.8f, 1.6f, g_pal->text, 0.85f);
        Ln(cx + 2.8f, my - 2.8f, cx - 2.8f, my + 2.8f, 1.6f, g_pal->text, 0.85f);
        AddHit(x + w - 32, y + 4, 28, 24, W_SQCLEAR, 0, TRUE, FALSE, 12);
    }
}

static void DrawSearchResults(int listT, int listB, int viewH, uint32_t selBg)
{
    int x = 14, w = SIDE_W - 28, h = SQ_ROW_H;
    if (g_sqResN == 0)
    {
        Txt(L"見つかりませんでした", 14, NAV_TOP + 22, w, 24, g_fBody, g_pal->text, FL_C);
        Txt(L"別の言葉でお試しください", 14, NAV_TOP + 48, w, 20, g_fSmall, g_pal->sub, FL_C);
        return;
    }
    int total = g_sqResN * SQ_ROW_PITCH - (SQ_ROW_PITCH - SQ_ROW_H);
    int maxScr = total > viewH ? total - viewH : 0;
    g_sqTop = ClampInt(g_sqTop, 0, maxScr);
    float sc = Clampf(AnimVal(SQ_SCR_ANIM, (float)g_sqTop), 0.0f, (float)maxScr);
    int scI = (int)(sc + 0.5f);
    for (int i = 0; i < g_sqResN; i++)
    {
        int y = NAV_TOP + i * SQ_ROW_PITCH - scI;
        if (y + h < listT || y > listB)
            continue;
        const SqEntry *e = &g_sq[g_sqRes[i]];
        BOOL cur = i == g_sqCur, hv = IsHover(W_SQRES, i);
        uint32_t side = SideColorAt(S(y + h / 2));
        uint32_t bg = side;
        if (cur)
        {
            RR(x, y, w, h, 10, selBg, 1.0f);
            AuroraFrame(x, y, w, h, 10, 0.50f);
            RR(x + 4, y + h / 2 - 9, 3, 18, 2, g_pal->accent, 1.0f);
            bg = selBg;
        }
        else if (hv)
        {
            RR(x, y, w, h, 10, g_pal->fieldHover, 0.75f);
            bg = Mix(side, g_pal->fieldHover, 0.75f);
        }
        NavIcon(e->page, (float)(x + 26), (float)y + h * 0.5f, cur ? g_pal->accent : g_pal->sub, bg);
        Txt(e->title, x + 46, y + 5, w - 52, 22, cur ? g_fSec : g_fBody, g_pal->text, FL_L);
        wchar_t sub[112];
        if (e->rh < 0)
            _snwprintf(sub, 112, L"ページ");
        else if (e->rh == 0 || !e->sec[0])
            _snwprintf(sub, 112, L"%ls", kNavName[e->page]);
        else
            _snwprintf(sub, 112, L"%ls › %ls", kNavName[e->page], e->sec);
        sub[111] = 0;
        Txt(sub, x + 46, y + 27, w - 52, 16, g_fSmall, g_pal->sub, FL_L);
        int hy = y < NAV_TOP ? NAV_TOP : y, hb = y + h > listB ? listB : y + h;
        if (hb - hy >= 10)
            AddHit(x, hy, w, hb - hy, W_SQRES, i, TRUE, FALSE, 10);
    }
    NavScrollDeco(sc, maxScr, viewH, total, listT, listB);
}

static void DrawSidebar(void)
{
    g_oy = 0;
    g_oyDev = 0;
    g_inContent = FALSE;
    RECT save = g_clip;
    g_clip.left = 0;
    g_clip.top = 0;
    g_clip.right = S(SIDE_W);
    g_clip.bottom = g_ph;
    FillBackdrop(0, 0, S(SIDE_W), g_ph, TRUE);
    RR(SIDE_W - 1, 0, 1, WIN_H, 0, g_pal->border, 0.8f);

    Txt(L"PromDock", 24, 12, SIDE_W - 48, 30, g_fApp, g_pal->text, FL_L);
    Txt(L"設定", 24, 14, SIDE_W - 48, 26, g_fSmall, g_pal->sub, FL_R);
    DrawSearchField();

    int viewH = NAV_VIEW_H, total = NAV_TOTAL;
    int maxScr = total > viewH ? total - viewH : 0;
    if (g_page != g_navSeen)
    {
        NavReveal(g_page);
        g_navSeen = g_page;
    }
    g_navTop = ClampInt(g_navTop, 0, maxScr);
    float sc = Clampf(AnimVal(NAV_SCR_ANIM, (float)g_navTop), 0.0f, (float)maxScr);
    int scI = (int)(sc + 0.5f);

    int listT = NAV_TOP - 6, listB = NAV_TOP + viewH;
    if (g_clip.top < S(listT))
        g_clip.top = S(listT);
    if (g_clip.bottom > S(listB))
        g_clip.bottom = S(listB);
    uint32_t selBg = Mix(g_pal->side, g_pal->accent, g_dark ? 0.20f : 0.11f);

    if (g_sqLen > 0)
    {
        DrawSearchResults(listT, listB, viewH, selBg);
        g_clip = save;
        return;
    }

    float pos = AnimVal(NAV_ANIM + PAGE_COUNT, (float)NavPos(g_page)); /* 表示の順番での位置 */
    {
        float py = (float)NAV_TOP + NavYf(pos) - (float)scI;
        FillRRd(F(14), py * g_dpi, F(SIDE_W - 14), (py + NAV_H) * g_dpi, F(10), selBg, 1.0f);
        FillRRd(F(14 + 4), (py + NAV_H / 2 - 9) * g_dpi, F(14 + 4 + 3), (py + NAV_H / 2 + 9) * g_dpi, F(2),
                g_pal->accent, 1.0f);
        if (g_theme == THEME_AURORA)
            StrokeRRd(F(14), py * g_dpi, F(SIDE_W - 14), (py + NAV_H) * g_dpi, F(10), g_dpi, 0xFFFFFF, 0.50f);
    }

    { /* 先頭の3項目 (全般・操作方法・アプリ情報) と、そのほかのページの間の区切り線 */
        int ly = NAV_TOP + NavY(NAV_TOP_ITEMS - 1) + NAV_H + (NavY(NAV_TOP_ITEMS) - NavY(NAV_TOP_ITEMS - 1) - NAV_H) / 2 - scI;
        RR(14 + 10, ly, SIDE_W - 28 - 20, 1, 0, g_pal->sep, 1.0f);
    }

    for (int i = 0; i < PAGE_COUNT; i++)
    {
        int pg = kNavOrder[i]; /* i = 表示の順番、pg = ページ番号 */
        int y = NAV_TOP + NavY(i) - scI, x = 14, w = SIDE_W - 28, h = NAV_H;
        if (y + h < listT || y > listB)
            continue;
        BOOL sel = pg == g_page;
        float hv = AnimVal(NAV_ANIM + pg, IsHover(W_NAV, pg) ? 1.0f : 0.0f);
        float sa = Clampf(1.0f - fabsf(pos - (float)i), 0.0f, 1.0f);
        float ha = hv * (1.0f - sa);
        uint32_t base = Mix(SideColorAt(S(y + h / 2)), g_pal->fieldHover, 0.75f * ha);
        uint32_t bg = Mix(base, selBg, sa);
        if (ha > 0.01f)
        {
            RR(x, y, w, h, 10, g_pal->fieldHover, 0.75f * ha);
            AuroraFrame(x, y, w, h, 10, 0.30f * ha);
        }
        int nx = (int)(2.0f * ha + 0.5f);
        float act = hv > sa ? hv : sa;
        NavIcon(pg, (float)(x + 30 + nx), (float)y + NAV_H * 0.5f, Mix(g_pal->sub, g_pal->accent, sa), bg);
        Txt(kNavName[pg], x + 54 + nx, y, w - 60 - nx, h, sel ? g_fSec : g_fBody,
            Mix(g_pal->sub, g_pal->text, 0.62f + 0.38f * act), FL_L);
        if (pg == PAGE_GITHUB)
            StrikeText(sel ? g_fSec : g_fBody, x + 54 + nx, y + h / 2 - 1, kNavName[pg]);

        int hy = y < NAV_TOP ? NAV_TOP : y, hb = y + h > listB ? listB : y + h;
        if (hb - hy >= 10)
            AddHit(x, hy, w, hb - hy, W_NAV, pg, pg != PAGE_GITHUB, FALSE, 10);
    }
    NavScrollDeco(sc, maxScr, viewH, total, listT, listB);
    g_clip = save;
}

static void DrawHeader(void)
{
    g_oy = 0;
    g_oyDev = 0;
    g_inContent = FALSE;
    Txt(kNavName[g_page], CX, 26, CW, 40, g_fHead, g_pal->text, FL_L);
    Txt(kPageSub[g_page], CX + 2, 66, CW, 24, g_fSmall, g_pal->sub, FL_L);
}

static void DrawFooter(void)
{
    g_oy = 0;
    g_oyDev = 0;
    g_inContent = FALSE;
    int y = WIN_H - FOOT_H;
    FillBackdrop(S(SIDE_W), S(y), g_pw, g_ph, FALSE);
    RR(SIDE_W, y, WIN_W - SIDE_W, 1, 0, g_pal->border, 0.8f);

    const wchar_t *msg = g_first ? L"「開始」を押すと設定を保存して、PromDock を起動します。"
                                 : L"変更はすぐに反映・保存されます。";
    uint32_t col = g_pal->sub;
    if (g_notice[0])
    {
        msg = g_notice;
        col = g_noticeWarn ? g_pal->danger : g_pal->accent;
    }
    int msgW = WIN_W - CX - (g_first ? 36 + 112 + 12 + 88 : 36 + 112) - 16;
    if (msgW < 120)
        msgW = 120;
    Txt(msg, CX, y, msgW, FOOT_H, g_fSmall, col, FL_L);

    if (g_first)
    {
        Button(W_BTN_EXIT, 0, WIN_W - 36 - 112 - 12 - 88, y + (FOOT_H - 38) / 2, 88, 38, L"終了", 0, TRUE);
        Button(W_BTN_OK, 0, WIN_W - 36 - 112, y + (FOOT_H - 38) / 2, 112, 38, L"開始", 1, TRUE);
    }
    else
        Button(W_BTN_OK, 0, WIN_W - 36 - 112, y + (FOOT_H - 38) / 2, 112, 38, L"閉じる", 1, TRUE);
}

static float g_scrollShown;

static void DrawScrollbar(int vh)
{
    int mx = g_contentH - vh;
    if (mx <= 0)
        return;
    g_oy = 0;
    g_oyDev = 0;
    float trackT = (float)HEAD_H, trackH = (float)vh;
    float th = fmaxf(36.0f, trackH * vh / (float)g_contentH);
    float ty = trackT + (trackH - th) * Clampf(g_scrollShown, 0, (float)mx) / (float)mx;
    FillRRd(F(WIN_W - 12), ty * g_dpi, F(WIN_W - 8), (ty + th) * g_dpi, 2 * g_dpi, g_pal->sub, 0.45f);
}

static void DrawAll(void)
{
    g_nhit = 0;

    size_t len = (size_t)g_pw * g_ph;
    if (len != g_bgLen)
    {
        free(g_bg);
        g_bg = (uint32_t *)malloc(len * sizeof(uint32_t));
        g_bgLen = g_bg ? len : 0;
    }

    g_clip.left = 0;
    g_clip.top = 0;
    g_clip.right = g_pw;
    g_clip.bottom = g_ph;
    FillBackdrop(0, 0, g_pw, g_ph, FALSE);

    int vh = WIN_H - FOOT_H - HEAD_H;
    int maxScroll = g_contentH - vh;
    if (maxScroll < 0)
        maxScroll = 0;
    g_scroll[g_page] = ClampInt(g_scroll[g_page], 0, maxScroll);
    g_scrollShown = AnimVal(SCROLL_ANIM + g_page, (float)g_scroll[g_page]);
    g_scrollShown = Clampf(g_scrollShown, 0.0f, (float)maxScroll);

    g_clip.left = S(SIDE_W);
    g_clip.top = S(HEAD_H);
    g_clip.right = g_pw;
    g_clip.bottom = S(WIN_H - FOOT_H);
    { /* 論理pxの整数部 + デバイスpxの端数 に分けて、デバイスpx単位で滑らかに動かす */
        float fl = floorf(g_scrollShown);
        g_oy = HEAD_H - (int)fl;
        g_oyDev = -(int)((g_scrollShown - fl) * g_dpi + 0.5f);
    }
    g_inContent = TRUE;
    g_y = 4;
    DrawPageBody(g_page);
    g_contentH = g_y + 8;
    g_inContent = FALSE;

    g_clip.left = 0;
    g_clip.top = 0;
    g_clip.right = g_pw;
    g_clip.bottom = g_ph;
    DrawHeader();
    DrawFooter();
    DrawScrollbar(vh);
    DrawSidebar();
}

/* 描き終わった画面にアルファ値を付ける (オーロラのみ)。
   地の色のままの画素は半透明、何か描いた画素は不透明。DWM 用に色にはアルファを掛けておく */
static void ApplyGlassAlpha(void)
{
    if (g_theme != THEME_AURORA || !g_bg)
        return;
    GdiFlush(); /* GDI の文字描画が終わってから画素を読む */
    int sideR = S(SIDE_W), footT = S(WIN_H - FOOT_H);
    for (int y = 0; y < g_ph; y++)
        for (int x = 0; x < g_pw; x++)
        {
            size_t i = (size_t)y * g_pw + x;
            uint32_t c = g_px[i] & 0xFFFFFF, b = g_bg[i];
            uint32_t a = 255;
            int r = (c >> 16) & 255, g = (c >> 8) & 255, bl = c & 255;
            /* 高DPIのグラデーションの丸め差を許すため、±2 までは地とみなす */
            if ((x < sideR || y < footT) && abs(r - (int)((b >> 16) & 255)) <= 2 &&
                abs(g - (int)((b >> 8) & 255)) <= 2 && abs(bl - (int)(b & 255)) <= 2)
                a = x < sideR ? AURORA_SIDE_ALPHA : AURORA_BACK_ALPHA;
            g_px[i] = (a << 24) | ((r * a / 255) << 16) | ((g * a / 255) << 8) | (bl * a / 255);
        }
}

static void Redraw(void)
{
    if (g_set)
        InvalidateRect(g_set, NULL, FALSE);
}

static void SqChanged(void)
{
    g_sqCur = 0;
    g_sqTop = 0;
    if (g_sqLen == 0)
    {
        g_sqResN = 0;
        g_sqDirty = TRUE;
    }
    else
    {
        if (g_sqDirty)
            SqBuild();
        SqSearch();
    }
    Redraw();
}
static void SqInsert(const wchar_t *t, int n)
{
    for (int k = 0; k < n && g_sqLen < 62; k++)
    {
        if (t[k] < 32)
            continue;
        memmove(&g_sqQ[g_sqCaret + 1], &g_sqQ[g_sqCaret], (size_t)(g_sqLen - g_sqCaret + 1) * sizeof(wchar_t));
        g_sqQ[g_sqCaret++] = t[k];
        g_sqLen++;
    }
    SqChanged();
}
static void SqDelete(int at)
{
    if (at < 0 || at >= g_sqLen)
        return;
    memmove(&g_sqQ[at], &g_sqQ[at + 1], (size_t)(g_sqLen - at) * sizeof(wchar_t));
    g_sqLen--;
    if (g_sqCaret > at)
        g_sqCaret--;
    SqChanged();
}
static void SqClear(void)
{
    g_sqQ[0] = 0;
    g_sqLen = g_sqCaret = 0;
    SqChanged();
}
static void SqPaste(HWND hwnd)
{
    if (!OpenClipboard(hwnd))
        return;
    HANDLE hd = GetClipboardData(CF_UNICODETEXT);
    if (hd)
    {
        const wchar_t *p = (const wchar_t *)GlobalLock(hd);
        if (p)
        {
            int n = 0;
            while (p[n] && p[n] != L'\r' && p[n] != L'\n' && n < 62)
                n++;
            SqInsert(p, n);
            GlobalUnlock(hd);
        }
    }
    CloseClipboard();
}

static void SqGo(int e)
{
    if (e < 0 || e >= g_sqN)
        return;
    const SqEntry *q = &g_sq[e];
    int p = q->page;
    if (p == PAGE_GITHUB)
        return;
    if (p != g_page)
    {
        g_page = p;
        g_focusId = W_NONE;
    }
    g_contentH = g_sqContentH[p];
    int vh = WIN_H - FOOT_H - HEAD_H, mx = g_contentH - vh;
    g_scroll[p] = ClampInt(q->y - 16, 0, mx < 0 ? 0 : mx);
    if (q->rh >= 0)
    {
        g_flashPage = p;
        g_flashY = q->y;
        g_flashTick = GetTickCount();
        if (g_set)
            SetTimer(g_set, TIMER_FLASH, 33, NULL);
    }
    else
        g_flashPage = -1;
    Redraw();
}
static void SqOpenCur(void)
{
    if (g_sqCur >= 0 && g_sqCur < g_sqResN)
        SqGo(g_sqRes[g_sqCur]);
}

static void SetPage(int p)
{
    if (p == PAGE_GITHUB)
        return;
    g_page = ClampInt(p, 0, PAGE_COUNT - 1);
    g_focusId = W_NONE;
    Redraw();
}

static void ToggleFeature(int which)
{
    BOOL d = g_dockOn, l = g_lnOn;
    if (which == 0)
        d = !d;
    else
        l = !l;
    g_dockOn = d;
    g_lnOn = l;
    if (!g_first)
    {
        SaveSettings();
        if (which == 0)
            Dock_SetEnabled(g_dockOn);
        else
            Launcher_SetEnabled(g_lnOn);
    }
    Redraw();
}

static void ApplyCornerStyle(void)
{
    SearchBar_RefreshStyle();
    Clock_RefreshStyle();
    Weather_RefreshStyle();
    Currency_RefreshStyle();
    News_RefreshStyle();
    Calendar_RefreshStyle();
}

static void SetSlider(int id, int value, BOOL commit)
{
    int mn, mx, st;
    SliderRange(id, &mn, &mx, &st);
    value = mn + ((value - mn + st / 2) / st) * st;
    value = ClampInt(value, mn, mx);
    switch (id)
    {
    case W_SL_CORNER:
        WidgetStyle_SetCorner(value);
        ApplyCornerStyle();
        break;
    case W_SL_HIDEMS:
        Dock_SetHideMs(value);
        break;
    case W_SL_ICON:
        Dock_SetIconSize(value);
        break;
    case W_SL_ZOOM:
        Dock_SetZoom(value);
        break;
    case W_SL_OPACITY:
        Dock_SetOpacity(value);
        break;
    case W_SL_PFSIZE:
        g_pfNewSize = value;
        break;
    case W_SL_CLSIZE:
        Clock_SetSize(value);
        break;
    case W_SL_CLOPA:
        Clock_SetOpacity(value);
        break;
    case W_SL_WSIZE:
        Weather_SetSize(value);
        break;
    case W_SL_WOPA:
        Weather_SetOpacity(value);
        break;
    case W_SL_SMSIZE:
        SysMon_SetSize(value);
        break;
    case W_SL_SMOPA:
        SysMon_SetOpacity(value);
        break;
    case W_SL_MEMOSIZE:
        Memo_SetFontSize(value);
        break;
    case W_SL_MEMOOPA:
        Memo_SetOpacity(value);
        break;
    case W_SL_VFOPA:
        Viewfolder_SetOpacity(value);
        break;
    case W_SL_STSIZE:
        Stock_SetSize(value);
        break;
    case W_SL_STOPA:
        Stock_SetOpacity(value);
        break;
    case W_SL_CCSIZE:
        Currency_SetSize(value);
        break;
    case W_SL_CCOPA:
        Currency_SetOpacity(value);
        break;
    case W_SL_NWSIZE:
        News_SetSize(value);
        break;
    case W_SL_NWOPA:
        News_SetOpacity(value);
        break;
    case W_SL_CALSIZE:
        Calendar_SetSize(value);
        break;
    case W_SL_CALOPA:
        Calendar_SetOpacity(value);
        break;
    case W_SL_GHSIZE:
        GitHub_SetSize(value);
        break;
    case W_SL_GHOPA:
        GitHub_SetOpacity(value);
        break;
    case W_SL_FPS_DOCK:
    case W_SL_FPS_LAUNCHER:
    case W_SL_FPS_SEARCH:
    case W_SL_FPS_PHOTO:
    case W_SL_FPS_CLOCK:
    case W_SL_FPS_WEATHER:
    case W_SL_FPS_WALLPAPER:
    case W_SL_FPS_SYSMON:
    case W_SL_FPS_MEMO:
    case W_SL_FPS_VIEW:
    case W_SL_FPS_CURRENCY:
    case W_SL_FPS_NEWS:
    case W_SL_FPS_CALENDAR:
    case W_SL_FPS_STOCK:
        Settings_SetWidgetFps((WidgetFpsType)(id - W_SL_FPS_DOCK), value);
        break;
    }
    if (commit && id <= W_SL_OPACITY)
        Dock_SaveSettings();
    Redraw();
}

static int SliderGet(int id)
{
    switch (id)
    {
    case W_SL_CORNER:
        return WidgetStyle_GetCorner();
    case W_SL_HIDEMS:
        return Dock_GetHideMs();
    case W_SL_ICON:
        return Dock_GetIconSize();
    case W_SL_ZOOM:
        return Dock_GetZoom();
    case W_SL_PFSIZE:
        return g_pfNewSize;
    case W_SL_CLSIZE:
        return Clock_GetSize();
    case W_SL_CLOPA:
        return Clock_GetOpacity();
    case W_SL_WSIZE:
        return Weather_GetSize();
    case W_SL_WOPA:
        return Weather_GetOpacity();
    case W_SL_SMSIZE:
        return SysMon_GetSize();
    case W_SL_SMOPA:
        return SysMon_GetOpacity();
    case W_SL_MEMOSIZE:
        return Memo_GetFontSize();
    case W_SL_MEMOOPA:
        return Memo_GetOpacity();
    case W_SL_VFOPA:
        return Viewfolder_GetOpacity();
    case W_SL_STSIZE:
        return Stock_GetSize();
    case W_SL_STOPA:
        return Stock_GetOpacity();
    case W_SL_CCSIZE:
        return Currency_GetSize();
    case W_SL_CCOPA:
        return Currency_GetOpacity();
    case W_SL_NWSIZE:
        return News_GetSize();
    case W_SL_NWOPA:
        return News_GetOpacity();
    case W_SL_CALSIZE:
        return Calendar_GetSize();
    case W_SL_CALOPA:
        return Calendar_GetOpacity();
    case W_SL_GHSIZE:
        return GitHub_GetSize();
    case W_SL_GHOPA:
        return GitHub_GetOpacity();
    case W_SL_FPS_DOCK:
    case W_SL_FPS_LAUNCHER:
    case W_SL_FPS_SEARCH:
    case W_SL_FPS_PHOTO:
    case W_SL_FPS_CLOCK:
    case W_SL_FPS_WEATHER:
    case W_SL_FPS_WALLPAPER:
    case W_SL_FPS_SYSMON:
    case W_SL_FPS_MEMO:
    case W_SL_FPS_VIEW:
    case W_SL_FPS_CURRENCY:
    case W_SL_FPS_NEWS:
    case W_SL_FPS_CALENDAR:
    case W_SL_FPS_STOCK:
        return Settings_GetWidgetFps((WidgetFpsType)(id - W_SL_FPS_DOCK));
    default:
        return Dock_GetOpacity();
    }
}

static void SliderFromX(const Hit *h, int px, BOOL commit)
{
    int mn, mx, st;
    SliderRange(h->id, &mn, &mx, &st);
    float t = h->x1 > h->x0 ? Clampf((float)(px - h->x0) / (float)(h->x1 - h->x0), 0, 1) : 0;
    SetSlider(h->id, mn + (int)(t * (mx - mn) + 0.5f), commit);
}

static const int kHotkeys[] = {VK_F1, VK_F2, VK_F3, VK_F4, VK_F5, VK_F6, VK_F7,
                               VK_F8, VK_F9, VK_F10, VK_F11, VK_F12, VK_PAUSE, VK_SCROLL};
#define N_HOTKEYS ((int)(sizeof(kHotkeys) / sizeof(kHotkeys[0])))

static void ShowDropdown(HWND hwnd, const Hit *h)
{
    HMENU m = CreatePopupMenu();
    int n = 0;
    if (h->id == W_DD_HOTKEY)
    {
        n = N_HOTKEYS;
        for (int i = 0; i < n; i++)
        {
            wchar_t t[32];
            VkName(kHotkeys[i], t, 32);
            AppendMenuW(m, MF_STRING | (kHotkeys[i] == Launcher_GetHotkey() ? MF_CHECKED : 0), (UINT_PTR)(i + 1), t);
        }
    }
    else if (h->id == W_DD_BROWSER)
    {
        n = SearchBar_BrowserCount();
        for (int i = 0; i < n; i++)
        {
            wchar_t t[96];
            SearchBar_BrowserLabel(i, t, 96);
            AppendMenuW(m, MF_STRING | (i == g_sbBrowser ? MF_CHECKED : 0), (UINT_PTR)(i + 1), t);
        }
    }
    else if (h->id == W_DD_SBDESIGN)
    {
        n = SearchBar_DesignCount();
        for (int i = 0; i < n; i++)
            AppendMenuW(m, MF_STRING | (i == SearchBar_GetDesign() ? MF_CHECKED : 0), (UINT_PTR)(i + 1), SearchBar_DesignName(i));
    }
    else if (h->id == W_DD_LNDESIGN)
    {
        n = Launcher_DesignCount();
        for (int i = 0; i < n; i++)
        {
            if (i == 1 || i == 6)
                AppendMenuW(m, MF_SEPARATOR, 0, NULL);
            AppendMenuW(m, MF_STRING | (i == g_lnDesign ? MF_CHECKED : 0), (UINT_PTR)(i + 1), Launcher_DesignName(i));
        }
    }
    else if (h->id == W_DD_WALLKIND)
    {
        n = Wallpaper_KindCount();
        for (int i = 0; i < n; i++)
            AppendMenuW(m, MF_STRING | (i == Wallpaper_GetKind() ? MF_CHECKED : 0), (UINT_PTR)(i + 1), Wallpaper_KindName(i));
    }
    else if (h->id == W_DD_SMVAR)
    {
        n = SysMon_VariantCount();
        for (int i = 0; i < n; i++)
            AppendMenuW(m, MF_STRING | (i == SysMon_GetVariant() ? MF_CHECKED : 0), (UINT_PTR)(i + 1), SysMon_VariantName(i));
    }
    else if (h->id == W_DD_CLVAR)
    {
        n = Clock_VariantCount(Clock_GetStyle());
        for (int i = 0; i < n; i++)
            AppendMenuW(m, MF_STRING | (i == Clock_GetVariant() ? MF_CHECKED : 0), (UINT_PTR)(i + 1),
                        Clock_VariantName(Clock_GetStyle(), i));
    }
    else if (h->id == W_DD_WVAR)
    {
        n = Weather_VariantCount();
        for (int i = 0; i < n; i++)
            AppendMenuW(m, MF_STRING | (i == Weather_GetVariant() ? MF_CHECKED : 0), (UINT_PTR)(i + 1), Weather_VariantName(i));
    }
    else if (h->id == W_DD_CCVAR)
    {
        n = Currency_VariantCount();
        for (int i = 0; i < n; i++)
            AppendMenuW(m, MF_STRING | (i == Currency_GetVariant() ? MF_CHECKED : 0), (UINT_PTR)(i + 1), Currency_VariantName(i));
    }
    else if (h->id == W_DD_CCMAIN)
    {
        n = Currency_CoinCount();
        for (int i = 0; i < n; i++)
        {
            wchar_t t[64];
            _snwprintf(t, 64, L"%s  %s", Currency_CoinName(i), Currency_CoinFullName(i));
            t[63] = 0;
            AppendMenuW(m, MF_STRING | (i == Currency_GetMain() ? MF_CHECKED : 0), (UINT_PTR)(i + 1), t);
        }
    }
    else if (h->id == W_DD_STVAR)
    {
        n = Stock_VariantCount();
        for (int i = 0; i < n; i++)
            AppendMenuW(m, MF_STRING | (i == Stock_GetVariant() ? MF_CHECKED : 0), (UINT_PTR)(i + 1), Stock_VariantName(i));
    }
    else if (h->id == W_DD_STMAIN)
    {
        n = Stock_SymCount();
        for (int i = 0; i < n; i++)
        {
            wchar_t t[64];
            _snwprintf(t, 64, L"%s  %s", Stock_SymName(i), Stock_SymFullName(i));
            t[63] = 0;
            AppendMenuW(m, MF_STRING | (i == Stock_GetMain() ? MF_CHECKED : 0), (UINT_PTR)(i + 1), t);
        }
    }
    else if (h->id == W_DD_NWSRC)
    {
        n = News_SourceCount();
        for (int i = 0; i < n; i++)
            AppendMenuW(m, MF_STRING | (i == News_GetSource() ? MF_CHECKED : 0), (UINT_PTR)(i + 1), News_SourceName(i));
    }
    else if (h->id == W_DD_NWCARD)
    {
        n = News_CardStyleCount();
        for (int i = 0; i < n; i++)
            AppendMenuW(m, MF_STRING | (i == News_GetCardStyle() ? MF_CHECKED : 0), (UINT_PTR)(i + 1), News_CardStyleName(i));
    }
    else if (h->id == W_DD_NWSHAPE)
    {
        n = News_ThumbShapeCount();
        for (int i = 0; i < n; i++)
            AppendMenuW(m, MF_STRING | (i == News_GetThumbShape() ? MF_CHECKED : 0), (UINT_PTR)(i + 1), News_ThumbShapeName(i));
    }
    else if (h->id == W_DD_CALVAR)
    {
        n = Calendar_VariantCount();
        for (int i = 0; i < n; i++)
            AppendMenuW(m, MF_STRING | (i == Calendar_GetVariant() ? MF_CHECKED : 0), (UINT_PTR)(i + 1), Calendar_VariantName(i));
    }
    else if (h->id == W_DD_WCITY)
    {
        n = Weather_CityCount();
        for (int i = 0; i < n; i++)
        {
            if (i == n - 1)
                AppendMenuW(m, MF_SEPARATOR, 0, NULL);
            UINT fl = MF_STRING | (i == Weather_GetCity() ? MF_CHECKED : 0) | ((i > 0 && i < n - 1 && i % 15 == 0) ? MF_MENUBARBREAK : 0);
            AppendMenuW(m, fl, (UINT_PTR)(i + 1), Weather_CityName(i));
        }
    }
    else
    {
        n = SearchBar_EngineCount();
        for (int i = 0; i < n; i++)
            AppendMenuW(m, MF_STRING | (i == g_sbEngine ? MF_CHECKED : 0), (UINT_PTR)(i + 1), SearchBar_EngineName(i));
    }
    POINT pt = {h->r.left, h->r.bottom + S(4)};
    ClientToScreen(hwnd, &pt);
    int cmd = TrackPopupMenu(m, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN, pt.x, pt.y, 0, hwnd, NULL);
    DestroyMenu(m);
    PostMessageW(hwnd, WM_NULL, 0, 0);
    if (cmd <= 0)
        return;
    int i = cmd - 1;
    if (h->id == W_DD_HOTKEY)
    {
        if (i >= 0 && i < N_HOTKEYS)
        {
            if (!Launcher_SetHotkey(kHotkeys[i]))
                Notice(L"そのキーは他のアプリが使用中のため、変更できませんでした。", TRUE);
        }
    }
    else if (h->id == W_DD_BROWSER)
        g_sbBrowser = i;
    else if (h->id == W_DD_SBDESIGN)
        SearchBar_SetDesign(i);
    else if (h->id == W_DD_LNDESIGN)
    {
        g_lnDesign = ClampInt(i, 0, Launcher_DesignCount() - 1);
        if (!g_first)
        {
            SaveSettings();
            Launcher_SetDesign(g_lnDesign);
        }
    }
    else if (h->id == W_DD_WALLKIND)
    {
        Wallpaper_SetKind(i);
        if (Wallpaper_KindIsFile(i) && !Wallpaper_HasFile())
            Wallpaper_PickFile(hwnd);
        else if (Wallpaper_KindIsVideo(i) && !Wallpaper_HasVideo())
            Wallpaper_PickVideo(hwnd);
    }
    else if (h->id == W_DD_SMVAR)
        SysMon_SetVariant(i);
    else if (h->id == W_DD_CLVAR)
        Clock_SetVariant(i);
    else if (h->id == W_DD_WVAR)
        Weather_SetVariant(i);
    else if (h->id == W_DD_CCVAR)
        Currency_SetVariant(i);
    else if (h->id == W_DD_CCMAIN)
        Currency_SetMain(i);
    else if (h->id == W_DD_STVAR)
        Stock_SetVariant(i);
    else if (h->id == W_DD_STMAIN)
        Stock_SetMain(i);
    else if (h->id == W_DD_NWSRC)
        News_SetSource(i);
    else if (h->id == W_DD_NWCARD)
        News_SetCardStyle(i);
    else if (h->id == W_DD_NWSHAPE)
        News_SetThumbShape(i);
    else if (h->id == W_DD_CALVAR)
        Calendar_SetVariant(i);
    else if (h->id == W_DD_WCITY)
    {
        if (i == Weather_CityCount() - 1)
        {
            if (Weather_PickCoords(hwnd))
                Notice(L"指定した緯度・経度の天気を表示します。", FALSE);
        }
        else
            Weather_SetCity(i);
    }
    else
        g_sbEngine = i;
    Redraw();
}

static void Activate(HWND hwnd, const Hit *h)
{
    if (!h || !h->en)
        return;
    if (h->id >= W_SEG_FPS_MODE_DOCK && h->id <= W_SEG_FPS_MODE_STOCK)
    {
        Settings_SetWidgetFpsMode((WidgetFpsType)(h->id - W_SEG_FPS_MODE_DOCK), h->arg);
        Redraw();
        return;
    }
    if (h->id >= W_SEG_INSTANCE_ZORDER_BASE &&
        h->id < W_SEG_INSTANCE_ZORDER_BASE + W_SEG_INSTANCE_ZORDER_COUNT * W_SEG_INSTANCE_ZORDER_GROUPS)
    {
        int offset = h->id - W_SEG_INSTANCE_ZORDER_BASE;
        int group = offset / W_SEG_INSTANCE_ZORDER_COUNT;
        int index = offset % W_SEG_INSTANCE_ZORDER_COUNT;
        SetInstanceWidgetZOrder(group, index, h->arg);
        Redraw();
        return;
    }
    switch (h->id)
    {
    case W_SQFIELD:
        g_sqFocus = TRUE;
        g_sqCaret = g_sqLen;
        Redraw();
        break;
    case W_SQCLEAR:
        g_sqFocus = TRUE;
        SqClear();
        break;
    case W_SQRES:
        g_sqCur = h->arg;
        SqOpenCur();
        break;
    case W_NAV:
    case W_GOTO:
        SetPage(h->arg);
        break;
    case W_TG_DOCK:
        ToggleFeature(0);
        break;
    case W_TG_LN:
        ToggleFeature(1);
        break;
    case W_TG_AUTOSTART:
        g_autoStart = !g_autoStart;
        if (!g_first)
            AutoStartSet(g_autoStart);
        Redraw();
        break;
    case W_TG_AUTOHIDE:
        Dock_SetAutoHide(!Dock_GetAutoHide());
        Dock_SaveSettings();
        Redraw();
        break;
    case W_TG_CORNER:
        WidgetStyle_SetUnify(!WidgetStyle_GetUnify());
        ApplyCornerStyle();
        Redraw();
        break;
    case W_TG_NOTICE:
        Notice_SetEnabled(!Notice_Enabled());
        Redraw();
        break;
    case W_SEG_THEME:
        g_theme = h->arg;
        if (!g_first)
            SaveSettings();
        ApplyTheme();
        break;
    case W_SEG_ACCENT:
        g_accent = h->arg;
        if (!g_first)
            SaveSettings();
        ApplyTheme();
        break;
    case W_SEG_LANGUAGE:
        Locale_SetMode(h->arg);
        if (!g_first)
            SaveSettings();
        Redraw();
        break;
    case W_SEG_COMMON_THEME:
        ApplyCommonTheme(h->arg);
        Redraw();
        break;
    case W_SEG_WIDGET_ZORDER:
        SetPageWidgetZOrder(h->arg);
        Redraw();
        break;
    case W_SEG_DKMON:
        Dock_SetMonitor(h->arg);
        Dock_SaveSettings();
        Redraw();
        break;
    case W_SEG_EDGE:
        Dock_SetEdge(h->arg);
        Dock_SaveSettings();
        Redraw();
        break;
    case W_SEG_DKSTYLE:
        Dock_SetStyle(h->arg);
        Dock_SaveSettings();
        Redraw();
        break;
    case W_SEG_DKSEL:
        Dock_SetEdit(h->arg);
        Redraw();
        break;
    case W_BTN_DKADD:
        if (Dock_Add())
        {
            Dock_SaveSettings();
            Notice(L"ドックを追加しました。画面の端に空のドックが表示されます。", FALSE);
        }
        else
            Notice(L"ドックは3つまでです。", FALSE);
        Redraw();
        break;
    case W_BTN_DKDEL:
        if (Dock_Count() > 1 && Dock_RemoveAt(Dock_GetEdit()))
        {
            Dock_SaveSettings();
            Notice(L"選んだドックを削除しました。", FALSE);
        }
        Redraw();
        break;
    case W_SEG_DKZ:
        Dock_SetZOrder(h->arg);
        Dock_SaveSettings();
        Redraw();
        break;
    case W_SEG_DKTYPE:
        Dock_SetType(h->arg);
        Dock_SaveSettings();
        Redraw();
        break;
    case W_SEG_LNSTYLE:
        g_lnStyle = h->arg;
        if (!g_first)
        {
            SaveSettings();
            Launcher_SetStyle(g_lnStyle, g_lnEdge);
        }
        Redraw();
        break;
    case W_SEG_LNEDGE:
        g_lnEdge = h->arg;
        if (!g_first)
        {
            SaveSettings();
            Launcher_SetStyle(g_lnStyle, g_lnEdge);
        }
        Redraw();
        break;
    case W_STP_COLS:
    case W_STP_ROWS:
    {
        int c = Launcher_GetCols(), r = Launcher_GetRows();
        int d = h->arg == 0 ? -1 : 1;
        if (h->id == W_STP_COLS)
            c = ClampInt(c + d, 0, 20);
        else
            r = ClampInt(r + d, 0, 20);
        Launcher_SetGrid(c, r);
        Redraw();
        break;
    }
    case W_DD_HOTKEY:
    case W_DD_BROWSER:
    case W_DD_ENGINE:
    case W_DD_LNDESIGN:
    case W_DD_SBDESIGN:
    case W_DD_WCITY:
    case W_DD_WVAR:
    case W_DD_SMVAR:
    case W_DD_CLVAR:
    case W_DD_CCVAR:
    case W_DD_CCMAIN:
    case W_DD_STVAR:
    case W_DD_STMAIN:
    case W_DD_NWSRC:
    case W_DD_NWCARD:
    case W_DD_NWSHAPE:
    case W_DD_CALVAR:
    case W_DD_WALLKIND:
        ShowDropdown(hwnd, h);
        break;
    case W_BTN_RESETPOS:
        Dock_ResetPosition();
        Dock_SaveSettings();
        Notice(L"ドックを端の中央に戻しました。", FALSE);
        break;
    case W_BTN_OPENDIR:
    {
        wchar_t dir[MAX_PATH];
        wcscpy(dir, g_ini);
        wchar_t *sl = wcsrchr(dir, L'\\');
        if (sl)
            *sl = 0;
        ShellExecuteW(NULL, L"open", dir, NULL, NULL, SW_SHOWNORMAL);
        break;
    }
    case W_BTN_ABOUT_DISCORD:
    {
        HINSTANCE result = ShellExecuteW(NULL, L"open", L"https://discord.gg/2HVPm2FeZw", NULL, NULL, SW_SHOWNORMAL);
        if ((INT_PTR)result <= 32)
            Notice(L"Discord サーバーを開けませんでした。", TRUE);
        break;
    }
    case W_BTN_ABOUT_LICENSE:
    {
        wchar_t path[MAX_PATH];
        DWORD length = GetModuleFileNameW(NULL, path, MAX_PATH);
        if (!length || length >= MAX_PATH)
        {
            Notice(L"ライセンスファイルを開けませんでした。", TRUE);
            break;
        }
        wchar_t *slash = wcsrchr(path, L'\\');
        if (!slash)
        {
            Notice(L"ライセンスファイルを開けませんでした。", TRUE);
            break;
        }
        wcscpy(slash + 1, L"LICENSE.txt");
        if (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES ||
            (INT_PTR)ShellExecuteW(NULL, L"open", path, NULL, NULL, SW_SHOWNORMAL) <= 32)
            Notice(L"ライセンスファイルを開けませんでした。", TRUE);
        break;
    }
    case W_BTN_UPDATE_NOW:
    case W_BTN_ABOUT_UPDATE:
        if (Updater_CheckNow(hwnd))
            Notice(L"アップデートを確認しています…", FALSE);
        else
            Notice(L"アップデート確認中です。", TRUE);
        break;
    case W_BTN_QUIT:
        DestroyWindow(hwnd);
        Dock_Quit();
        break;
    case W_BTN_ADD:
        if (!SearchBar_Add(g_sbBrowser, g_sbEngine))
            Notice(L"追加できる検索バーは最大 8 個までです。", TRUE);
        else
            Notice(L"検索バーを追加しました。デスクトップに表示されています。", FALSE);
        Redraw();
        break;
    case W_BTN_DEL:
        SearchBar_Remove(h->arg);
        Redraw();
        break;
    case W_BTN_MOVE:
        SearchBar_SetMoveMode(!SearchBar_MoveMode());
        Redraw();
        break;
    case W_TG_PFMOVE:
        PhotoFrame_SetMovable(!PhotoFrame_Movable());
        Redraw();
        break;
    case W_STP_PFSIZE:
    {
        int i = h->arg / 2, d = (h->arg % 2) ? 1 : -1;
        PhotoFrame_SetSize(i, ClampInt(PhotoFrame_GetSize(i) + d * 50, 100, 1200));
        Redraw();
        break;
    }
    case W_BTN_PFADD:
    {
        wchar_t path[MAX_PATH];
        if (PhotoFrame_PickFile(hwnd, path, MAX_PATH))
        {
            if (PhotoFrame_Add(path, g_pfNewSize))
                Notice(L"デスクトップに追加しました。ドラッグで好きな場所へ動かせます。", FALSE);
            else
                Notice(L"追加できませんでした。対応していない形式か、読み込めないファイルです。", TRUE);
        }
        Redraw();
        break;
    }
    case W_BTN_PFDEL:
        PhotoFrame_Remove(h->arg);
        Redraw();
        break;
    case W_TG_CLOCK:
        Clock_SetEnabled(!Clock_Enabled());
        Redraw();
        break;
    case W_SEG_CLSTYLE:
        Clock_SetStyle(h->arg);
        Redraw();
        break;
    case W_SEG_CLVAR:
        Clock_SetVariant(h->arg);
        Redraw();
        break;
    case W_TG_CL24:
        Clock_Set24h(!Clock_Get24h());
        Redraw();
        break;
    case W_TG_CLSEC:
        Clock_SetSeconds(!Clock_GetSeconds());
        Redraw();
        break;
    case W_TG_CLDATE:
        Clock_SetDate(!Clock_GetDate());
        Redraw();
        break;
    case W_TG_CLMOVE:
        Clock_SetMovable(!Clock_Movable());
        Redraw();
        break;
    case W_BTN_CLRESET:
        Clock_ResetPosition();
        Notice(L"時計を画面の右上に戻しました。", FALSE);
        break;
    case W_TG_SMON:
        SysMon_SetEnabled(!SysMon_Enabled());
        Redraw();
        break;
    case W_SEG_SMINT:
        SysMon_SetInterval(h->arg);
        Redraw();
        break;
    case W_TG_SMCPU:
    case W_TG_SMMEM:
    case W_TG_SMDISK:
    case W_TG_SMNET:
    {
        int idx = h->id == W_TG_SMCPU ? 0 : (h->id == W_TG_SMMEM ? 1 : (h->id == W_TG_SMDISK ? 2 : 3));
        if (SysMon_GetItem(idx))
        {
            int n = 0;
            for (int k = 0; k < 4; k++)
                n += SysMon_GetItem(k) ? 1 : 0;
            if (n <= 1)
            {
                Notice(L"項目は最低1つ表示する必要があります。", TRUE);
                break;
            }
        }
        SysMon_SetItem(idx, !SysMon_GetItem(idx));
        Redraw();
        break;
    }
    case W_TG_SMMOVE:
        SysMon_SetMovable(!SysMon_Movable());
        Redraw();
        break;
    case W_BTN_SMRESET:
        SysMon_ResetPosition();
        Notice(L"システムモニタを初期位置に戻しました。", FALSE);
        break;
    case W_TG_MEMO:
        Memo_SetEnabled(!Memo_Enabled());
        Redraw();
        break;
    case W_SEG_MEMODES:
        Memo_SetDesign(h->arg);
        Redraw();
        break;
    case W_SEG_MEMOCOL:
        Memo_SetColor(h->arg);
        Redraw();
        break;
    case W_BTN_MEMOEDIT:
        Memo_Edit();
        break;
    case W_TG_MEMOMOVE:
        Memo_SetMovable(!Memo_Movable());
        Redraw();
        break;
    case W_BTN_MEMORESET:
        Memo_ResetPosition();
        Notice(L"メモを初期位置に戻しました。", FALSE);
        break;
    case W_TG_VF:
        Viewfolder_SetEnabled(!Viewfolder_Enabled());
        Redraw();
        break;
    case W_BTN_VFNEW:
        if (Viewfolder_AddFromSettings(g_set, FALSE))
            Notice(L"ビューを追加しました。デスクトップの左上付近に表示されます。", FALSE);
        Redraw();
        break;
    case W_BTN_VFNEWFOLDER:
        if (Viewfolder_AddFromSettings(g_set, TRUE))
            Notice(L"実際のフォルダーを表示するビューを追加しました。", FALSE);
        Redraw();
        break;
    case W_SEG_VFDES:
        Viewfolder_SetDesign(h->arg);
        Redraw();
        break;
    case W_BTN_VFDEL:
        Viewfolder_Remove(h->arg, g_set);
        Redraw();
        break;
    case W_BTN_VFREN:
        Viewfolder_RenameFromSettings(h->arg, g_set);
        Redraw();
        break;
    case W_TG_VFPIN:
        Viewfolder_SetPinned(h->arg, !Viewfolder_GetPinned(h->arg));
        Redraw();
        break;
    case W_TG_WEATHER:
        Weather_SetEnabled(!Weather_Enabled());
        Redraw();
        break;
    case W_TG_WALL:
        Wallpaper_SetEnabled(!Wallpaper_Enabled());
        Redraw();
        break;
    case W_SEG_WALLSPD:
        Wallpaper_SetSpeed(h->arg);
        Redraw();
        break;
    case W_SEG_GHSTYLE:
        GitHub_SetWidgetDesign(h->arg);
        Redraw();
        break;
    case W_SEG_GHGRAPHSTYLE:
        GitHub_SetGraphDesign(h->arg);
        Redraw();
        break;
    case W_BTN_WALLFILE:
        if (Wallpaper_PickFile(hwnd))
            Notice(L"壁紙に設定しました。", FALSE);
        Redraw();
        break;
    case W_BTN_WALLVIDEO:
        if (Wallpaper_PickVideo(hwnd))
            Notice(L"動画を壁紙に設定しました。読み込めない形式のときは元の壁紙のままです。", FALSE);
        Redraw();
        break;
    case W_SEG_WVAR:
        Weather_SetVariant(h->arg);
        Redraw();
        break;
    case W_SEG_WUNIT:
        Weather_SetUnit(h->arg);
        Redraw();
        break;
    case W_BTN_WCOORD:
        if (Weather_PickCoords(hwnd))
            Notice(L"指定した緯度・経度の天気を表示します。", FALSE);
        Redraw();
        break;
    case W_BTN_WREFRESH:
        Weather_Refresh();
        Notice(L"天気を更新しています…", FALSE);
        break;
    case W_TG_WMOVE:
        Weather_SetMovable(!Weather_Movable());
        Redraw();
        break;
    case W_BTN_WRESET:
        Weather_ResetPosition();
        Notice(L"天気を画面の左上に戻しました。", FALSE);
        break;
    case W_TG_NEWS:
        News_SetEnabled(!News_Enabled());
        Redraw();
        break;
    case W_TG_GITHUB:
        GitHub_SetEnabled(!GitHub_Enabled());
        Redraw();
        break;
    case W_BTN_GHREPO:
        GitHub_PickRepository(hwnd);
        Redraw();
        break;
    case W_BTN_GHREFRESH:
        GitHub_Refresh();
        Redraw();
        break;
    case W_TG_GHMOVE:
        GitHub_SetMovable(!GitHub_Movable());
        Redraw();
        break;
    case W_BTN_GHRESET:
        GitHub_ResetPosition();
        Notice(L"GitHubを画面の右下に戻しました。", FALSE);
        break;
    case W_SEG_NWCNT:
        News_SetCountIdx(h->arg);
        Redraw();
        break;
    case W_TG_NWTHUMB:
        News_SetThumbs(!News_GetThumbs());
        Redraw();
        break;
    case W_BTN_NWREFRESH:
        News_Refresh();
        Notice(L"ニュースを更新しています…", FALSE);
        break;
    case W_TG_NWMOVE:
        News_SetMovable(!News_Movable());
        Redraw();
        break;
    case W_BTN_NWRESET:
        News_ResetPosition();
        Notice(L"ニュースを初期の位置に戻しました。", FALSE);
        break;
    case W_TG_CAL:
        Calendar_SetEnabled(!Calendar_Enabled());
        Redraw();
        break;
    case W_SEG_CALWS:
        Calendar_SetWeekStart(h->arg);
        Redraw();
        break;
    case W_TG_CALHOL:
        Calendar_SetHolidays(!Calendar_GetHolidays());
        Redraw();
        break;
    case W_TG_CALMOVE:
        Calendar_SetMovable(!Calendar_Movable());
        Redraw();
        break;
    case W_BTN_CALRESET:
        Calendar_ResetPosition();
        Notice(L"カレンダーを初期の位置に戻しました。", FALSE);
        break;
    case W_BTN_CALCLEAR:
        if (MessageBoxW(hwnd, L"すべての日付の色とメモを消します。元に戻せません。よろしいですか？", L"PromDock",
                        MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES)
        {
            Calendar_ClearNotes();
            Notice(L"すべての色とメモを消しました。", FALSE);
        }
        Redraw();
        break;
    case W_TG_CC:
        Currency_SetEnabled(!Currency_Enabled());
        Redraw();
        break;
    case W_TG_CCOIN:
        Currency_SetCoinSelected(h->arg, !Currency_CoinSelected(h->arg));
        Redraw();
        break;
    case W_SEG_CCTHEME:
        Currency_SetTheme(h->arg);
        Redraw();
        break;
    case W_SEG_CCVS:
        Currency_SetVs(h->arg);
        Redraw();
        break;
    case W_SEG_CCUD:
        Currency_SetUpDown(h->arg);
        Redraw();
        break;
    case W_BTN_CCREFRESH:
        Currency_Refresh();
        Notice(L"レートを更新しています… (連続の更新は15秒に1回までです)", FALSE);
        Redraw();
        break;
    case W_TG_CCMOVE:
        Currency_SetMovable(!Currency_Movable());
        Redraw();
        break;
    case W_SEG_CCRANGE:
        Currency_SetRange(h->arg);
        Redraw();
        break;
    case W_SEG_CCWSEL:
        Currency_SetSelected(h->arg);
        Redraw();
        break;
    case W_TG_CCWON:
        Currency_SetWidgetOn(!Currency_WidgetOn());
        Redraw();
        break;
    case W_BTN_CCWADD:
        if (Currency_AddWidget() < 0)
            Notice(L"ウィジェットは8個までです。", FALSE);
        Redraw();
        break;
    case W_BTN_CCWDEL:
        Currency_RemoveWidget();
        Redraw();
        break;
    case W_BTN_CCSEARCH:
        EnableWindow(hwnd, FALSE);
        Currency_SearchAdd(hwnd);
        EnableWindow(hwnd, TRUE);
        SetForegroundWindow(hwnd);
        Redraw();
        break;
    case W_BTN_CCDEL:
        Currency_RemoveCoin(h->arg);
        Redraw();
        break;
    case W_BTN_CCRESET:
        Currency_ResetPosition();
        Notice(L"レートを初期位置に戻しました。", FALSE);
        break;
    case W_TG_ST:
        Stock_SetEnabled(!Stock_Enabled());
        Redraw();
        break;
    case W_TG_STSYM:
        Stock_SetSymSelected(h->arg, !Stock_SymSelected(h->arg));
        Redraw();
        break;
    case W_SEG_STTHEME:
        Stock_SetTheme(h->arg);
        Redraw();
        break;
    case W_SEG_STUD:
        Stock_SetUpDown(h->arg);
        Redraw();
        break;
    case W_BTN_STREFRESH:
        Stock_Refresh();
        Notice(L"株価を更新しています… (連続の更新は15秒に1回までです)", FALSE);
        Redraw();
        break;
    case W_TG_STMOVE:
        Stock_SetMovable(!Stock_Movable());
        Redraw();
        break;
    case W_SEG_STRANGE:
        Stock_SetRange(h->arg);
        Redraw();
        break;
    case W_SEG_STWSEL:
        Stock_SetSelected(h->arg);
        Redraw();
        break;
    case W_TG_STWON:
        Stock_SetWidgetOn(!Stock_WidgetOn());
        Redraw();
        break;
    case W_BTN_STWADD:
        if (Stock_AddWidget() < 0)
            Notice(L"ウィジェットは8個までです。", FALSE);
        Redraw();
        break;
    case W_BTN_STWDEL:
        Stock_RemoveWidget();
        Redraw();
        break;
    case W_BTN_STSEARCH:
        EnableWindow(hwnd, FALSE);
        Stock_SearchAdd(hwnd);
        EnableWindow(hwnd, TRUE);
        SetForegroundWindow(hwnd);
        Redraw();
        break;
    case W_BTN_STDEL:
        Stock_RemoveSym(h->arg);
        Redraw();
        break;
    case W_BTN_STRESET:
        Stock_ResetPosition();
        Notice(L"株価を初期位置に戻しました。", FALSE);
        break;
    case W_BTN_OK:
        if (g_first)
        {
            g_accepted = TRUE;
            if (g_autoStart)
                AutoStartSet(TRUE);
            ApplyAll();
        }
        DestroyWindow(hwnd);
        break;
    case W_BTN_EXIT:
        DestroyWindow(hwnd);
        break;
    }
}

static void FocusMove(int dir)
{
    if (g_nhit <= 0)
        return;

    if (g_kbd && g_focusId == W_NAV)
    {
        int np = NavPos(g_focusArg) + dir; /* 表示の順番で次へ */
        int n = np >= 0 && np < PAGE_COUNT ? kNavOrder[np] : -1;
        if (n >= 0 && (NavY(np) - 4 < g_navTop || NavY(np) + NAV_H + 4 > g_navTop + NAV_VIEW_H))
        {
            NavReveal(n);
            g_focusArg = n;
            Redraw();
            return;
        }
    }
    int cur = -1;
    for (int i = 0; i < g_nhit; i++)
        if (g_hit[i].id == g_focusId && g_hit[i].arg == g_focusArg)
            cur = i;
    for (int k = 1; k <= g_nhit; k++)
    {
        int i = ((cur < 0 ? (dir > 0 ? -1 : 0) : cur) + dir * k + g_nhit * 2) % g_nhit;
        if (g_hit[i].en)
        {
            g_focusId = g_hit[i].id;
            g_focusArg = g_hit[i].arg;

            if (g_hit[i].content)
            {
                int top = (int)(g_hit[i].r.top / g_dpi), bot = (int)(g_hit[i].r.bottom / g_dpi);
                int vt = HEAD_H, vb = WIN_H - FOOT_H;
                int shown = (int)(g_av[SCROLL_ANIM + g_page] + 0.5f);
                if (top < vt + 4)
                    g_scroll[g_page] = shown - (vt + 4 - top);
                else if (bot > vb - 4)
                    g_scroll[g_page] = shown + (bot - (vb - 4));
                if (g_scroll[g_page] < 0)
                    g_scroll[g_page] = 0;
            }
            break;
        }
    }
    g_kbd = TRUE;
    Redraw();
}

static Hit *FocusedHit(void)
{
    for (int i = 0; i < g_nhit; i++)
        if (g_hit[i].id == g_focusId && g_hit[i].arg == g_focusArg)
            return &g_hit[i];
    return NULL;
}

static void ResizeBackBuffer(HWND hwnd, int w, int h)
{
    if (w <= 0 || h <= 0 || (w == g_pw && h == g_ph && g_dib))
        return;
    BITMAPINFO bi;
    memset(&bi, 0, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    HDC sdc = GetDC(hwnd);
    uint32_t *px = NULL;
    HBITMAP nb = CreateDIBSection(sdc, &bi, DIB_RGB_COLORS, (void **)&px, NULL, 0);
    ReleaseDC(hwnd, sdc);
    if (!nb || !px)
    {
        if (nb)
            DeleteObject(nb);
        return; /* 失敗時は従来のバッファを使い続ける */
    }
    if (g_mem)
    {
        SelectObject(g_mem, nb);
        if (g_dib)
            DeleteObject(g_dib);
    }
    g_dib = nb;
    g_px = px;
    g_pw = w;
    g_ph = h;
}

static LRESULT CALLBACK SettingsProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (Updater_HandleMessage(hwnd, msg, wp, lp))
        return 0;

    switch (msg)
    {
    case WM_CREATE:
    {
        g_set = hwnd;
        RECT rc;
        GetClientRect(hwnd, &rc);
        g_pw = rc.right;
        g_ph = rc.bottom;
        BITMAPINFO bi;
        memset(&bi, 0, sizeof(bi));
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = g_pw;
        bi.bmiHeader.biHeight = -g_ph;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        HDC sdc = GetDC(hwnd);
        g_mem = CreateCompatibleDC(sdc);
        g_dib = CreateDIBSection(sdc, &bi, DIB_RGB_COLORS, (void **)&g_px, NULL, 0);
        ReleaseDC(hwnd, sdc);
        if (!g_dib || !g_px)
        {
            g_set = NULL;
            return -1;
        }
        g_oldBmp = (HBITMAP)SelectObject(g_mem, g_dib);
        g_autoStart = g_first ? FALSE : AutoStartGet();
        g_hoverId = g_pressId = g_focusId = W_NONE;
        g_kbd = FALSE;
        ApplyTheme();
        return 0;
    }

    case WM_GETMINMAXINFO:
    {
        MINMAXINFO *mmi = (MINMAXINFO *)lp;
        DWORD st = (DWORD)GetWindowLongPtrW(hwnd, GWL_STYLE);
        DWORD exs = (DWORD)GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
        RECT r = {0, 0, S(g_first ? WIN_W_DEF : WIN_W_MIN), S(WIN_H_MIN)};
        AdjustWindowRectEx(&r, st, FALSE, exs);
        mmi->ptMinTrackSize.x = r.right - r.left;
        mmi->ptMinTrackSize.y = r.bottom - r.top;
        return 0;
    }

    case WM_SIZE:
    {
        if (wp == SIZE_MINIMIZED)
            return 0;
        int cw = LOWORD(lp), ch = HIWORD(lp);
        if (cw <= 0 || ch <= 0)
            return 0;
        ResizeBackBuffer(hwnd, cw, ch);
        /* 論理サイズ。切り上げて、描画範囲がバッファ全体を覆うようにする */
        g_winW = (int)ceilf(g_pw / g_dpi - 0.01f);
        g_winH = (int)ceilf(g_ph / g_dpi - 0.01f);
        InvalidateRect(hwnd, NULL, FALSE);
        UpdateWindow(hwnd);
        return 0;
    }

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        if (g_mem && g_px)
        {
            DrawAll();
            ApplyGlassAlpha();
            BitBlt(dc, 0, 0, g_pw, g_ph, g_mem, 0, 0, SRCCOPY);
            BOOL anim = FALSE;
            for (int i = 0; i < ANIM_N; i++)
                if (g_ainit[i] && fabsf(g_at[i] - g_av[i]) > (i >= SCROLL_ANIM ? 0.05f : 0.003f))
                    anim = TRUE;
            if (anim && !g_animRun)
            {
                g_animRun = TRUE;
                QueryPerformanceCounter(&g_animLast);
                SetTimer(hwnd, TIMER_ANIM, 8, NULL); /* 16ms だと実際は約31msおき (タイマーの刻みが約15.6ms) になるので、短めにして刻みに任せる */
            }
        }
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_TIMER:
        if (wp == TIMER_ANIM)
        {
            BOOL any = FALSE;
            LARGE_INTEGER now, fq;
            QueryPerformanceCounter(&now);
            QueryPerformanceFrequency(&fq);
            float dt = (float)((double)(now.QuadPart - g_animLast.QuadPart) / (double)fq.QuadPart);
            g_animLast = now;
            dt = Clampf(dt, 0.001f, 0.05f); /* 経過時間で進める: 描画が遅れたコマがあっても、動きの速さが変わらない */
            float kScroll = 1.0f - expf(-dt / 0.064f), kOther = 1.0f - expf(-dt / 0.030f);
            for (int i = 0; i < ANIM_N; i++)
            {
                float d = g_at[i] - g_av[i];
                if (fabsf(d) > (i >= SCROLL_ANIM ? 0.05f : 0.003f))
                {
                    g_av[i] += d * (i >= SCROLL_ANIM ? kScroll : kOther);
                    any = TRUE;
                }
                else
                    g_av[i] = g_at[i];
            }
            if (!any)
            {
                KillTimer(hwnd, TIMER_ANIM);
                g_animRun = FALSE;
            }
            InvalidateRect(hwnd, NULL, FALSE);
            UpdateWindow(hwnd); /* WM_PAINT を待たずに、今すぐ描く */
        }
        else if (wp == TIMER_FLASH)
        {
            if (SqFlashAlpha() <= 0.0f)
                KillTimer(hwnd, TIMER_FLASH);
            InvalidateRect(hwnd, NULL, FALSE);
        }
        else if (wp == TIMER_NOTICE)
        {
            if (GetTickCount() - g_noticeTick > 4500)
            {
                g_notice[0] = 0;
                KillTimer(hwnd, TIMER_NOTICE);
                InvalidateRect(hwnd, NULL, FALSE);
            }
        }
        return 0;

    case WM_MOUSEMOVE:
    {
        if (!g_tracking)
        {
            TRACKMOUSEEVENT tme = {sizeof(tme), TME_LEAVE, hwnd, 0};
            TrackMouseEvent(&tme);
            g_tracking = TRUE;
        }
        int px = GET_X_LPARAM(lp), py = GET_Y_LPARAM(lp);
        if (g_dragSlider)
        {
            for (int i = 0; i < g_nhit; i++)
                if (g_hit[i].id == g_dragId)
                {
                    SliderFromX(&g_hit[i], px, FALSE);
                    break;
                }
            return 0;
        }
        Hit *h = HitAt(px, py);
        int id = h && h->en ? h->id : W_NONE, arg = h && h->en ? h->arg : 0;
        if (id != g_hoverId || arg != g_hoverArg)
        {
            g_hoverId = id;
            g_hoverArg = arg;
            Redraw();
        }
        return 0;
    }

    case WM_MOUSELEAVE:
        g_tracking = FALSE;
        if (g_hoverId != W_NONE)
        {
            g_hoverId = W_NONE;
            Redraw();
        }
        return 0;

    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT && g_hoverId != W_NONE)
        {
            SetCursor(LoadCursor(NULL, g_hoverId == W_SQFIELD ? IDC_IBEAM : IDC_HAND));
            return TRUE;
        }
        break;

    case WM_LBUTTONDOWN:
    {
        SetFocus(hwnd);
        g_kbd = FALSE;
        Hit *h = HitAt(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        g_sqFocus = h && h->en && (h->id == W_SQFIELD || h->id == W_SQRES || h->id == W_SQCLEAR);
        if (h && h->en)
        {
            g_pressId = h->id;
            g_pressArg = h->arg;
            g_focusId = h->id;
            g_focusArg = h->arg;
            SetCapture(hwnd);
            if (h->id >= W_SL_HIDEMS && h->id <= W_SL_CORNER)
            {
                g_dragSlider = TRUE;
                g_dragId = h->id;
                SliderFromX(h, GET_X_LPARAM(lp), FALSE);
            }
        }
        else
            g_pressId = W_NONE;
        Redraw();
        return 0;
    }

    case WM_LBUTTONUP:
    {
        int px = GET_X_LPARAM(lp), py = GET_Y_LPARAM(lp);
        if (g_dragSlider)
        {
            g_dragSlider = FALSE;
            if (GetCapture() == hwnd)
                ReleaseCapture();
            SetSlider(g_dragId, SliderGet(g_dragId), TRUE);
            g_pressId = W_NONE;
            return 0;
        }
        if (GetCapture() == hwnd)
            ReleaseCapture();
        Hit *h = HitAt(px, py);
        int id = g_pressId, arg = g_pressArg;
        g_pressId = W_NONE;
        if (h && h->en && h->id == id && h->arg == arg)
        {
            Hit copy = *h;
            Activate(hwnd, &copy);
        }
        return 0;
    }

    case WM_CAPTURECHANGED:
        if (g_dragSlider)
        {
            g_dragSlider = FALSE;
            Dock_SaveSettings();
        }
        return 0;

    case WM_MOUSEWHEEL:
    {
        int d = GET_WHEEL_DELTA_WPARAM(wp);
        POINT pt = {GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
        ScreenToClient(hwnd, &pt);
        if (pt.x < S(SIDE_W))
        {
            if (g_sqLen > 0)
            {
                int tot = g_sqResN * SQ_ROW_PITCH - (SQ_ROW_PITCH - SQ_ROW_H);
                int mxr = tot > NAV_VIEW_H ? tot - NAV_VIEW_H : 0;
                g_sqTop = ClampInt(g_sqTop - d * 64 / 120, 0, mxr);
                g_hoverId = W_NONE;
                Redraw();
                return 0;
            }
            int maxScr = NAV_TOTAL > NAV_VIEW_H ? NAV_TOTAL - NAV_VIEW_H : 0;
            g_navTop = ClampInt(g_navTop - d * 64 / 120, 0, maxScr);
            g_hoverId = W_NONE;
            Redraw();
            return 0;
        }
        g_wheelAcc += d * 64.0f / 120.0f; /* 端数をためて、細かい回転も取りこぼさない */
        int whole = (int)g_wheelAcc;
        g_wheelAcc -= (float)whole;
        g_scroll[g_page] -= whole;
        int mx = g_contentH - (WIN_H - FOOT_H - HEAD_H);
        g_scroll[g_page] = ClampInt(g_scroll[g_page], 0, mx < 0 ? 0 : mx);
        Redraw();
        return 0;
    }

    case WM_CHAR:
    {
        wchar_t c = (wchar_t)wp;
        if (c < 32 || c == 127)
        {
            if (g_sqFocus && c == 8 && g_sqCaret > 0)
                SqDelete(g_sqCaret - 1);
            else if (g_sqFocus && c == 0x16)
                SqPaste(hwnd);
            return 0;
        }
        if (!g_sqFocus)
        {
            if (c == 32 || (GetKeyState(VK_CONTROL) & 0x8000))
                return 0;
            g_sqFocus = TRUE;
            g_sqCaret = g_sqLen;
        }
        SqInsert(&c, 1);
        return 0;
    }

    case WM_IME_STARTCOMPOSITION:
    {
        g_sqFocus = TRUE;
        HIMC imc = ImmGetContext(hwnd);
        if (imc)
        {
            COMPOSITIONFORM cf;
            memset(&cf, 0, sizeof(cf));
            cf.dwStyle = CFS_POINT;
            cf.ptCurrentPos.x = g_sqCaretX;
            cf.ptCurrentPos.y = g_sqCaretY;
            ImmSetCompositionWindow(imc, &cf);
            CANDIDATEFORM cd;
            memset(&cd, 0, sizeof(cd));
            cd.dwStyle = CFS_CANDIDATEPOS;
            cd.ptCurrentPos.x = g_sqCaretX;
            cd.ptCurrentPos.y = g_sqCaretY + S(26);
            ImmSetCandidateWindow(imc, &cd);
            ImmReleaseContext(hwnd, imc);
        }
        Redraw();
        break;
    }

    case WM_KEYDOWN:
    {
        if ((GetKeyState(VK_CONTROL) & 0x8000) && wp == 'F')
        {
            g_sqFocus = TRUE;
            g_sqCaret = g_sqLen;
            Redraw();
            return 0;
        }
        if (g_sqFocus)
        {
            switch (wp)
            {
            case VK_ESCAPE:
                if (g_sqLen)
                    SqClear();
                else
                {
                    g_sqFocus = FALSE;
                    Redraw();
                }
                return 0;
            case VK_RETURN:
                SqOpenCur();
                return 0;
            case VK_UP:
            case VK_DOWN:
                if (g_sqResN > 0)
                {
                    g_sqCur = ClampInt(g_sqCur + (wp == VK_UP ? -1 : 1), 0, g_sqResN - 1);
                    SqRevealRes();
                    Redraw();
                }
                return 0;
            case VK_LEFT:
                if (g_sqCaret > 0)
                    g_sqCaret--;
                Redraw();
                return 0;
            case VK_RIGHT:
                if (g_sqCaret < g_sqLen)
                    g_sqCaret++;
                Redraw();
                return 0;
            case VK_HOME:
                g_sqCaret = 0;
                Redraw();
                return 0;
            case VK_END:
                g_sqCaret = g_sqLen;
                Redraw();
                return 0;
            case VK_DELETE:
                SqDelete(g_sqCaret);
                return 0;
            case VK_SPACE:
                return 0;
            case VK_TAB:
                g_sqFocus = FALSE;
                break;
            default:
                break;
            }
        }
        switch (wp)
        {
        case VK_TAB:
            FocusMove((GetKeyState(VK_SHIFT) & 0x8000) ? -1 : 1);
            return 0;
        case VK_SPACE:
        case VK_RETURN:
        {
            Hit *h = g_kbd ? FocusedHit() : NULL;
            if (h)
            {
                Hit copy = *h;
                Activate(hwnd, &copy);
            }
            else if (wp == VK_RETURN)
            {
                Hit ok = {{0, 0, 0, 0}, W_BTN_OK, 0, TRUE, FALSE, 0, 0};
                Activate(hwnd, &ok);
            }
            return 0;
        }
        case VK_LEFT:
        case VK_RIGHT:
        {
            Hit *h = g_kbd ? FocusedHit() : NULL;
            if (!h || !h->en)
                return 0;
            int d = wp == VK_LEFT ? -1 : 1;
            if (h->id >= W_SL_HIDEMS && h->id <= W_SL_CORNER)
            {
                int mn, mx, st;
                SliderRange(h->id, &mn, &mx, &st);
                SetSlider(h->id, SliderGet(h->id) + d * st, TRUE);
            }
            else if (h->id == W_SEG_CCTHEME || h->id == W_SEG_CCVS || h->id == W_SEG_CCUD || h->id == W_SEG_CCRANGE ||
                     h->id == W_SEG_CCWSEL || h->id == W_SEG_STTHEME || h->id == W_SEG_STUD || h->id == W_SEG_STRANGE ||
                     h->id == W_SEG_STWSEL)
            {
                int n = h->id == W_SEG_STTHEME ? Stock_ThemeCount() : h->id == W_SEG_STRANGE ? Stock_RangeCount()
                                                                  : h->id == W_SEG_STWSEL    ? Stock_WidgetCount()
                                                                  : h->id == W_SEG_CCTHEME   ? Currency_ThemeCount()
                                                                                             : (h->id == W_SEG_CCRANGE ? Currency_RangeCount() : (h->id == W_SEG_CCWSEL ? Currency_WidgetCount() : 2));
                int a = ClampInt(h->arg + d, 0, n - 1);
                Hit copy = *h;
                copy.arg = a;
                g_focusArg = a;
                Activate(hwnd, &copy);
            }
            else if ((h->id >= W_SEG_INSTANCE_ZORDER_BASE &&
                      h->id < W_SEG_INSTANCE_ZORDER_BASE + W_SEG_INSTANCE_ZORDER_COUNT * W_SEG_INSTANCE_ZORDER_GROUPS) ||
                     h->id == W_SEG_THEME || h->id == W_SEG_ACCENT || h->id == W_SEG_LANGUAGE || h->id == W_SEG_COMMON_THEME || h->id == W_SEG_WIDGET_ZORDER || h->id == W_SEG_EDGE || h->id == W_SEG_DKMON || h->id == W_SEG_LNSTYLE || h->id == W_SEG_LNEDGE ||
                     h->id == W_SEG_CLSTYLE || h->id == W_SEG_CLVAR || h->id == W_SEG_DKSTYLE || h->id == W_SEG_DKTYPE || h->id == W_SEG_DKZ || h->id == W_SEG_DKSEL || h->id == W_SEG_WVAR || h->id == W_SEG_WUNIT || h->id == W_SEG_SMINT || h->id == W_SEG_NWCNT || h->id == W_SEG_CALWS)
            {
                int n = (h->id >= W_SEG_INSTANCE_ZORDER_BASE &&
                         h->id < W_SEG_INSTANCE_ZORDER_BASE + W_SEG_INSTANCE_ZORDER_COUNT * W_SEG_INSTANCE_ZORDER_GROUPS)
                            ? 2
                        : h->id == W_SEG_DKSEL         ? Dock_Count()
                        : h->id == W_SEG_DKZ           ? 2
                        : h->id == W_SEG_DKMON         ? (Dock_MonitorCount() < 4 ? Dock_MonitorCount() : 4)
                        : h->id == W_SEG_DKTYPE        ? Dock_TypeCount()
                        : h->id == W_SEG_DKSTYLE       ? Dock_StyleCount()
                        : h->id == W_SEG_THEME         ? 4
                        : h->id == W_SEG_ACCENT        ? 2
                        : h->id == W_SEG_LANGUAGE      ? 3
                        : h->id == W_SEG_COMMON_THEME  ? 4
                        : h->id == W_SEG_WIDGET_ZORDER ? 2
                        : h->id == W_SEG_SMINT         ? 3
                                                       : ((h->id == W_SEG_LNSTYLE || h->id == W_SEG_CLSTYLE || h->id == W_SEG_WUNIT || h->id == W_SEG_CALWS) ? 2 : (h->id == W_SEG_WVAR ? Weather_VariantCount() : (h->id == W_SEG_CLVAR ? Clock_VariantCount(Clock_GetStyle()) : 4)));
                int a = ClampInt(h->arg + d, 0, n - 1);
                Hit copy = *h;
                copy.arg = a;
                g_focusArg = a;
                Activate(hwnd, &copy);
            }
            return 0;
        }
        case VK_ESCAPE:
            if (g_first)
                return 0;
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    }

    case WM_SETTINGCHANGE:
        if (g_theme == 0)
            ApplyTheme();
        break;

    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        KillTimer(hwnd, TIMER_ANIM);
        g_animRun = FALSE;
        KillTimer(hwnd, TIMER_NOTICE);
        KillTimer(hwnd, TIMER_FLASH);
        if (g_mem && g_oldBmp)
            SelectObject(g_mem, g_oldBmp);
        if (g_dib)
            DeleteObject(g_dib);
        if (g_mem)
            DeleteDC(g_mem);
        g_dib = NULL;
        g_mem = NULL;
        g_px = NULL;
        free(g_bg);
        g_bg = NULL;
        g_bgLen = 0;
        g_set = NULL;
        g_dragSlider = FALSE;
        g_notice[0] = 0;
        memset(g_ainit, 0, sizeof(g_ainit));
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void OpenSettingsWindow(int page)
{
    g_navSeen = -1;
    g_sqQ[0] = 0;
    g_sqLen = g_sqCaret = g_sqResN = 0;
    g_sqFocus = FALSE;
    g_sqDirty = TRUE;
    g_flashPage = -1;
    if (page >= 0)
    {
        g_page = page == PAGE_GITHUB ? PAGE_GENERAL : ClampInt(page, 0, PAGE_COUNT - 1);
    }
    if (g_set)
    {
        ShowWindow(g_set, SW_SHOWNORMAL);
        SetForegroundWindow(g_set);
        Redraw();
        return;
    }
    static BOOL reg = FALSE;
    if (!reg)
    {
        WNDCLASSEXW wc;
        memset(&wc, 0, sizeof(wc));
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = SettingsProc;
        wc.hInstance = g_hInst;
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground = NULL;
        wc.hIcon = g_icon;
        wc.hIconSm = g_iconSm;
        wc.lpszClassName = L"PromDockSettingsWnd";
        RegisterClassExW(&wc);
        reg = TRUE;
    }
    DWORD style = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_THICKFRAME;
    DWORD ex = WS_EX_TOPMOST;
    RECT wa;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    /* 前回のサイズを引き継ぐ。ただし作業領域からはみ出さないようにする */
    {
        RECT lim = {0, 0, 0, 0};
        AdjustWindowRectEx(&lim, style, FALSE, ex);
        int maxCW = (wa.right - wa.left) - (lim.right - lim.left);
        int maxCH = (wa.bottom - wa.top) - (lim.bottom - lim.top);
        int minW = g_first ? WIN_W_DEF : WIN_W_MIN;
        if (S(g_winW) > maxCW)
            g_winW = (int)(maxCW / g_dpi);
        if (S(g_winH) > maxCH)
            g_winH = (int)(maxCH / g_dpi);
        g_winW = ClampInt(g_winW, minW, 100000);
        g_winH = ClampInt(g_winH, WIN_H_MIN, 100000);
    }
    RECT rc = {0, 0, S(WIN_W), S(WIN_H)};
    AdjustWindowRectEx(&rc, style, FALSE, ex);
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    int x = wa.left + ((wa.right - wa.left) - w) / 2, y = wa.top + ((wa.bottom - wa.top) - h) / 2;
    if (y < wa.top)
        y = wa.top;
    g_set = CreateWindowExW(ex, L"PromDockSettingsWnd", L"PromDock 設定", style, x, y, w, h, NULL, NULL, g_hInst, NULL);
    if (!g_set)
        return;
    SendMessageW(g_set, WM_SETICON, ICON_SMALL, (LPARAM)g_iconSm);
    SendMessageW(g_set, WM_SETICON, ICON_BIG, (LPARAM)g_icon);
    ShowWindow(g_set, SW_SHOWNORMAL);
    UpdateWindow(g_set);
    SetForegroundWindow(g_set);
}

BOOL Settings_IsDark(void) { return g_theme >= 2 ? TRUE : (g_theme == 1 ? FALSE : SystemIsDark()); }

void Settings_Open(void) { OpenSettingsWindow(-1); }
void Settings_OpenPage(int page) { OpenSettingsWindow(page); }

BOOL Settings_PreTranslate(MSG *m)
{
    (void)m;
    return FALSE;
}

void Settings_RefreshSearchBar(void) { Redraw(); }
void Settings_RefreshPhotoFrame(void) { Redraw(); }
void Settings_RefreshClock(void) { Redraw(); }
void Settings_RefreshWeather(void) { Redraw(); }
void Settings_RefreshSysMon(void) { Redraw(); }
void Settings_RefreshMemo(void) { Redraw(); }
void Settings_RefreshViewfolder(void) { Redraw(); }
void Settings_RefreshCurrency(void) { Redraw(); }
void Settings_RefreshStock(void) { Redraw(); }
void Settings_RefreshNews(void) { Redraw(); }
void Settings_RefreshCalendar(void) { Redraw(); }

static void AddTray(void)
{
    NOTIFYICONDATAW nid;
    memset(&nid, 0, sizeof(nid));
    nid.cbSize = sizeof(nid);
    nid.hWnd = g_host;
    nid.uID = 1;
    nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    nid.uCallbackMessage = WM_TRAY;
    nid.hIcon = g_iconSm ? g_iconSm : LoadIconW(NULL, IDI_APPLICATION);
    wcscpy(nid.szTip, L"PromDock");
    g_trayAdded = Shell_NotifyIconW(NIM_ADD, &nid);
}

static void DelTray(void)
{
    if (!g_trayAdded)
        return;
    NOTIFYICONDATAW nid;
    memset(&nid, 0, sizeof(nid));
    nid.cbSize = sizeof(nid);
    nid.hWnd = g_host;
    nid.uID = 1;
    Shell_NotifyIconW(NIM_DELETE, &nid);
    g_trayAdded = FALSE;
}

static void ShowTrayMenu(HWND hwnd)
{
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, 1, L"アプリ設定…");
    AppendMenuW(menu, MF_STRING | (g_lnOn ? 0 : MF_GRAYED), 2, L"ランチャーを開く / 閉じる");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, 3, L"PromDock を終了");
    POINT pt;
    GetCursorPos(&pt);
    SetForegroundWindow(hwnd);
    int cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, hwnd, NULL);
    DestroyMenu(menu);
    PostMessageW(hwnd, WM_NULL, 0, 0);
    if (cmd == 1)
        OpenSettingsWindow(-1);
    else if (cmd == 2)
        Launcher_Toggle();
    else if (cmd == 3)
        Dock_Quit();
}

static LRESULT CALLBACK HostProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (Updater_HandleMessage(hwnd, msg, wp, lp))
        return 0;

    if (g_msgTaskbar && msg == g_msgTaskbar)
    {
        g_trayAdded = FALSE;
        AddTray();
        return 0;
    }
    switch (msg)
    {
    case WM_TRAY:
        if (LOWORD(lp) == WM_LBUTTONUP || LOWORD(lp) == WM_LBUTTONDBLCLK)
            OpenSettingsWindow(-1);
        else if (LOWORD(lp) == WM_RBUTTONUP)
            ShowTrayMenu(hwnd);
        return 0;
    case WM_SHOWSETTINGS:
        OpenSettingsWindow(-1);
        return 0;
    case WM_QUERYENDSESSION:
        return TRUE;
    case WM_ENDSESSION:
        if (wp)
            Dock_Quit();
        return 0;
    case WM_CLOSE:
        Dock_Quit();
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static HFONT MakeFont(const LOGFONTW *base, int px, int weight)
{
    LOGFONTW lf = *base;
    lf.lfHeight = -S(px);
    lf.lfWidth = 0;
    lf.lfWeight = weight;
    lf.lfQuality = CLEARTYPE_QUALITY;
    return CreateFontIndirectW(&lf);
}

BOOL Settings_Init(HINSTANCE hInst)
{
    g_hInst = hInst;

    g_mutex = CreateMutexW(NULL, FALSE, L"PromDockSingleton");
    if (GetLastError() == ERROR_ALREADY_EXISTS)
    {
        HWND other = FindWindowW(L"PromDockHostWnd", NULL);
        if (other)
        {
            AllowSetForegroundWindow(ASFW_ANY);
            if (PostMessageW(other, WM_SHOWSETTINGS, 0, 0))
            {
                CloseHandle(g_mutex);
                g_mutex = NULL;
                return FALSE;
            }
        }
        CloseHandle(g_mutex);
        g_mutex = NULL;
        Locale_MessageBoxW(NULL,
                           L"PromDock は起動中ですが、制御ウィンドウが見つかりません。タスク マネージャーで PromDock.exe を終了してから、もう一度起動してください。",
                           L"PromDock", MB_OK | MB_ICONWARNING);
        return FALSE;
    }

    g_discordMark = LoadBitmapW(hInst, MAKEINTRESOURCEW(IDB_DISCORD_MARK));

    HDC scr = GetDC(NULL);
    g_dpi = GetDeviceCaps(scr, LOGPIXELSX) / 96.0f;
    ReleaseDC(NULL, scr);

    GetModuleFileNameW(NULL, g_ini, MAX_PATH);
    wchar_t *slash = wcsrchr(g_ini, L'\\');
    if (slash)
        wcscpy(slash + 1, L"settings.ini");
    else
        wcscpy(g_ini, L"settings.ini");

    {
        RECT wa;
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
        float maxH = (float)(wa.bottom - wa.top - GetSystemMetrics(SM_CYCAPTION) - 2 * GetSystemMetrics(SM_CYFRAME) - 8);
        float maxW = (float)(wa.right - wa.left - 2 * GetSystemMetrics(SM_CXFRAME) - 8);
        float lim = fminf(maxW / WIN_W_DEF, maxH / WIN_H_DEF);
        if (lim > 0.5f && g_dpi > lim)
            g_dpi = lim;
    }

    g_icon = LoadAppIco(GetSystemMetrics(SM_CXICON));
    g_iconSm = LoadAppIco(GetSystemMetrics(SM_CXSMICON));
    if (!g_icon)
        g_icon = MakeAppIcon();
    if (!g_iconSm)
        g_iconSm = g_icon;
    NONCLIENTMETRICSW ncm;
    memset(&ncm, 0, sizeof(ncm));
    ncm.cbSize = sizeof(ncm);
    SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0);
    g_fBody = MakeFont(&ncm.lfMessageFont, 15, FW_NORMAL);
    g_fSmall = MakeFont(&ncm.lfMessageFont, 12, FW_NORMAL);
    g_fBtn = MakeFont(&ncm.lfMessageFont, 14, FW_NORMAL);
    g_fSec = MakeFont(&ncm.lfMessageFont, 15, FW_SEMIBOLD);
    g_fApp = MakeFont(&ncm.lfMessageFont, 18, FW_BOLD);
    g_fHead = MakeFont(&ncm.lfMessageFont, 28, FW_BOLD);

    WNDCLASSEXW hc;
    memset(&hc, 0, sizeof(hc));
    hc.cbSize = sizeof(hc);
    hc.lpfnWndProc = HostProc;
    hc.hInstance = hInst;
    hc.lpszClassName = L"PromDockHostWnd";
    RegisterClassExW(&hc);
    g_host = CreateWindowExW(0, hc.lpszClassName, L"PromDockHost", WS_POPUP, 0, 0, 0, 0, NULL, NULL, hInst, NULL);
    g_msgTaskbar = RegisterWindowMessageW(L"TaskbarCreated");

    g_first = GetFileAttributesW(g_ini) == INVALID_FILE_ATTRIBUTES;
    if (!g_first)
        LoadSettings();
    g_sbBrowser = g_sbEngine = 0;

    if (g_first)
    {

        OpenSettingsWindow(PAGE_GENERAL);
        MSG m;
        while (g_set && GetMessageW(&m, NULL, 0, 0) > 0)
        {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        if (!g_accepted)
        {
            Settings_Shutdown();
            return FALSE;
        }
        g_first = FALSE;
    }

    AddTray();
    Wallpaper_Init(hInst);
    Updater_CheckOnStartup(g_host);
    return TRUE;
}

void Settings_Shutdown(void)
{
    Wallpaper_Shutdown();
    DelTray();
    if (g_set)
        DestroyWindow(g_set);
    if (g_host)
        DestroyWindow(g_host);
    g_set = g_host = NULL;
    if (g_iconSm && g_iconSm != g_icon)
        DestroyIcon(g_iconSm);
    if (g_icon)
        DestroyIcon(g_icon);
    g_iconSm = NULL;
    if (g_discordMark)
        DeleteObject(g_discordMark);
    g_discordMark = NULL;
    HFONT *fs[] = {&g_fBody, &g_fSmall, &g_fSec, &g_fHead, &g_fApp, &g_fBtn};
    for (int i = 0; i < 6; i++)
        if (*fs[i])
        {
            DeleteObject(*fs[i]);
            *fs[i] = NULL;
        }
    g_icon = NULL;
    if (g_mutex)
    {
        CloseHandle(g_mutex);
        g_mutex = NULL;
    }
}