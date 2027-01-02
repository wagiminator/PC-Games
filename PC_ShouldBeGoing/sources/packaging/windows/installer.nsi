; WELL, WE SHOULD BE GOING – Windows installer (NSIS 3).
; makensis -DSRC=<folder with shouldbegoing.exe and data\> -DOUT=<setup.exe> installer.nsi
; Installs for the current user (no admin rights) into %LOCALAPPDATA%\Programs\ShouldBeGoing and puts the
; start-menu shortcut into a shared folder named after the Windows display language: "Spiele" or "Games".
Unicode true
SetCompressor /SOLID lzma

!ifndef SRC
  !define SRC "..\..\dist\windows"
!endif
!ifndef OUT
  !define OUT "ShouldBeGoing-1.0.0-x64-setup.exe"
!endif
!define PRODUCT "ShouldBeGoing"
!define VERSION "1.0.0"
!define PUBLISHER "wagiminator"
!define UNINSTKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\io.github.wagiminator.ShouldBeGoing"

Name "Well, We Should Be Going"
OutFile "${OUT}"
InstallDir "$LOCALAPPDATA\Programs\${PRODUCT}"
InstallDirRegKey HKCU "${UNINSTKEY}" "InstallLocation"
RequestExecutionLevel user
BrandingText "Well, We Should Be Going ${VERSION}"

VIProductVersion "1.0.0.0"
VIAddVersionKey /LANG=0 "ProductName" "${PRODUCT}"
VIAddVersionKey /LANG=0 "CompanyName" "${PUBLISHER}"
VIAddVersionKey /LANG=0 "FileDescription" "${PRODUCT} Setup"
VIAddVersionKey /LANG=0 "FileVersion" "${VERSION}"
VIAddVersionKey /LANG=0 "ProductVersion" "${VERSION}"
VIAddVersionKey /LANG=0 "LegalCopyright" "CC-BY-SA 3.0 wagiminator.github.io"

!include "MUI2.nsh"
!define MUI_ICON "shouldbegoing.ico"
!define MUI_UNICON "shouldbegoing.ico"
!define MUI_ABORTWARNING
!define MUI_FINISHPAGE_RUN "$INSTDIR\shouldbegoing.exe"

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

Section "ShouldBeGoing"
  SetOutPath "$INSTDIR"
  ; an older version's data is replaced completely
  RMDir /r "$INSTDIR\data"
  File "${SRC}\shouldbegoing.exe"
  File /r "${SRC}\data"
  WriteUninstaller "$INSTDIR\uninstall.exe"

  !insertmacro GAMES_FOLDER
  CreateDirectory "$SMPROGRAMS\$1"
  CreateShortCut "$SMPROGRAMS\$1\Well, We Should Be Going.lnk" "$INSTDIR\shouldbegoing.exe" "" "$INSTDIR\shouldbegoing.exe" 0

  WriteRegStr HKCU "${UNINSTKEY}" "DisplayName" "Well, We Should Be Going"
  WriteRegStr HKCU "${UNINSTKEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKCU "${UNINSTKEY}" "Publisher" "${PUBLISHER}"
  WriteRegStr HKCU "${UNINSTKEY}" "DisplayIcon" "$INSTDIR\shouldbegoing.exe"
  WriteRegStr HKCU "${UNINSTKEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "${UNINSTKEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
  WriteRegStr HKCU "${UNINSTKEY}" "URLInfoAbout" "https://wagiminator.github.io/"
  WriteRegDWORD HKCU "${UNINSTKEY}" "NoModify" 1
  WriteRegDWORD HKCU "${UNINSTKEY}" "NoRepair" 1
  WriteRegDWORD HKCU "${UNINSTKEY}" "EstimatedSize" 48000
SectionEnd

Section "Uninstall"
  Delete "$INSTDIR\shouldbegoing.exe"
  Delete "$INSTDIR\uninstall.exe"
  RMDir /r "$INSTDIR\data"
  RMDir "$INSTDIR"
  Delete "$SMPROGRAMS\Spiele\Well, We Should Be Going.lnk"
  Delete "$SMPROGRAMS\Games\Well, We Should Be Going.lnk"
  RMDir "$SMPROGRAMS\Spiele"   ; only removed when empty (other games share it)
  RMDir "$SMPROGRAMS\Games"
  DeleteRegKey HKCU "${UNINSTKEY}"
  ; progress and settings in %APPDATA%\wagiminator\shouldbegoing are kept
SectionEnd
