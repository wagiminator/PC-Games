; TRAPS & MANNERS – Windows installer (NSIS 3).
; makensis -DVERSION=<x.y.z> -DSRC=<folder with the exported game> -DOUT=<setup.exe> installer.nsi
; Installs for the current user (no admin rights) into %LOCALAPPDATA%\Programs\TrapsAndManners and puts the
; start-menu shortcut into a shared folder named after the Windows display language: "Spiele" or "Games".
Unicode true
SetCompressor /SOLID lzma

!ifndef SRC
  !define SRC "..\..\dist\windows"
!endif
!ifndef VERSION
  !define VERSION "1.0.0"
!endif
!ifndef OUT
  !define OUT "TrapsAndManners-${VERSION}-x64-setup.exe"
!endif
!define PRODUCT "Traps & Manners"
!define EXE "TrapsAndManners"
!define PUBLISHER "wagiminator"
!define UNINSTKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\io.github.wagiminator.TrapsAndManners"

Name "Traps & Manners" "Traps && Manners"
OutFile "${OUT}"
InstallDir "$LOCALAPPDATA\Programs\${EXE}"
InstallDirRegKey HKCU "${UNINSTKEY}" "InstallLocation"
RequestExecutionLevel user
BrandingText "Traps && Manners ${VERSION}"

VIProductVersion "${VERSION}.0"
VIAddVersionKey /LANG=0 "ProductName" "${PRODUCT}"
VIAddVersionKey /LANG=0 "CompanyName" "${PUBLISHER}"
VIAddVersionKey /LANG=0 "FileDescription" "${PRODUCT} Setup"
VIAddVersionKey /LANG=0 "FileVersion" "${VERSION}"
VIAddVersionKey /LANG=0 "ProductVersion" "${VERSION}"
VIAddVersionKey /LANG=0 "LegalCopyright" "CC-BY-SA 3.0 wagiminator.github.io"

!include "MUI2.nsh"
!define MUI_ICON "traps-and-manners.ico"
!define MUI_UNICON "traps-and-manners.ico"
!define MUI_ABORTWARNING
!define MUI_FINISHPAGE_RUN "$INSTDIR\${EXE}.exe"

!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "German"

; $1 = "Spiele" on German Windows (de-DE, de-AT, de-CH, ...), otherwise "Games"
!macro GAMES_FOLDER
  System::Call 'kernel32::GetUserDefaultUILanguage() i .r0'
  IntOp $0 $0 & 0x3FF
  StrCpy $1 "Games"
  IntCmp $0 7 0 +2 +2
    StrCpy $1 "Spiele"
!macroend

Function .onInit
  ; installer language follows the Windows display language
  System::Call 'kernel32::GetUserDefaultUILanguage() i .r0'
  IntOp $0 $0 & 0x3FF
  IntCmp $0 7 0 +3 +3
    StrCpy $LANGUAGE 1031
    Goto +2
  StrCpy $LANGUAGE 1033
FunctionEnd

Section "Game"
  SetOutPath "$INSTDIR"
  File "${SRC}\*.*"
  WriteUninstaller "$INSTDIR\uninstall.exe"

  !insertmacro GAMES_FOLDER
  CreateDirectory "$SMPROGRAMS\$1"
  CreateShortCut "$SMPROGRAMS\$1\${PRODUCT}.lnk" "$INSTDIR\${EXE}.exe" "" "$INSTDIR\${EXE}.exe" 0

  WriteRegStr HKCU "${UNINSTKEY}" "DisplayName" "${PRODUCT}"
  WriteRegStr HKCU "${UNINSTKEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKCU "${UNINSTKEY}" "Publisher" "${PUBLISHER}"
  WriteRegStr HKCU "${UNINSTKEY}" "DisplayIcon" "$INSTDIR\${EXE}.exe"
  WriteRegStr HKCU "${UNINSTKEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "${UNINSTKEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
  WriteRegStr HKCU "${UNINSTKEY}" "URLInfoAbout" "https://wagiminator.github.io/"
  WriteRegDWORD HKCU "${UNINSTKEY}" "NoModify" 1
  WriteRegDWORD HKCU "${UNINSTKEY}" "NoRepair" 1
  SectionGetSize 0 $0
  WriteRegDWORD HKCU "${UNINSTKEY}" "EstimatedSize" $0
SectionEnd

Section "Uninstall"
  Delete "$INSTDIR\${EXE}.exe"
  Delete "$INSTDIR\${EXE}.pck"
  Delete "$INSTDIR\start-weak-pc.bat"
  Delete "$INSTDIR\LICENSE.txt"
  Delete "$INSTDIR\THIRD-PARTY.txt"
  Delete "$INSTDIR\GODOT-COPYRIGHT.txt"
  Delete "$INSTDIR\OFL-*.txt"
  Delete "$INSTDIR\uninstall.exe"
  RMDir "$INSTDIR"
  Delete "$SMPROGRAMS\Spiele\${PRODUCT}.lnk"
  Delete "$SMPROGRAMS\Games\${PRODUCT}.lnk"
  RMDir "$SMPROGRAMS\Spiele"   ; only removed when empty (other games share it)
  RMDir "$SMPROGRAMS\Games"
  DeleteRegKey HKCU "${UNINSTKEY}"
  ; settings and progress in %APPDATA%\wagiminator\trapsandmanners are kept
SectionEnd
