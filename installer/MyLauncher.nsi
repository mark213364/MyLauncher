Unicode true
!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "x64.nsh"

Name "MyLauncher"
OutFile "..\MyLauncher-Setup.exe"
InstallDir "C:\Games\MyLauncher"
RequestExecutionLevel admin
SetCompressor /SOLID lzma
ShowInstDetails nevershow
ShowUninstDetails nevershow

!define MUI_ABORTWARNING
!define MUI_BGCOLOR "0B1424"
!define MUI_TEXTCOLOR "FFFFFF"
!define MUI_HEADER_TRANSPARENT_TEXT
!define MUI_WELCOMEPAGE_TITLE "Добро пожаловать в MyLauncher"
!define MUI_WELCOMEPAGE_TEXT "Установка лаунчера Minecraft Java Edition.$\r$\n$\r$\nУстановщик автоматически выберет подходящую версию приложения для вашей Windows."
!define MUI_FINISHPAGE_TITLE "MyLauncher установлен"
!define MUI_FINISHPAGE_TEXT "Установка завершена. Запустите MyLauncher из меню Пуск."
!define MUI_FINISHPAGE_RUN "$INSTDIR\MyLauncher.exe"
!define MUI_FINISHPAGE_RUN_TEXT "Запустить MyLauncher"

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "Russian"
!insertmacro MUI_LANGUAGE "English"

Section "MyLauncher" SEC_MAIN
  SetOutPath "$INSTDIR"
  ${If} ${RunningX64}
    File /r "..\payload\x64\*.*"
  ${Else}
    File /r "..\payload\x86\*.*"
  ${EndIf}

  CreateDirectory "$SMPROGRAMS\MyLauncher"
  CreateShortcut "$SMPROGRAMS\MyLauncher\MyLauncher.lnk" "$INSTDIR\MyLauncher.exe"
  CreateShortcut "$DESKTOP\MyLauncher.lnk" "$INSTDIR\MyLauncher.exe"
  WriteUninstaller "$INSTDIR\Uninstall.exe"

  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MyLauncher" "DisplayName" "MyLauncher"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MyLauncher" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MyLauncher" "InstallLocation" "$INSTDIR"
SectionEnd

Section "Uninstall"
  Delete "$SMPROGRAMS\MyLauncher\MyLauncher.lnk"
  RMDir "$SMPROGRAMS\MyLauncher"
  Delete "$DESKTOP\MyLauncher.lnk"
  Delete "$INSTDIR\MyLauncher.exe"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir /r "$INSTDIR"
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\MyLauncher"
SectionEnd
