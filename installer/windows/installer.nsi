Unicode true
!include "MUI2.nsh"
!include "MultiUser.nsh"
Name "VZ Shorts Maker"
OutFile "VZ-Shorts-Maker-Setup.exe"
InstallDir "$PROGRAMFILES64\VZ Shorts Maker"
RequestExecutionLevel highest
!define MULTIUSER_EXECUTIONLEVEL Standard
!define MULTIUSER_INSTALLMODE_COMMANDLINE
!define MULTIUSER_INSTALLMODE_DEFAULT_REGISTRY_KEY "Software\VZID\VZ Shorts Maker"
!define MULTIUSER_INSTALLMODE_DEFAULT_REGISTRY_VALUENAME "InstallMode"
!define MULTIUSER_INSTALLMODE_INSTDIR "$PROGRAMFILES64\VZ Shorts Maker"
!define MULTIUSER_INSTALLMODE_INSTDIR_REGISTRY_KEY "Software\VZID\VZ Shorts Maker"
!define MULTIUSER_INSTALLMODE_INSTDIR_REGISTRY_VALUENAME "InstallDir"
!insertmacro MULTIUSER_INIT
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "LICENSE"
!insertmacro MUI_PAGE_LICENSE "LICENSES\THIRD_PARTY_NOTICES.txt"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Arabic"
Section "VZ Shorts Maker"
 SetOutPath "$INSTDIR"
 File /r "installer\windows\stage\*.*"
 WriteUninstaller "$INSTDIR\Uninstall.exe"
 CreateDirectory "$SMPROGRAMS\VZ Shorts Maker"
 CreateShortcut "$SMPROGRAMS\VZ Shorts Maker\VZ Shorts Maker.lnk" "$INSTDIR\vz-shorts.exe"
 CreateShortcut "$DESKTOP\VZ Shorts Maker.lnk" "$INSTDIR\vz-shorts.exe"
 WriteRegStr SHCTX "Software\VZID\VZ Shorts Maker" "InstallDir" "$INSTDIR"
 WriteRegStr SHCTX "Software\Microsoft\Windows\CurrentVersion\Uninstall\VZShortsMaker" "DisplayName" "VZ Shorts Maker"
 WriteRegStr SHCTX "Software\Microsoft\Windows\CurrentVersion\Uninstall\VZShortsMaker" "UninstallString" '"$INSTDIR\Uninstall.exe"'
 ExecWait '"$INSTDIR\vz-shorts.exe" --verify-install' $0
 ${If} $0 != 0
  MessageBox MB_ICONSTOP "Install verification failed: FFmpeg/OpenH264 is missing."
  Abort
 ${EndIf}
SectionEnd
Section "Uninstall"
 Delete "$DESKTOP\VZ Shorts Maker.lnk"
 Delete "$SMPROGRAMS\VZ Shorts Maker\VZ Shorts Maker.lnk"
 RMDir "$SMPROGRAMS\VZ Shorts Maker"
 DeleteRegKey SHCTX "Software\Microsoft\Windows\CurrentVersion\Uninstall\VZShortsMaker"
 DeleteRegKey SHCTX "Software\VZID\VZ Shorts Maker"
 RMDir /r "$INSTDIR"
SectionEnd
