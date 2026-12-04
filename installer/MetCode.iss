; Inno Setup 6 — установщик MetCode Air 3.1 / METEOR 2.4
; Сборка: открыть этот файл в Inno Setup Compiler или запустить build_installer.bat
; Перед сборкой выполните deploy.bat, чтобы появилась папка ..\dist\MetCode.

#define MyAppName "MetCode Air"
#define MyAppVersion "3.1.0"
#define MyAppPublisher "MetCode"
#define MyAppURL "https://github.com/vvixter84-jpg/MetCode-Air"
#define MyAppExeName "MetCode.exe"

[Setup]
AppId={{F7B1D4E0-3C62-4B6A-9A1E-6D1A2C3B4E50}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}
AppUpdatesURL={#MyAppURL}
DefaultDirName={autopf}\MetCode Air
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
OutputDir=..\dist\installer
OutputBaseFilename=MetCodeAir-Setup-3.1.0
SetupIconFile=..\assets\app-icon.ico
UninstallDisplayIcon={app}\{#MyAppExeName}
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
CloseApplications=yes
RestartApplications=no

[Languages]
Name: "russian"; MessagesFile: "compiler:Languages\Russian.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "Создать ярлык на рабочем столе"; GroupDescription: "Дополнительно:"; Flags: checkedonce

[Files]
; Вся portable-сборка: EXE, Qt DLL, backend, примеры и лицензии.
Source: "..\dist\MetCode\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; WorkingDir: "{app}"
Name: "{group}\Удалить {#MyAppName}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "Запустить {#MyAppName}"; Flags: nowait postinstall skipifsilent
