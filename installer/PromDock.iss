; PromDock インストーラー (Inno Setup 6)
; Installer configuration for PromDock.
; 事前に scripts\build.bat を実行して build\PromDock.exe を作っておくこと

#define MyAppName      "PromDock"
#define MyAppVersion   "1.3.14"
#define MyAppPublisher "Gr3nja"
#define MyAppExeName   "PromDock.exe"

[Setup]
; AppId は固有のGUIDに変更推奨 (Tools → Generate GUID)。一度決めたら変えないこと
AppId={{8F3B6A52-4C1D-4E7A-9B2F-5D0A1C7E3B91}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
; promdock.txt (設定) を exe と同じ場所に書くため、書き込み可能なユーザー領域に入れる
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
UninstallDisplayIcon={app}\{#MyAppExeName}
OutputDir=..\output
; scripts\make_installer.bat がアイコンを見つけたときだけインストーラーのアイコンに使う
#ifdef UseIcon
SetupIconFile=..\resources\promdock.ico
#endif
OutputBaseFilename=PromDock_Setup_{#MyAppVersion}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
; 起動中だとexeを上書きできないため、終了を促す
CloseApplications=yes

[Languages]
Name: "japanese"; MessagesFile: "compiler:Languages\Japanese.isl"
Name: "english";  MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked
Name: "startup"; Description: "Windows 起動時に PromDock を自動起動する"; GroupDescription: "その他:"; Flags: unchecked

[Files]
Source: "..\build\PromDock.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; DestName: "LICENSE.txt"; Flags: ignoreversion

; VC++ ランタイムを同梱する場合のみ有効化 (vc_redist.x64.exe を redist\ に置く)
; Source: "redist\vc_redist.x64.exe"; DestDir: "{tmp}"; Flags: deleteafterinstall

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon
Name: "{userstartup}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Tasks: startup

[Run]
; Filename: "{tmp}\vc_redist.x64.exe"; Parameters: "/install /quiet /norestart"; StatusMsg: "VC++ ランタイムをインストール中..."; Check: NeedsVCRedist
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#MyAppName}}"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
; 実行時に作られる設定ファイルも削除
Type: files; Name: "{app}\promdock.txt"
Type: dirifempty; Name: "{app}"

[UninstallRun]
; アンインストール前に起動中のPromDockを終了
Filename: "{sys}\taskkill.exe"; Parameters: "/f /im {#MyAppExeName}"; Flags: runhidden; RunOnceId: "KillPromDock"

[Code]
// VC++ ランタイム同梱を有効にする場合用 (x64 のレジストリで判定)
function NeedsVCRedist: Boolean;
var
  Installed: Cardinal;
begin
  Result := not (RegQueryDWordValue(HKLM64, 'SOFTWARE\Microsoft\VisualStudio\14.0\VC\Runtimes\x64', 'Installed', Installed) and (Installed = 1));
end;
