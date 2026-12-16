; Arquivo salvo em UTF-8 sem BOM - declara a codepage explicitamente pra
; ISCC.exe interpretar corretamente os acentos abaixo (Área, Laboratório,
; Geoquímica) independente da codepage padrao do sistema que compilar.
#pragma code page 65001

; Instalador Windows do GeoForense (Fase 7 - Planejamento.md).
; Script versionado no repositorio de proposito - nao e gerado na hora,
; e reaproveitado a cada build da CI (.github/workflows/build.yml, job
; build-windows) contra o resultado de windeployqt em dist\GeoForense\.
;
; Gerado pela CI com:
;   ISCC.exe /DMyAppVersion=<versao do CMakeLists.txt> GeoForense.iss
; O fallback abaixo so vale pra quem rodar o ISCC.exe manualmente sem
; passar essa define.
#ifndef MyAppVersion
  #define MyAppVersion "1.0.0"
#endif

#define MyAppName "GeoForense"
#define MyAppPublisher "LENEP/UENF — Laboratório de Geoquímica Forense"
#define MyAppExeName "BDLGQF.exe"
; Caminhos relativos a este arquivo .iss (installer\windows\) - sobem
; dois niveis pra chegar na raiz do repositorio.
#define MyDistDir "..\..\dist\GeoForense"
#define MyOutputDir "..\..\dist\installer"

[Setup]
; GUID fixo do aplicativo - mantem o mesmo em todas as versoes futuras,
; pra o Windows reconhecer upgrade/desinstalacao corretamente em vez de
; tratar cada versao como um programa diferente.
AppId={{A1F3D9C2-6B4E-4B7A-9E3F-4C9D8E2A7B1D}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
DisableProgramGroupPage=yes
OutputDir={#MyOutputDir}
OutputBaseFilename=GeoForense-Setup-{#MyAppVersion}
Compression=lzma
SolidCompression=yes
WizardStyle=modern
UninstallDisplayIcon={app}\{#MyAppExeName}
; Icone do GeoForense (installer\icone\geoforense.ico, gerado do SVG por
; gera-icones.sh) no instalador; o .exe ja leva o mesmo icone embutido.
SetupIconFile=..\icone\geoforense.ico

[Tasks]
Name: "desktopicon"; Description: "Criar um atalho na Área de Trabalho"; GroupDescription: "Atalhos adicionais:"; Flags: unchecked

[Files]
; Tudo que windeployqt colocou em dist\GeoForense\ (o .exe + DLLs
; Qt + plugins) - copiado inteiro, subpastas incluidas (plugins/
; platforms, plugins/sqldrivers etc.). vc_redist.x64.exe fica de fora
; daqui de proposito - windeployqt --compiler-runtime, nesta versao do
; Qt/MSVC, nao traz vcruntime140.dll/msvcp140.dll soltas: traz o
; instalador oficial do Visual C++ Redistributable inteiro (o jeito
; atualmente recomendado pela Microsoft de distribuir esse runtime,
; em vez de copiar as DLLs soltas pra dentro do app). Ele vai pra uma
; pasta temporaria (ver [Run] abaixo) em vez do diretorio final do
; programa - so serve durante a instalacao, nao depois.
Source: "{#MyDistDir}\*"; DestDir: "{app}"; Excludes: "vc_redist*.exe"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#MyDistDir}\vc_redist.x64.exe"; DestDir: "{tmp}"; Flags: deleteafterinstall skipifsourcedoesntexist

Source: "..\..\LICENSE"; DestDir: "{app}\licenses"; Flags: ignoreversion
Source: "..\..\licenses\*"; DestDir: "{app}\licenses"; Flags: ignoreversion

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"
Name: "{group}\Desinstalar {#MyAppName}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon

[Run]
; Instala o Visual C++ Redistributable silenciosamente antes de
; oferecer abrir o programa - o instalador da Microsoft e' idempotente
; (roda rapido e sem efeito se a versao certa ja estiver presente), e
; skipifdoesntexist protege o build caso um windeployqt futuro volte a
; trazer DLLs soltas em vez do instalador (nesse caso o arquivo nem
; chega a existir em {tmp}, e este passo e' simplesmente pulado).
Filename: "{tmp}\vc_redist.x64.exe"; Parameters: "/install /quiet /norestart"; StatusMsg: "Instalando o Visual C++ Redistributable..."; Flags: waituntilterminated skipifdoesntexist
Filename: "{app}\{#MyAppExeName}"; Description: "Executar {#MyAppName}"; Flags: nowait postinstall skipifsilent
