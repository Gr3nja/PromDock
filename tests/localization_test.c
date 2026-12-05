#include <wchar.h>
#include "../src/localization.h"

int main(void)
{
    const wchar_t *unknown = L"Untranslated string";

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
        wcscmp(Locale_Translate(L"最前列"), L"Always on top") != 0 ||
        wcscmp(Locale_Translate(L"最奥"), L"Behind windows") != 0 ||
        wcscmp(Locale_Translate(L"デスクトップの画像を右クリックすると、大きさの変更や削除もできます。重なり順は画像ごとに設定できます (初期設定は最奥です)。"),
               L"Right-click a desktop image to resize or remove it. Set the stacking order for each image individually (behind windows by default).") != 0 ||
        wcscmp(Locale_Translate(L"共通テーマ"), L"Shared widget theme") != 0 ||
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

    Locale_SetMode(LOCALE_JAPANESE);
    if (Locale_GetMode() != LOCALE_JAPANESE ||
        wcscmp(Locale_Translate(L"全般"), L"全般") != 0)
        return 2;

    Locale_SetMode(-1);
    if (Locale_GetMode() != LOCALE_ENGLISH)
        return 3;

    return 0;
}
