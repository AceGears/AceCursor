; Per-user installer: no administrator rights. Build: makensis -DEXE=path -DARCH=x64 -DOUT=file installer/windows.nsi
Unicode true
!include MUI2.nsh
Name "AceCursor"
OutFile "${OUT}"
RequestExecutionLevel user
InstallDir "$LOCALAPPDATA\Programs\AceCursor"
SetCompressor /SOLID lzma
!define MUI_ICON "..\assets\icon\AceCursor.ico"
!define MUI_UNICON "..\assets\icon\AceCursor.ico"
!define MUI_FINISHPAGE_RUN "$INSTDIR\AceCursor.exe"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_COMPONENTS
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!define UN "Software\Microsoft\Windows\CurrentVersion\Uninstall\AceCursor"
Section "AceCursor"
  SetOutPath "$INSTDIR"
  IfFileExists "$INSTDIR\AceCursor.exe" 0 +2
  ExecWait '"$INSTDIR\AceCursor.exe" --restore'   ; closes a running copy and puts the pointers back
  File "/oname=AceCursor.exe" "${EXE}"
  File "/oname=Licenses.txt" "..\THIRD_PARTY.txt"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  CreateShortcut "$SMPROGRAMS\AceCursor.lnk" "$INSTDIR\AceCursor.exe"
  WriteRegStr HKCU "${UN}" "DisplayName" "AceCursor"
  WriteRegStr HKCU "${UN}" "DisplayVersion" "0.3.0"
  WriteRegStr HKCU "${UN}" "Publisher" "AceGears"
  WriteRegStr HKCU "${UN}" "DisplayIcon" "$INSTDIR\AceCursor.exe"
  WriteRegStr HKCU "${UN}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKCU "${UN}" "QuietUninstallString" '"$INSTDIR\Uninstall.exe" /S'
  WriteRegDWORD HKCU "${UN}" "NoModify" 1
  WriteRegDWORD HKCU "${UN}" "NoRepair" 1
SectionEnd
Section "un.AceCursor (required)"
  SectionIn RO
  ExecWait '"$INSTDIR\AceCursor.exe" --restore'
  Sleep 300
  DeleteRegValue HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "AceCursor"
  Delete "$INSTDIR\AceCursor.exe"
  Delete "$INSTDIR\Licenses.txt"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
  Delete "$SMPROGRAMS\AceCursor.lnk"
  RMDir /r "$LOCALAPPDATA\AceCursor\cache"
  DeleteRegKey HKCU "${UN}"
SectionEnd
Section /o "un.My settings and cursors"
  RMDir /r "$LOCALAPPDATA\AceCursor"
SectionEnd
