# PromDock

Windows 向けのデスクトップドックとランチャー、各種ウィジェットです。

## 導入方法
### Step1：DownloadZipからダウンロードをしてください。
<img width="731" height="327" alt="image" src="https://github.com/user-attachments/assets/90e356b3-6ed6-4a7c-8cde-efc80477c2d3" />

### Step2：解凍してから、installerフォルダーを開いてください。
<img width="701" height="279" alt="image" src="https://github.com/user-attachments/assets/8d18df20-c28e-4b64-85b5-b28e8506d0e6" />

### Step3：最新のインストーラを選択し、実行してください。
<img width="678" height="200" alt="image" src="https://github.com/user-attachments/assets/b52640b7-0058-439a-80f1-18303091fe2e" />

## その他
### 言語を変更するには？
General（もしくは全般）の奥の欄にある、Appearance（外見）欄から変更可能です。
<img width="744" height="617" alt="image" src="https://github.com/user-attachments/assets/cc0215e0-3ebb-4f22-b816-2aec83ce9e8d" />


## ビルド

Visual Studio または Visual Studio Build Tools の C++ ワークロードが必要です。
リポジトリのルートから次を実行します。

```bat
scripts\build.bat
```

実行ファイルは `build\PromDock.exe` に生成されます。ビルド後に起動する場合:

```bat
scripts\build.bat run
```

Inno Setup 6 がインストールされていれば、次でインストーラーも作成できます。

```bat
scripts\make_installer.bat
```

インストーラーはリポジトリ直下の `output\PromDock_Setup_<バージョン>.exe` に生成されます。

既定の表示言語は English です。設定画面の「外観」から「自動」「日本語」「English」を選択でき、選択内容は保存されます。
設定画面の「アプリ情報」にはバージョン、Discord サーバーへのリンク、MIT License を表示します。
「全般」>「外観」の共通テーマから、対応するウィジェットのデザインをネオン・オーロラ・ノワールに一括変更できます。「デフォルト」を選ぶと各ウィジェットの標準デザインに戻ります。
試験的なアニメーション壁紙は初期状態ではオフですが、オン・オフの選択は次回起動にも引き継がれます。
Discord シンボルは[公式ブランド素材](https://discord.com/branding)を使用しています。Discord は Discord, Inc. の商標です。

## アップデート

PromDock は起動時（前回の確認から24時間以上経過している場合）と、起動中は24時間ごとに GitHub Releases をバックグラウンドで確認し、新しいバージョンがあれば更新するか確認します。「全般」>「システム」>「更新する」または「アプリ情報」>「更新を確認」から手動確認もできます。更新に同意すると、公式リリースのインストーラーをダウンロードして起動します。

更新を配布するには、`PromDock_Setup_<バージョン>.exe` を添付した GitHub Release を公開してください。タグは `v1.4.26` のような3要素のバージョン形式にします。ダウンロードに失敗した場合は、表示された処理段階・HTTP ステータス・Windows エラー番号を確認してください。インストーラーがアプリを終了できない場合は、PromDockを通常終了してから再試行してください。

各ウィジェットの設定ページで、種類ごとに5〜120 FPSを5 FPS刻みで設定できます。「上限」では指定値を超えないよう描画し、「固定」ではアニメーションを指定FPSで描画します。GIF・動画は元の再生速度を保ち、必要に応じて同じフレームを繰り返し表示します。値は同種の全ウィジェットに適用され、データ取得間隔は変わりません。

設定画面の「GitHub」から公開リポジトリを選び、スター数・フォーク数・Issue数・説明・Contribution Graphをデスクトップに表示できます。カードとグラフには複数のデザインを選べます。GitHub APIと公開プロフィールページから30分ごとに更新します。プライベートリポジトリやログインは未対応です。

ローカライズ処理のテストは x64 Native Tools Command Prompt for Visual Studio から `scripts\test_localization.bat` を実行してください。
更新情報の受け渡しテストは `scripts\test_updater.bat` で実行できます。

## ディレクトリ構成

- `src\` — アプリケーションの C ソース
- `resources\` — アイコンと Windows リソース定義
- `scripts\` — ビルドおよびインストーラー作成スクリプト
- `installer\` — Inno Setup 定義と配布用インストーラー
- `docs\archive\` — 旧コメント資料
