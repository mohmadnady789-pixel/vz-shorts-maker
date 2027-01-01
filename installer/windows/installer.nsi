Unicode true
!include "MUI2.nsh"
!define MULTIUSER_EXECUTIONLEVEL Highest
!define MULTIUSER_MUI
!define MULTIUSER_USE_PROGRAMFILES64
!define MULTIUSER_INSTALLMODE_COMMANDLINE
!define MULTIUSER_INSTALLMODE_INSTDIR "VZ Shorts Maker"
!define MULTIUSER_INSTALLMODE_DEFAULT_REGISTRY_KEY "Software\\VZID\\VZ Shorts Maker"
!define MULTIUSER_INSTALLMODE_DEFAULT_REGISTRY_VALUENAME "InstallMode"
!define MULTIUSER_INSTALLMODE_INSTDIR_REGISTRY_KEY "Software\\VZID\\VZ Shorts Maker"
!define MULTIUSER_INSTALLMODE_INSTDIR_REGISTRY_VALUENAME "InstallDir"
!include "MultiUser.nsh"

!ifndef LICENSE_FILE
  !error "Pass /DLICENSE_FILE=<absolute path to staged LICENSE>"
!endif
!ifndef THIRD_PARTY_LICENSE_FILE
  !error "Pass /DTHIRD_PARTY_LICENSE_FILE=<absolute path to third-party notices>"
!endif
!ifndef STAGE_DIR
  !error "Pass /DSTAGE_DIR=<absolute staged distribution directory>"
!endif
!ifndef SETUP_OUTPUT
  !error "Pass /DSETUP_OUTPUT=<absolute Setup EXE output path>"
!endif

Name "VZ Shorts Maker"
OutFile "${SETUP_OUTPUT}"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "${LICENSE_FILE}"
!insertmacro MUI_PAGE_LICENSE "${THIRD_PARTY_LICENSE_FILE}"
!insertmacro MULTIUSER_PAGE_INSTALLMODE
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Arabic"

Function .onInit
 !insertmacro MULTIUSER_INIT
FunctionEnd
Function un.onInit
 !insertmacro MULTIUSER_UNINIT
FunctionEnd

Section "VZ Shorts Maker"
 SetOutPath "$INSTDIR"
 File /r "${STAGE_DIR}\*.*"
 WriteUninstaller "$INSTDIR\\Uninstall.exe"
 CreateDirectory "$SMPROGRAMS\\VZ Shorts Maker"
 CreateShortcut "$SMPROGRAMS\\VZ Shorts Maker\\VZ Shorts Maker.lnk" "$INSTDIR\\vz-shorts.exe"
 CreateShortcut "$DESKTOP\\VZ Shorts Maker.lnk" "$INSTDIR\\vz-shorts.exe"
 WriteRegStr SHCTX "Software\\VZID\\VZ Shorts Maker" "InstallDir" "$INSTDIR"
 WriteRegStr SHCTX "Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\VZShortsMaker" "DisplayName" "VZ Shorts Maker"
 WriteRegStr SHCTX "Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\VZShortsMaker" "UninstallString" '"$INSTDIR\\Uninstall.exe"'
 ExecWait '"$INSTDIR\\vz-shorts.exe" --verify-install' $0
 ${If} $0 != 0
  MessageBox MB_ICONSTOP "Install verification failed: FFmpeg/OpenH264 is missing."
  Abort
 ${EndIf}
SectionEnd

Section "Uninstall"
 Delete "$DESKTOP\\VZ Shorts Maker.lnk"
 Delete "$SMPROGRAMS\\VZ Shorts Maker\\VZ Shorts Maker.lnk"
 RMDir "$SMPROGRAMS\\VZ Shorts Maker"
 DeleteRegKey SHCTX "Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\VZShortsMaker"
 DeleteRegKey SHCTX "Software\\VZID\\VZ Shorts Maker"
 RMDir /r "$INSTDIR"
SectionEnd
