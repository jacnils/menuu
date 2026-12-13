
Unicode true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "WordFunc.nsh"
!include "x64.nsh"

!insertmacro WordFind
!insertmacro un.WordReplace

!ifndef VERSION
  !define VERSION "0.0.0"
!endif
!ifndef STAGING
  !error "pass -DSTAGING=<directory with the files to install>"
!endif
!ifndef OUTFILE
  !define OUTFILE "menuu-${VERSION}-setup.exe"
!endif

!define APP "menuu"
!define UNINSTALL_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APP}"

Name "${APP} ${VERSION}"
OutFile "${OUTFILE}"
BrandingText "${APP} ${VERSION}"
SetCompressor /SOLID lzma
RequestExecutionLevel user
InstallDir "$LOCALAPPDATA\Programs\${APP}"
InstallDirRegKey HKCU "Software\${APP}" "InstallDir"

!define MUI_ABORTWARNING
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "${STAGING}\share\menuu\LICENSE.txt"
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"

Function .onInit
  ${IfNot} ${RunningX64}
    MessageBox MB_OK|MB_ICONSTOP "${APP} needs 64 bit Windows."
    Abort
  ${EndIf}
FunctionEnd

!macro BroadcastEnvironment
  System::Call 'USER32::SendMessageTimeoutW(i 0xffff, i 0x001A, i 0, w "Environment", i 2, i 5000, *i .r0)'
!macroend

Section "menuu" SecMain
  SectionIn RO

  SetOutPath "$INSTDIR"
  File /r "${STAGING}\*.*"

  WriteUninstaller "$INSTDIR\uninstall.exe"

  WriteRegStr HKCU "Software\${APP}" "InstallDir" "$INSTDIR"

  WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayName" "${APP}"
  WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKCU "${UNINSTALL_KEY}" "DisplayIcon" "$INSTDIR\bin\menuu.exe"
  WriteRegStr HKCU "${UNINSTALL_KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "${UNINSTALL_KEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
  WriteRegStr HKCU "${UNINSTALL_KEY}" "QuietUninstallString" '"$INSTDIR\uninstall.exe" /S'
  WriteRegDWORD HKCU "${UNINSTALL_KEY}" "NoModify" 1
  WriteRegDWORD HKCU "${UNINSTALL_KEY}" "NoRepair" 1

  SectionGetSize ${SecMain} $0
  WriteRegDWORD HKCU "${UNINSTALL_KEY}" "EstimatedSize" $0
SectionEnd

Section "Start Menu shortcuts" SecShortcuts
  CreateDirectory "$SMPROGRAMS\menuu"

  CreateShortcut "$SMPROGRAMS\menuu\Launcher.lnk" \
    "$INSTDIR\bin\menuu_run.exe" "-d" \
    "$INSTDIR\bin\menuu_run.exe" 0

  CreateShortcut "$SMPROGRAMS\menuu\File Manager.lnk" \
    "$INSTDIR\bin\menuu_run.exe" "-fm" \
    "$INSTDIR\bin\menuu_run.exe" 0

  CreateShortcut "$SMPROGRAMS\menuu\Runner.lnk" \
    "$INSTDIR\bin\menuu_run.exe" "" \
    "$INSTDIR\bin\menuu_run.exe" 0
SectionEnd

Section "Add menuu to PATH" SecPath
  ReadRegStr $0 HKCU "Environment" "Path"

  ${If} $0 == ""
    WriteRegExpandStr HKCU "Environment" "Path" "$INSTDIR\bin"
  ${Else}
    ${WordFind} ";$0;" ";$INSTDIR\bin;" "E+1" $1
    ${If} ${Errors}
      WriteRegExpandStr HKCU "Environment" "Path" "$0;$INSTDIR\bin"
    ${EndIf}
  ${EndIf}

  !insertmacro BroadcastEnvironment
SectionEnd

Section /o "Install the example configuration" SecConfig
  ${IfNot} ${FileExists} "$APPDATA\menuu\menuu.py"
    CreateDirectory "$APPDATA\menuu"
    CopyFiles /SILENT "$INSTDIR\share\menuu\menuu.example.py" "$APPDATA\menuu\menuu.py"
  ${EndIf}
SectionEnd

Section /o "Desktop shortcut" SecDesktop
  CreateShortcut "$DESKTOP\menuu.lnk" \
    "$INSTDIR\bin\menuu_run.exe" "-d" \
    "$INSTDIR\bin\menuu_run.exe" 0
SectionEnd

!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${SecMain} "menuu, with dependencies."
  !insertmacro MUI_DESCRIPTION_TEXT ${SecPath} "Allows running menuu from a terminal or script."
  !insertmacro MUI_DESCRIPTION_TEXT ${SecConfig} "Copies a commented example to %APPDATA%\menuu\menuu.py."
  !insertmacro MUI_DESCRIPTION_TEXT ${SecShortcuts} "Creates Start Menu shortcuts for the Launcher, File Manager, and Runner."
  !insertmacro MUI_DESCRIPTION_TEXT ${SecDesktop} "Creates a desktop shortcut for the Launcher."
!insertmacro MUI_FUNCTION_DESCRIPTION_END

Section "Uninstall"
  ReadRegStr $0 HKCU "Environment" "Path"
  ${If} $0 != ""
    ${un.WordReplace} ";$0;" ";$INSTDIR\bin;" ";" "+*" $1
    StrCpy $2 $1 1
    ${If} $2 == ";"
      StrCpy $1 $1 "" 1
    ${EndIf}
    StrCpy $2 $1 1 -1
    ${If} $2 == ";"
      StrCpy $1 $1 -1
    ${EndIf}

    ${If} $1 == ""
      DeleteRegValue HKCU "Environment" "Path"
    ${Else}
      WriteRegExpandStr HKCU "Environment" "Path" "$1"
    ${EndIf}
  ${EndIf}
  !insertmacro BroadcastEnvironment

  RMDir /r "$INSTDIR\bin"
  RMDir /r "$INSTDIR\lib"
  RMDir /r "$INSTDIR\etc"
  RMDir /r "$INSTDIR\share"
  Delete "$INSTDIR\uninstall.exe"
  RMDir "$INSTDIR"

  DeleteRegKey HKCU "${UNINSTALL_KEY}"
  DeleteRegKey HKCU "Software\${APP}"

  Delete "$SMPROGRAMS\menuu\Launcher.lnk"
  Delete "$SMPROGRAMS\menuu\File Manager.lnk"
  Delete "$SMPROGRAMS\menuu\Runner.lnk"
  Delete "$DESKTOP\menuu.lnk"
  RMDir "$SMPROGRAMS\menuu"
SectionEnd
