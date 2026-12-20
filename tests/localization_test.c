#include <wchar.h>
#include "../src/localization.h"

int main(void)
{
    const wchar_t *unknown = L"Untranslated string";
    wchar_t updatePrompt[128];
    wchar_t downloadError[256];

    if (Locale_GetMode() != LOCALE_ENGLISH || !Locale_IsEnglish())
        return 4;

    Locale_SetMode(LOCALE_ENGLISH);
    if (Locale_GetMode() != LOCALE_ENGLISH ||
        wcscmp(Locale_Translate(L"全般"), L"General") != 0 ||
        wcscmp(Locale_Translate(L"キー %d"), L"Key %d") != 0 ||
        wcscmp(Locale_Translate(L"%d月%d日\n%s"), L"%d/%d\n%s") != 0 ||
        wcscmp(Locale_Translate(L" (未検出)"), L" (not found)") != 0 ||
        wcscmp(Locale_Translate(L"アプリ情報"), L"App information") != 0 ||
        wcscmp(Locale_Translate(L"ライセンス全文"), L"View full license") != 0 ||
        wcscmp(Locale_Translate(L"更新を確認"), L"Check for updates") != 0 ||
        wcscmp(Locale_Translate(L"更新する"), L"Update now") != 0 ||
        wcscmp(Locale_Translate(L"PromDock の更新"), L"Update PromDock") != 0 ||
        wcscmp(Locale_Translate(L"PromDock は起動中ですが、制御ウィンドウが見つかりません。タスク マネージャーで PromDock.exe を終了してから、もう一度起動してください。"),
               L"PromDock is already running, but its control window is unavailable. End PromDock.exe in Task Manager, then start it again.") != 0 ||
        wcscmp(Locale_Translate(L"アップデート"), L"Updates") != 0 ||
        wcscmp(Locale_Translate(L"ネットワーク通信"), L"Network request") != 0 ||
        wcscmp(Locale_Translate(L"URL の確認"), L"URL validation") != 0 ||
        wcscmp(Locale_Translate(L"新しいバージョン %s が公開されています (現在: %s)。アップデートしますか？"),
               L"Version %s is available (current: %s). Would you like to update?") != 0 ||
        wcscmp(Locale_Translate(L"アップデートのダウンロードに失敗しました。\n処理段階: %s\nHTTP ステータス: %lu\nWindows エラー: %lu\nこの情報をサポートにお知らせください。"),
               L"Update download failed.\nStage: %s\nHTTP status: %lu\nWindows error: %lu\nPlease share this information with support.") != 0 ||
        wcscmp(Locale_Translate(L"最前列"), L"Always on top") != 0 ||
        wcscmp(Locale_Translate(L"最奥"), L"Behind windows") != 0 ||
        wcscmp(Locale_Translate(L"デスクトップの画像を右クリックすると、大きさの変更や削除もできます。重なり順は画像ごとに設定できます (初期設定は最奥です)。"),
               L"Right-click a desktop image to resize or remove it. Set the stacking order for each image individually (behind windows by default).") != 0 ||
        wcscmp(Locale_Translate(L"共通テーマ"), L"Shared widget theme") != 0 ||
        wcscmp(Locale_Translate(L"公開リポジトリ"), L"Public repository") != 0 ||
        wcscmp(Locale_Translate(L"ウィジェットのデザイン"), L"Widget design") != 0 ||
        wcscmp(Locale_Translate(L"カードの配色と文字色を切り替えます"),
               L"Switch the card colors and text colors.") != 0 ||
        wcscmp(Locale_Translate(L"Contribution Graph"), L"Contribution graph") != 0 ||
        wcscmp(Locale_Translate(L"活動グラフの配色を切り替えます"),
               L"Switch the contribution graph colors.") != 0 ||
        wcscmp(Locale_Translate(L"Sunset"), L"Sunset") != 0 ||
        wcscmp(Locale_Translate(L"GitHubリポジトリ"), L"GitHub repository") != 0 ||
        wcscmp(Locale_Translate(L"owner/repository の形式で入力してください。"),
               L"Enter the repository in owner/repository format.") != 0 ||
        wcscmp(Locale_Translate(L"リポジトリを変更"), L"Change repository") != 0 ||
        wcscmp(Locale_Translate(L"取得に失敗しました"), L"Retrieval failed") != 0 ||
        wcscmp(Locale_Translate(L"スター"), L"Stars") != 0 ||
        wcscmp(Locale_Translate(L"フォーク"), L"Forks") != 0 ||
        wcscmp(Locale_Translate(L"最終更新"), L"Last updated") != 0 ||
        wcscmp(Locale_Translate(L"描画性能"), L"Rendering performance") != 0 ||
        wcscmp(Locale_Translate(L"FPSモード"), L"FPS mode") != 0 ||
        wcscmp(Locale_Translate(L"上限または固定の描画モードを選びます"),
               L"Choose a maximum or fixed frame-rate mode.") != 0 ||
        wcscmp(Locale_Translate(L"上限"), L"Maximum") != 0 ||
        wcscmp(Locale_Translate(L"固定"), L"Fixed") != 0 ||
        wcscmp(Locale_Translate(L"同じ種類の全ウィジェットに適用。データ取得間隔は変わりません"),
               L"Applies to all widgets of this type. Data refresh intervals are unchanged.") != 0 ||
        wcscmp(Locale_Translate(L"5〜120 FPS。高いほどなめらかですが、CPU を多く使います"),
               L"5-120 FPS. Higher values look smoother but use more CPU.") != 0 ||
        wcscmp(Locale_Translate(L"ウィジェットの重なり順"), L"Widget stacking order") != 0 ||
        wcscmp(Locale_Translate(L"このウィジェットの表示位置を設定します。"),
               L"Choose this widget's stacking position.") != 0 ||
        wcscmp(Locale_Translate(L"デフォルト"), L"Default") != 0 ||
        wcscmp(Locale_Translate(L"初期状態はオフです。選択は次回起動にも引き継がれます。"),
               L"Off by default. Your choice is remembered on the next launch.") != 0 ||
        wcscmp(Locale_Translate(L"テーマを一括適用します。デフォルトで標準デザインに戻します。"),
               L"Apply a theme to supported widgets. Default restores their standard designs.") != 0 ||
        wcscmp(Locale_Translate(L"共通テーマを一括適用しました。"), L"Applied the shared theme to supported widgets.") != 0 ||
        Locale_Translate(unknown) != unknown)
        return 1;

    if (Locale_Snwprintf(updatePrompt, sizeof(updatePrompt) / sizeof(updatePrompt[0]),
                         L"新しいバージョン %s が公開されています (現在: %s)。アップデートしますか？",
                         L"1.4.27", L"1.4.26") <= 0 ||
        wcscmp(updatePrompt, L"Version 1.4.27 is available (current: 1.4.26). Would you like to update?") != 0)
        return 5;

    if (Locale_Snwprintf(downloadError, sizeof(downloadError) / sizeof(downloadError[0]),
                         L"アップデートのダウンロードに失敗しました。\n処理段階: %s\nHTTP ステータス: %lu\nWindows エラー: %lu\nこの情報をサポートにお知らせください。",
                         Locale_Translate(L"ネットワーク通信"), 0UL, 12007UL) <= 0 ||
        wcscmp(downloadError, L"Update download failed.\nStage: Network request\nHTTP status: 0\nWindows error: 12007\nPlease share this information with support.") != 0)
        return 6;

    Locale_SetMode(LOCALE_JAPANESE);
    if (Locale_GetMode() != LOCALE_JAPANESE ||
        wcscmp(Locale_Translate(L"全般"), L"全般") != 0)
        return 2;

    Locale_SetMode(-1);
    if (Locale_GetMode() != LOCALE_ENGLISH)
        return 3;

    return 0;
}
