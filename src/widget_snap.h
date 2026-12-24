/* widget_snap.h - ウィジェット同士の位置・大きさをそろえる共通のスナップ処理
 *
 * ドラッグ中に呼ぶだけで、同じアプリ内の他のウィジェット (ドック・ランチャー・検索バー・
 * 画像・時計・メモ・ビューなど) と画面の端に、端どうし・中心どうしが吸着し、
 * そろった位置にガイド線を出します。 Alt キーを押している間はスナップを無効にします。
 *
 * 対象のウィジェットは自動で見つけます (同じプロセスの、表示中で、タイトルバーの無い
 * トップレベルウィンドウ)。 対象から外したいウィンドウには WidgetSnap_Exclude() を呼びます。
 */
#ifndef WIDGET_SNAP_H
#define WIDGET_SNAP_H

#include <windows.h>

#ifdef __cplusplus
extern "C"
{
#endif

    /* 移動中: 動かそうとしている左上の位置 (画面座標) を、そろう位置へ補正する */
    void WidgetSnap_Move(HWND self, int *x, int *y);

    /* 大きさ変更中: 左上 (left, top) は固定。 提案された幅・高さを補正する (使わない方は NULL) */
    void WidgetSnap_Size(HWND self, int left, int top, int *w, int *h);

    /* ネイティブの移動 (HTCAPTION) 中: WM_MOVING の lParam (RECT*) をそのまま渡す */
    void WidgetSnap_Moving(HWND self, RECT *rc);

    /* ネイティブの大きさ変更中: WM_SIZING の wParam (辺) と lParam (RECT*) を渡す */
    void WidgetSnap_Sizing(HWND self, UINT edge, RECT *rc);

    /* ウィンドウの縁にある発光・影の余白 (px)。 見た目の矩形でそろえたいウィジェットが、作成時と余白が変わるときに呼ぶ */
    void WidgetSnap_SetInset(HWND hwnd, int px);
    /* 4辺ばらばらの余白 (左・上・右・下) */
    void WidgetSnap_SetInsets(HWND hwnd, int l, int t, int r, int b);

    /* ドラッグが終わったら呼ぶ (ガイド線を消す) */
    void WidgetSnap_End(void);

    /* スナップ全体のオン/オフ (既定はオン) */
    void WidgetSnap_SetEnabled(BOOL on);
    BOOL WidgetSnap_GetEnabled(void);

    /* このウィンドウを他のウィジェットのスナップ対象から外す / 戻す */
    void WidgetSnap_Exclude(HWND hwnd, BOOL exclude);

    /* ガイド線のウィンドウを破棄する (終了時。呼ばなくても終了時に消えます) */
    void WidgetSnap_Shutdown(void);

#ifdef __cplusplus
}
#endif

#endif
