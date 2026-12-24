Unicode True
!include "MUI2.nsh"
!define KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\Snake3D"
Name "Snake 3D"
OutFile "Snake3D_Setup.exe"
InstallDir "$LOCALAPPDATA\Programs\Snake3D"
InstallDirRegKey HKCU "${KEY}" "InstallLocation"
RequestExecutionLevel user
SetCompressor /SOLID lzma
!define MUI_ICON "snake.ico"
!define MUI_UNICON "snake.ico"
!define MUI_ABORTWARNING
!define MUI_FINISHPAGE_RUN "$INSTDIR\Snake3D.exe"
!define MUI_LANGDLL_ALLLANGUAGES
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Russian"
!insertmacro MUI_LANGUAGE "French"
!insertmacro MUI_LANGUAGE "Spanish"
!insertmacro MUI_LANGUAGE "Korean"
LangString S_GAME ${LANG_ENGLISH} "Game (required)"
LangString S_GAME ${LANG_RUSSIAN} "Игра (обязательно)"
LangString S_GAME ${LANG_FRENCH} "Jeu (obligatoire)"
LangString S_GAME ${LANG_SPANISH} "Juego (obligatorio)"
LangString S_GAME ${LANG_KOREAN} "게임 (필수)"
LangString S_DESK ${LANG_ENGLISH} "Desktop shortcut"
LangString S_DESK ${LANG_RUSSIAN} "Ярлык на рабочем столе"
LangString S_DESK ${LANG_FRENCH} "Raccourci sur le bureau"
LangString S_DESK ${LANG_SPANISH} "Acceso directo en el escritorio"
LangString S_DESK ${LANG_KOREAN} "바탕 화면 바로 가기"
LangString S_MENU ${LANG_ENGLISH} "Start menu shortcut"
LangString S_MENU ${LANG_RUSSIAN} "Ярлык в меню «Пуск»"
LangString S_MENU ${LANG_FRENCH} "Raccourci dans le menu Démarrer"
LangString S_MENU ${LANG_SPANISH} "Acceso directo en el menú Inicio"
LangString S_MENU ${LANG_KOREAN} "시작 메뉴 바로 가기"
LangString S_RUN ${LANG_ENGLISH} "Close the game before continuing."
LangString S_RUN ${LANG_RUSSIAN} "Закройте игру перед продолжением."
LangString S_RUN ${LANG_FRENCH} "Fermez le jeu avant de continuer."
LangString S_RUN ${LANG_SPANISH} "Cierra el juego antes de continuar."
LangString S_RUN ${LANG_KOREAN} "계속하기 전에 게임을 종료하세요."

Section "$(S_GAME)" SecGame
  SectionIn RO
  SetOutPath "$INSTDIR"
  SetOverwrite try
  retry:
  ClearErrors
  File "Snake3D.exe"
  IfErrors 0 copied
    MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "$(S_RUN)" /SD IDCANCEL IDRETRY retry
    Abort
  copied:
  WriteUninstaller "$INSTDIR\Uninstall.exe"
  WriteRegStr HKCU "${KEY}" "DisplayName" "Snake 3D"
  WriteRegStr HKCU "${KEY}" "DisplayIcon" "$INSTDIR\Snake3D.exe"
  WriteRegStr HKCU "${KEY}" "DisplayVersion" "1.0"
  WriteRegStr HKCU "${KEY}" "InstallLocation" "$INSTDIR"
  WriteRegStr HKCU "${KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
  WriteRegDWORD HKCU "${KEY}" "NoModify" 1
  WriteRegDWORD HKCU "${KEY}" "NoRepair" 1
SectionEnd

Section "$(S_DESK)" SecDesk
  CreateShortcut "$DESKTOP\Snake 3D.lnk" "$INSTDIR\Snake3D.exe"
SectionEnd

Section "$(S_MENU)" SecMenu
  CreateShortcut "$SMPROGRAMS\Snake 3D.lnk" "$INSTDIR\Snake3D.exe"
SectionEnd

Function .onInit
  !insertmacro MUI_LANGDLL_DISPLAY
FunctionEnd

Function un.onInit
  !insertmacro MUI_UNGETLANGUAGE
FunctionEnd

Section "Uninstall"
  Delete "$INSTDIR\Snake3D.exe"
  IfFileExists "$INSTDIR\Snake3D.exe" 0 gone
    MessageBox MB_OK|MB_ICONEXCLAMATION "$(S_RUN)" /SD IDOK
    Abort
  gone:
  Delete "$INSTDIR\Uninstall.exe"
  RMDir "$INSTDIR"
  Delete "$DESKTOP\Snake 3D.lnk"
  Delete "$SMPROGRAMS\Snake 3D.lnk"
  DeleteRegKey HKCU "${KEY}"
SectionEnd
