/* widget_style.h - ウィジェット共通の見た目 (角丸の統一) */
#ifndef WIDGET_STYLE_H
#define WIDGET_STYLE_H

#include <windows.h>

/* 角丸を統一するか (既定: オフ = 各デザインの角丸のまま) */
BOOL WidgetStyle_GetUnify(void);
void WidgetStyle_SetUnify(BOOL on);

/* 統一したときの角丸の大きさ (論理px, 0〜WIDGET_CORNER_MAX)。0 で角丸なし */
#define WIDGET_CORNER_MAX 40
int WidgetStyle_GetCorner(void);
void WidgetStyle_SetCorner(int px);

/* defPx: そのデザイン本来の角丸 (論理px)。
   統一がオンで defPx > 0 のときだけ TRUE。defPx <= 0 の「四角」デザインは四角のまま残す */
BOOL WidgetStyle_Applies(float defPx);

#endif
