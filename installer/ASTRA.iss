[Setup]
AppId={{50F44B0E-F44D-44E8-8F19-80A6E3624E6D}
AppName=ASTRA
AppVersion=1.0.2
AppPublisher=ASTRA
DefaultDirName={localappdata}\Programs\ASTRA
DefaultGroupName=ASTRA
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\dist
OutputBaseFilename=ASTRA-Setup
SetupIconFile=..\assets\astra.ico
UninstallDisplayIcon={app}\ASTRA.exe
Compression=lzma2
SolidCompression=yes
WizardStyle=modern

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Additional shortcuts"; Flags: unchecked

[Files]
Source: "..\dist\ASTRA\ASTRA.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\dist\ASTRA\academic.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\assets\NOTICE.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\assets\OFL.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\third_party\raylib-5.5\LICENSE"; DestDir: "{app}"; DestName: "raylib-LICENSE.txt"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\ASTRA\ASTRA"; Filename: "{app}\ASTRA.exe"; WorkingDir: "{app}"
Name: "{autoprograms}\ASTRA\Academic demonstration"; Filename: "{app}\academic.exe"; WorkingDir: "{app}"
Name: "{autodesktop}\ASTRA"; Filename: "{app}\ASTRA.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\ASTRA.exe"; Description: "Launch ASTRA"; Flags: nowait postinstall skipifsilent
