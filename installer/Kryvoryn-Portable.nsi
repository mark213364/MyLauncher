Unicode true
!include "LogicLib.nsh"
!include "x64.nsh"

Name "Kryvoryn Portable"
OutFile "..\Kryvoryn-Portable.exe"
RequestExecutionLevel user
SilentInstall silent
ShowInstDetails nevershow
SetCompressor /SOLID lzma
SetOverwrite on

Var APPDIR

Function .onInit
  StrCpy $APPDIR "$LOCALAPPDATA\Kryvoryn\app"
  CreateDirectory "$APPDIR"
FunctionEnd

Section "Launch Kryvoryn"
  ${If} ${RunningX64}
    SetOutPath "$APPDIR"
    File /r "..\payload\x64\*.*"
  ${Else}
    SetOutPath "$APPDIR"
    File /r "..\payload\x86\*.*"
  ${EndIf}

  IfFileExists "$APPDIR\MyLauncher.exe" 0 missing_app
  Exec '"$APPDIR\MyLauncher.exe"'
  Goto done

missing_app:
  MessageBox MB_ICONSTOP "Не удалось распаковать Kryvoryn. Проверьте свободное место и права на запись в папку Local AppData."

done:
SectionEnd
