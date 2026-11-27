#define MyAppName "VoxForge"
#define MyAppVersion "0.1.0"
#define MyAppPublisher "VoxForgeAudio"

[Setup]
AppId={{8D6B2A52-4E49-4B57-9F1A-6C4E8A9B2101}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={commoncf64}\VST3
DisableDirPage=no
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\dist
OutputBaseFilename=VoxForge_Setup
Compression=lzma2
SolidCompression=yes

[Files]
Source: "..\build\VoxForge_artefacts\Release\VST3\VoxForge.vst3\*"; DestDir: "{app}\VoxForge.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[Messages]
SelectDirLabel=Select the VST3 folder where [name] should be installed (default is 64-bit Common Files\VST3).
