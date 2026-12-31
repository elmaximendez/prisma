; Instalador de Prisma para Windows (Inno Setup 6). iscc /DOrigen=carpeta-con-Prisma.vst3 instalador\Prisma.iss
#define Version "1.0.0"
#ifndef Origen
  #define Origen "..\build\Prisma_artefacts\Release\VST3"
#endif
[Setup]
; No cambiar el AppId: con él Windows reconoce las actualizaciones.
AppId={{8C1B0B53-6E3D-4C0B-9B57-2F6A1E70D9A4}
AppName=Prisma
AppVersion={#Version}
AppPublisher=Phonè Studio
AppPublisherURL=https://www.phonestudio.online
VersionInfoVersion={#Version}
DefaultDirName={commoncf64}\VST3\Prisma.vst3
DisableDirPage=yes
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
UninstallFilesDir={autopf}\Phone Studio\Prisma
UninstallDisplayName=Prisma (VST3)
OutputDir=..\salida
OutputBaseFilename=Prisma-{#Version}-Windows
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
CloseApplications=yes
[Languages]
Name: "es"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"
[Messages]
es.FinishedLabelNoIcons=Prisma ya está instalado.%n%nEn FL Studio: Options > Manage plugins > Find installed plugins. Después buscá Prisma en los efectos del mixer.
en.FinishedLabelNoIcons=Prisma is installed.%n%nIn FL Studio: Options > Manage plugins > Find installed plugins. Then look for Prisma in the mixer effects.
[Files]
Source: "{#Origen}\Prisma.vst3\*"; DestDir: "{commoncf64}\VST3\Prisma.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\plugin\fuentes\OFL.txt"; DestDir: "{autopf}\Phone Studio\Prisma"; DestName: "Licencia-Archivo-OFL.txt"; Flags: ignoreversion
