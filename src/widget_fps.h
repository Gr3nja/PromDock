#ifndef PROMDOCK_WIDGET_FPS_H
#define PROMDOCK_WIDGET_FPS_H

typedef enum
{
    WIDGET_FPS_DOCK,
    WIDGET_FPS_LAUNCHER,
    WIDGET_FPS_SEARCH,
    WIDGET_FPS_PHOTO,
    WIDGET_FPS_CLOCK,
    WIDGET_FPS_WEATHER,
    WIDGET_FPS_WALLPAPER,
    WIDGET_FPS_SYSMON,
    WIDGET_FPS_MEMO,
    WIDGET_FPS_VIEW,
    WIDGET_FPS_CURRENCY,
    WIDGET_FPS_NEWS,
    WIDGET_FPS_CALENDAR,
    WIDGET_FPS_STOCK,
    WIDGET_FPS_COUNT
} WidgetFpsType;

int Settings_GetWidgetFps(WidgetFpsType type);
int Settings_GetWidgetFpsMode(WidgetFpsType type);
int Settings_GetWidgetFpsInterval(WidgetFpsType type, int minimumInterval);

#endif
