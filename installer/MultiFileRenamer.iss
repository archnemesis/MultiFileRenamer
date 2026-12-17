#define AppName "Multi File Renamer"

[Setup]
AppId=MultiFileRenamer
AppName={#AppName}
AppVersion={#AppVersion}
DefaultDirName={autopf}\MultiFileRenamer
DefaultGroupName={#AppName}
OutputDir={#OutputDir}
OutputBaseFilename={#OutputBaseFilename}
Compression=lzma
SolidCompression=yes
WizardStyle=modern
UninstallDisplayIcon={app}\MultiFileRenamer.exe

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\{#AppName}"; Filename: "{app}\MultiFileRenamer.exe"

[Run]
Filename: "{app}\{#RedistName}"; Parameters: "/install /quiet /norestart"; StatusMsg: "Installing Microsoft Visual C++ runtime..."; Flags: runhidden waituntilterminated; Check: FileExists(ExpandConstant('{app}\{#RedistName}'))
Filename: "{app}\MultiFileRenamer.exe"; Description: "Launch {#AppName}"; Flags: nowait postinstall skipifsilent
