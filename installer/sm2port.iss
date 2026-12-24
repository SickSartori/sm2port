; Inno Setup 6.6+ script for sm2port. Built by tools/package.ps1:
;   ISCC /DAppVersion=<x.y.z> /DSourceDir=<staged files> /DOutputDir=dist installer\sm2port.iss
; Installs for the current user (no administrator rights), so the launcher's updates run without a prompt.
; Settings, saves, log and shader cache live in %LOCALAPPDATA%\sm2port and survive uninstalling.

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef SourceDir
  #define SourceDir "..\dist\stage"
#endif
#ifndef OutputDir
  #define OutputDir "..\dist"
#endif

[Setup]
; Up to 0.1.6 sm2port had mc3port's AppId by mistake, so Windows took the two for one program; [Code] moves an old
; sm2port install over to this one.
AppId={{AC0BD8E5-7296-45BD-A648-D7D4C23F3700}
AppName=sm2port
AppVersion={#AppVersion}
AppVerName=sm2port {#AppVersion}
AppPublisher=SickSartori
AppPublisherURL=https://github.com/SickSartori/sm2port
AppSupportURL=https://github.com/SickSartori/sm2port/issues
AppUpdatesURL=https://github.com/SickSartori/sm2port/releases
AppComments=Unofficial native Windows port of Spider-Man 2 (Xbox: Italy, Europe or World). No game files included.
VersionInfoVersion={#AppVersion}
VersionInfoDescription=sm2port setup
DefaultDirName={code:DefaultInstallDir}
DefaultGroupName=sm2port
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
ArchitecturesAllowed=x86compatible
DisableWelcomePage=no
SetupIconFile=..\res\sm2.ico
UninstallDisplayIcon={app}\sm2.exe
UninstallDisplayName=sm2port - Spider-Man 2
WizardStyle=modern dark
WizardImageFile=wizard-100.png,wizard-150.png,wizard-200.png,wizard-250.png
WizardSmallImageFile=wizard-small-100.png,wizard-small-150.png,wizard-small-200.png,wizard-small-250.png
ShowLanguageDialog=auto
CloseApplications=yes
RestartApplications=no
OutputDir={#OutputDir}
OutputBaseFilename=sm2port-{#AppVersion}-windows-setup
; With /DSign (tools/package.ps1 -Sign): the installer and the uninstaller inside it are code signed.
#ifdef Sign
SignTool=sign
SignedUninstaller=yes
#endif
Compression=lzma2/max
SolidCompression=yes

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "italian"; MessagesFile: "compiler:Languages\Italian.isl"

[Messages]
english.WelcomeLabel2=This will install [name/ver], an unofficial native Windows port of Spider-Man 2.%n%nNo game files are included: on the first start you choose the disc image (ISO) of your own Xbox copy (Italy, Europe in French, German or Spanish, or World).%n%nYour settings and saves are kept in your user folder and stay when you update or uninstall.%n%nPrivacy: sm2port collects no personal data. The only connection it makes on its own is the update check, which asks GitHub for the latest release when the launcher opens. You can turn it off on the next pages.
italian.WelcomeLabel2=Verrà installato [name/ver], un port nativo non ufficiale per Windows di Spider-Man 2.%n%nNessun file del gioco è incluso: al primo avvio scegli l'immagine del disco (ISO) della tua copia Xbox (Italia, Europa in francese, tedesco o spagnolo, oppure World).%n%nImpostazioni e salvataggi restano nella tua cartella utente e non si perdono con aggiornamenti o disinstallazione.%n%nPrivacy: sm2port non raccoglie dati personali. L'unica connessione che fa da solo è il controllo degli aggiornamenti, che chiede a GitHub l'ultima versione quando si apre il launcher. Puoi disattivarlo nelle pagine successive.

[CustomMessages]
english.DesktopShortcut=Create a desktop shortcut
italian.DesktopShortcut=Crea un collegamento sul desktop
english.ShortcutName=Spider-Man 2 (sm2port)
italian.ShortcutName=Spider-Man 2 (sm2port)
english.StartNow=Start sm2port
italian.StartNow=Avvia sm2port
english.CheckUpdates=Check for updates on GitHub when the launcher opens
italian.CheckUpdates=Controlla gli aggiornamenti su GitHub quando si apre il launcher

[Tasks]
Name: "desktopicon"; Description: "{cm:DesktopShortcut}"
Name: "checkupdates"; Description: "{cm:CheckUpdates}"

[INI]
; The update check box: sm2.exe reads it on the first start only (runtime.cpp), then sm2port.ini's check_updates.
Filename: "{app}\setup_choices.ini"; Section: "sm2port"; Key: "check_updates"; String: "1"; Tasks: checkupdates; Flags: uninsdeletesection
Filename: "{app}\setup_choices.ini"; Section: "sm2port"; Key: "check_updates"; String: "0"; Tasks: not checkupdates; Flags: uninsdeletesection

[UninstallDelete]
; uninsdeletesection leaves the file, empty, and so the folder.
Type: files; Name: "{app}\setup_choices.ini"
; A folder installed by 0.1.6 or earlier is not this AppId's, so it would stay behind, empty.
Type: dirifempty; Name: "{app}"

[InstallDelete]
; The shipped compiled shaders, replaced whole: the PC's own are in Documents.
Type: filesandordirs; Name: "{app}\shader_cache"

[Files]
Source: "{#SourceDir}\sm2.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#SourceDir}\sm2runtime.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#SourceDir}\d3dcompiler_47_microsoft.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#SourceDir}\recomplauncher.json"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#SourceDir}\README.txt"; DestDir: "{app}"; Flags: ignoreversion isreadme
Source: "{#SourceDir}\README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#SourceDir}\CHANGELOG.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#SourceDir}\LICENSE"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#SourceDir}\THIRD_PARTY.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#SourceDir}\licenses\*"; DestDir: "{app}\licenses"; Flags: ignoreversion
Source: "{#SourceDir}\shader_cache\*"; DestDir: "{app}\shader_cache"; Flags: ignoreversion
Source: "{#SourceDir}\skin_template\*"; DestDir: "{app}\skin_template"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\{cm:ShortcutName}"; Filename: "{app}\sm2.exe"
Name: "{autodesktop}\{cm:ShortcutName}"; Filename: "{app}\sm2.exe"; Tasks: desktopicon

[Run]
; After a normal install, offered on the last page; after a silent update started by a launcher of 0.2.4 or earlier
; (/UPDATE), always. Newer launchers only download the installer and show it, and the player starts it.
Filename: "{app}\sm2.exe"; Description: "{cm:StartNow}"; Flags: nowait postinstall skipifsilent
Filename: "{app}\sm2.exe"; Flags: nowait; Check: IsLauncherUpdate

[Code]
function IsLauncherUpdate: Boolean;
var
  I: Integer;
begin
  Result := False;
  for I := 1 to ParamCount do
    if CompareText(ParamStr(I), '/UPDATE') = 0 then
      Result := True;
end;

// Windows caches the icons it has shown; after sm2.exe is replaced, the desktop and Start menu shortcuts kept the
// old one. Telling the shell that associations changed makes it reload them.
procedure SHChangeNotify(wEventId: Integer; uFlags: Cardinal; dwItem1, dwItem2: Cardinal);
  external 'SHChangeNotify@shell32.dll stdcall';

// The uninstall entry of 0.1.6 and earlier, under the AppId shared with mc3port: sm2port's only when its name says so
// (otherwise it is mc3port's, and stays).
const
  OldUninstallKey = 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{8C3E1B2A-5D4F-4E7A-9B61-3F2D7A0C5E91}_is1';

function OldInstallDir: String;
var
  Name: String;
begin
  Result := '';
  if RegQueryStringValue(HKCU, OldUninstallKey, 'DisplayName', Name) and (Pos('sm2port', Name) = 1) then
    RegQueryStringValue(HKCU, OldUninstallKey, 'InstallLocation', Result);
  Result := RemoveBackslashUnlessRoot(Result);
end;

// An update of an old install goes to its folder, not a second one.
function DefaultInstallDir(Param: String): String;
begin
  Result := OldInstallDir;
  if Result = '' then
    Result := ExpandConstant('{autopf}\sm2port');
end;

procedure CurStepChanged(CurStep: TSetupStep);
var
  OldDir: String;
begin
  if CurStep = ssInstall then begin
    // The old entry and its uninstaller go when installing over them: this install's own replace them.
    OldDir := OldInstallDir;
    if (OldDir <> '') and (CompareText(OldDir, RemoveBackslashUnlessRoot(ExpandConstant('{app}'))) = 0) then begin
      RegDeleteKeyIncludingSubkeys(HKCU, OldUninstallKey);
      DeleteFile(AddBackslash(OldDir) + 'unins000.exe');
      DeleteFile(AddBackslash(OldDir) + 'unins000.dat');
    end;
  end;
  if CurStep = ssPostInstall then
    SHChangeNotify($08000000, 0, 0, 0);  { SHCNE_ASSOCCHANGED, SHCNF_IDLIST }
end;
