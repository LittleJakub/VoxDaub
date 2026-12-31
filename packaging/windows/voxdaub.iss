; Inno Setup script for the VoxDaub Windows installer.
; Build the plug-in first, then stage:
;   build\VoxDaub_artefacts\Release\VST3\VoxDaub.vst3          -> packaging\windows\stage\VoxDaub.vst3
;   build\VoxDaub_artefacts\Release\Standalone\VoxDaub.exe     -> packaging\windows\stage\Standalone\VoxDaub.exe
; Then: iscc /DVERSION=1.1.3 packaging\windows\voxdaub.iss

#ifndef VERSION
  #define VERSION "1.1.3"
#endif

[Setup]
AppId={{6E2F8A7A-6E1B-4D46-9C1B-2F0F1B4C5D7E}
AppName=VoxDaub
AppVersion={#VERSION}
AppVerName=VoxDaub {#VERSION}
AppPublisher=VoxDaub contributors
AppPublisherURL=https://github.com/LittleJakub/VoxDaub
AppSupportURL=https://github.com/LittleJakub/VoxDaub/issues
AppUpdatesURL=https://github.com/LittleJakub/VoxDaub/releases
DefaultDirName={autopf}\VoxDaub
DefaultGroupName=VoxDaub
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\..\dist
OutputBaseFilename=VoxDaub-{#VERSION}-win64-setup
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
LicenseFile=..\..\LICENSE
SetupIconFile=..\..\assets\icons\voxdaub.ico
UninstallDisplayName=VoxDaub {#VERSION}

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Files]
Source: "stage\VoxDaub.vst3\*"; DestDir: "{commonpf64}\Common Files\VST3\VoxDaub.vst3"; Flags: recursesubdirs ignoreversion
Source: "stage\Standalone\VoxDaub.exe"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{group}\VoxDaub (standalone)"; Filename: "{app}\VoxDaub.exe"
Name: "{group}\Uninstall VoxDaub"; Filename: "{uninstallexe}"

[Run]
Filename: "{app}\VoxDaub.exe"; Description: "Open VoxDaub standalone"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
Type: filesandordirs; Name: "{commonpf64}\Common Files\VST3\VoxDaub.vst3"
