Unicode true
!include "MUI2.nsh"
!include "x64.nsh"
!include "LogicLib.nsh"
!define APP "NASVIdeo"
!define KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\NASVIdeo"
!define ROOT "..\build"
Name "NASVIdeo"
OutFile "NASVIdeo-030-beta1-Setup-x64.exe"
InstallDir "$LOCALAPPDATA\Programs\NASVIdeo"
RequestExecutionLevel user
SetCompressor /SOLID zlib

ShowInstDetails nevershow
ShowUninstDetails nevershow
BrandingText "NASVIdeo  0.3.0 Open Beta 1"
VIProductVersion "0.3.0.1"
VIAddVersionKey /LANG=1041 "ProductName" "NASVIdeo"
VIAddVersionKey /LANG=1041 "FileDescription" "NASVIdeo セットアップ"
VIAddVersionKey /LANG=1041 "FileVersion" "0.3.0.1"
VIAddVersionKey /LANG=1041 "LegalCopyright" "© 2026 Neo Axis Systems"
VIAddVersionKey /LANG=1041 "CompanyName" "Neo Axis Systems"
!define MUI_LANGDLL_ALWAYSSHOW
!define MUI_ICON "NASVIdeo.ico"
!define MUI_UNICON "NASVIdeo.ico"
!define MUI_WELCOMEFINISHPAGE_BITMAP "brand0.bmp"
!define MUI_UNWELCOMEFINISHPAGE_BITMAP "brand0.bmp"
!define MUI_HEADERIMAGE
!define MUI_HEADERIMAGE_RIGHT
!define MUI_WELCOMEFINISHPAGE_BITMAP_STRETCH AspectFitHeight
!define MUI_UNWELCOMEFINISHPAGE_BITMAP_STRETCH AspectFitHeight
!define MUI_HEADERIMAGE_BITMAP_STRETCH AspectFitHeight
!define MUI_HEADERIMAGE_UNBITMAP_STRETCH AspectFitHeight
!define MUI_HEADERIMAGE_BITMAP "brand1.bmp"
!define MUI_HEADERIMAGE_UNBITMAP "brand1.bmp"
!define MUI_INSTFILESPAGE_COLORS "0C193C F7F5FF"
!define MUI_WELCOMEPAGE_TITLE "NASVIdeo 0.3.0 Open Beta 1"
!define MUI_WELCOMEPAGE_TEXT "$(str0)"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "$(Terms)"
!define MUI_COMPONENTSPAGE_TEXT_TOP "$(str1)"
!define MUI_COMPONENTSPAGE_NODESC
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_TITLE "$(str2)"
!define MUI_FINISHPAGE_TEXT "$(str3)"
!define MUI_FINISHPAGE_RUN "$INSTDIR\NASVIdeo.exe"
!define MUI_FINISHPAGE_RUN_TEXT "$(str4)"
!define MUI_FINISHPAGE_RUN_NOTCHECKED
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_UNPAGE_FINISH
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Japanese"
LicenseLangString Terms 1033 "..\build\Terms-en.txt"
LicenseLangString Terms 1041 "..\build\Terms-ja.txt"
LangString str0 1041 "コーデックは同梱していません。再生できる形式はWindows環境に依存します。未署名です。$\r$\n$\r$\n現在のユーザーにインストールします。既定のアプリは変更しません。$\r$\n$\r$\n$INSTDIR"
LangString str0 1033 "Uses Windows playback. No codecs included. Unsigned.$\r$\n$\r$\nInstalls for the current user without changing default apps.$\r$\n$\r$\n$INSTDIR"
LangString str1 1041 "デスクトップにショートカットを作成する場合は、チェックを入れてください。"
LangString str1 1033 "Select the optional desktop shortcut if desired."
LangString str2 1041 "インストールが完了しました"
LangString str2 1033 "Installation complete"
LangString str3 1041 "スタートメニューから NASVIdeo を起動できます。"
LangString str3 1033 "Open NASVIdeo from the Start menu."
LangString str4 1041 "NASVIdeo を起動する"
LangString str4 1033 "Launch NASVIdeo"
LangString str5 1041 "64ビット版の Windows が必要です。"
LangString str5 1033 "64-bit Windows is required."
LangString str6 1041 "別の場所にある NASVIdeo を先にアンインストールしてください。"
LangString str6 1033 "Uninstall the copy at the other location first."
LangString str7 1041 "保存先に同名のファイルがあります。既存のファイルを確認してください。"
LangString str7 1033 "A file with the same name already exists. Check the destination before installing."
LangString str8 1041 "NASVIdeo と関連ファイルを閉じ、書き込み権限を確認してください。"
LangString str8 1033 "Close NASVIdeo and any open files, then check write permissions."
LangString str9 1041 "NASVIdeo 本体"
LangString str9 1033 "NASVIdeo"
LangString str10 1041 "NASVIdeo 動画"
LangString str10 1033 "NASVIdeo video"
LangString str11 1041 "動画プレイヤー"
LangString str11 1033 "Video player"
LangString str12 1041 "デスクトップにショートカットを作成"
LangString str12 1033 "Create desktop shortcut"
!macro CheckFile FILE
 IfFileExists "$INSTDIR\${FILE}" 0 +5
 ClearErrors
 FileOpen $1 "$INSTDIR\${FILE}" a
 IfErrors busy
 FileClose $1
!macroend
Function .onInit
 IfSilent skipLanguage
 !insertmacro MUI_LANGDLL_DISPLAY
 skipLanguage:
 SetShellVarContext current
 ${IfNot} ${RunningX64}
 MessageBox MB_OK|MB_ICONSTOP "$(str5)" /SD IDOK
 Abort
 ${EndIf}
 SetRegView 64
 ReadRegStr $0 HKCU "${KEY}" "InstallLocation"
 StrCmp $0 "" fresh
 StrCmp $0 "$INSTDIR" check
 MessageBox MB_OK|MB_ICONSTOP "$(str6)" /SD IDOK
 Abort
 fresh:
 IfFileExists "$INSTDIR\NASVIdeo.exe" conflict
 IfFileExists "$INSTDIR\LICENSE" conflict
 IfFileExists "$INSTDIR\Terms-ja.txt" conflict
 IfFileExists "$INSTDIR\Terms-en.txt" conflict
 IfFileExists "$INSTDIR\LLVM-License.txt" conflict
 IfFileExists "$INSTDIR\NSIS-COPYING.txt" conflict
 IfFileExists "$INSTDIR\Readme.txt" conflict
 IfFileExists "$INSTDIR\Uninstall.exe" conflict
 Goto done
 conflict:
 MessageBox MB_OK|MB_ICONSTOP "$(str7)" /SD IDOK
 Abort
 check:
 !insertmacro CheckFile "NASVIdeo.exe"
 !insertmacro CheckFile "LICENSE"
 !insertmacro CheckFile "Terms-ja.txt"
 !insertmacro CheckFile "Terms-en.txt"
 !insertmacro CheckFile "LLVM-License.txt"
 !insertmacro CheckFile "NSIS-COPYING.txt"
 !insertmacro CheckFile "Readme.txt"
 !insertmacro CheckFile "Uninstall.exe"
 !insertmacro CheckFile "NASVIdeo.Core.exe"
 Goto done
 busy:
 MessageBox MB_OK|MB_ICONSTOP "$(str8)" /SD IDOK
 Abort
 done:
FunctionEnd
Section "$(str9)" Main
 SectionIn RO
 SetShellVarContext current
 SetRegView 64
 ClearErrors
 SetOutPath "$INSTDIR"
 WriteUninstaller "$INSTDIR\Uninstall.exe"
 IfErrors 0 +2
 Abort
 File "..\build\NASVIdeo.exe"
 File "..\build\LICENSE"
 File "..\build\Terms-ja.txt"
 File "..\build\Terms-en.txt"
 File "..\build\LLVM-License.txt"
 File "..\build\NSIS-COPYING.txt"
 File "..\build\Readme.txt"
 IfErrors 0 +2
 Abort
 WriteRegStr HKCU "Software\Classes\Applications\NASVIdeo.exe" "FriendlyAppName" "NASVIdeo"
 WriteRegStr HKCU "Software\Classes\Applications\NASVIdeo.exe\DefaultIcon" "" '"$INSTDIR\NASVIdeo.exe",0'
 WriteRegStr HKCU "Software\Classes\Applications\NASVIdeo.exe\shell\open\command" "" '"$INSTDIR\NASVIdeo.exe" "%1"'
 WriteRegStr HKCU "Software\Classes\NASVIdeo.Video" "" "$(str10)"
 WriteRegStr HKCU "Software\Classes\NASVIdeo.Video\DefaultIcon" "" '"$INSTDIR\NASVIdeo.exe",0'
 WriteRegStr HKCU "Software\Classes\NASVIdeo.Video\shell\open\command" "" '"$INSTDIR\NASVIdeo.exe" "%1"'
 WriteRegStr HKCU "Software\Classes\NASVIdeo.Video\Application" "ApplicationName" "NASVIdeo"
 WriteRegStr HKCU "Software\Classes\NASVIdeo.Video\Application" "ApplicationIcon" '"$INSTDIR\NASVIdeo.exe",0'
 WriteRegStr HKCU "Software\NASVIdeo\Capabilities" "ApplicationName" "NASVIdeo"
 WriteRegStr HKCU "Software\NASVIdeo\Capabilities" "ApplicationDescription" "$(str11)"
 WriteRegStr HKCU "Software\NASVIdeo\Capabilities" "ApplicationIcon" '"$INSTDIR\NASVIdeo.exe",0'
 WriteRegStr HKCU "Software\RegisteredApplications" "NASVIdeo" "Software\NASVIdeo\Capabilities"
 WriteRegStr HKCU "Software\Classes\Applications\NASVIdeo.exe\SupportedTypes" ".mp4" ""
 WriteRegStr HKCU "Software\Classes\.mp4\OpenWithProgids" "NASVIdeo.Video" ""
 WriteRegStr HKCU "Software\NASVIdeo\Capabilities\FileAssociations" ".mp4" "NASVIdeo.Video"
 WriteRegStr HKCU "Software\Classes\Applications\NASVIdeo.exe\SupportedTypes" ".m4v" ""
 WriteRegStr HKCU "Software\Classes\.m4v\OpenWithProgids" "NASVIdeo.Video" ""
 WriteRegStr HKCU "Software\NASVIdeo\Capabilities\FileAssociations" ".m4v" "NASVIdeo.Video"
 WriteRegStr HKCU "Software\Classes\Applications\NASVIdeo.exe\SupportedTypes" ".wmv" ""
 WriteRegStr HKCU "Software\Classes\.wmv\OpenWithProgids" "NASVIdeo.Video" ""
 WriteRegStr HKCU "Software\NASVIdeo\Capabilities\FileAssociations" ".wmv" "NASVIdeo.Video"
 WriteRegStr HKCU "Software\Classes\Applications\NASVIdeo.exe\SupportedTypes" ".avi" ""
 WriteRegStr HKCU "Software\Classes\.avi\OpenWithProgids" "NASVIdeo.Video" ""
 WriteRegStr HKCU "Software\NASVIdeo\Capabilities\FileAssociations" ".avi" "NASVIdeo.Video"
 WriteRegStr HKCU "Software\Classes\Applications\NASVIdeo.exe\SupportedTypes" ".mov" ""
 WriteRegStr HKCU "Software\Classes\.mov\OpenWithProgids" "NASVIdeo.Video" ""
 WriteRegStr HKCU "Software\NASVIdeo\Capabilities\FileAssociations" ".mov" "NASVIdeo.Video"
 WriteRegStr HKCU "Software\Classes\Applications\NASVIdeo.exe\SupportedTypes" ".mkv" ""
 WriteRegStr HKCU "Software\Classes\.mkv\OpenWithProgids" "NASVIdeo.Video" ""
 WriteRegStr HKCU "Software\NASVIdeo\Capabilities\FileAssociations" ".mkv" "NASVIdeo.Video"
 WriteRegStr HKCU "Software\Classes\Applications\NASVIdeo.exe\SupportedTypes" ".webm" ""
 WriteRegStr HKCU "Software\Classes\.webm\OpenWithProgids" "NASVIdeo.Video" ""
 WriteRegStr HKCU "Software\NASVIdeo\Capabilities\FileAssociations" ".webm" "NASVIdeo.Video"
 WriteRegStr HKCU "Software\Classes\Applications\NASVIdeo.exe\SupportedTypes" ".mpg" ""
 WriteRegStr HKCU "Software\Classes\.mpg\OpenWithProgids" "NASVIdeo.Video" ""
 WriteRegStr HKCU "Software\NASVIdeo\Capabilities\FileAssociations" ".mpg" "NASVIdeo.Video"
 WriteRegStr HKCU "Software\Classes\Applications\NASVIdeo.exe\SupportedTypes" ".mpeg" ""
 WriteRegStr HKCU "Software\Classes\.mpeg\OpenWithProgids" "NASVIdeo.Video" ""
 WriteRegStr HKCU "Software\NASVIdeo\Capabilities\FileAssociations" ".mpeg" "NASVIdeo.Video"
 WriteRegStr HKCU "Software\Classes\Applications\NASVIdeo.exe\SupportedTypes" ".flv" ""
 WriteRegStr HKCU "Software\Classes\.flv\OpenWithProgids" "NASVIdeo.Video" ""
 WriteRegStr HKCU "Software\NASVIdeo\Capabilities\FileAssociations" ".flv" "NASVIdeo.Video"
 WriteRegStr HKCU "Software\Classes\Applications\NASVIdeo.exe\SupportedTypes" ".ts" ""
 WriteRegStr HKCU "Software\Classes\.ts\OpenWithProgids" "NASVIdeo.Video" ""
 WriteRegStr HKCU "Software\NASVIdeo\Capabilities\FileAssociations" ".ts" "NASVIdeo.Video"
 WriteRegStr HKCU "Software\Classes\Applications\NASVIdeo.exe\SupportedTypes" ".m2ts" ""
 WriteRegStr HKCU "Software\Classes\.m2ts\OpenWithProgids" "NASVIdeo.Video" ""
 WriteRegStr HKCU "Software\NASVIdeo\Capabilities\FileAssociations" ".m2ts" "NASVIdeo.Video"
 WriteRegStr HKCU "Software\Classes\Applications\NASVIdeo.exe\SupportedTypes" ".mts" ""
 WriteRegStr HKCU "Software\Classes\.mts\OpenWithProgids" "NASVIdeo.Video" ""
 WriteRegStr HKCU "Software\NASVIdeo\Capabilities\FileAssociations" ".mts" "NASVIdeo.Video"
 WriteRegStr HKCU "Software\Classes\Applications\NASVIdeo.exe\SupportedTypes" ".vob" ""
 WriteRegStr HKCU "Software\Classes\.vob\OpenWithProgids" "NASVIdeo.Video" ""
 WriteRegStr HKCU "Software\NASVIdeo\Capabilities\FileAssociations" ".vob" "NASVIdeo.Video"
 WriteRegStr HKCU "Software\Classes\Applications\NASVIdeo.exe\SupportedTypes" ".ogv" ""
 WriteRegStr HKCU "Software\Classes\.ogv\OpenWithProgids" "NASVIdeo.Video" ""
 WriteRegStr HKCU "Software\NASVIdeo\Capabilities\FileAssociations" ".ogv" "NASVIdeo.Video"
 WriteRegStr HKCU "Software\Classes\Applications\NASVIdeo.exe\SupportedTypes" ".ogg" ""
 WriteRegStr HKCU "Software\Classes\.ogg\OpenWithProgids" "NASVIdeo.Video" ""
 WriteRegStr HKCU "Software\NASVIdeo\Capabilities\FileAssociations" ".ogg" "NASVIdeo.Video"
 WriteRegStr HKCU "Software\Classes\Applications\NASVIdeo.exe\SupportedTypes" ".hevc" ""
 WriteRegStr HKCU "Software\Classes\.hevc\OpenWithProgids" "NASVIdeo.Video" ""
 WriteRegStr HKCU "Software\NASVIdeo\Capabilities\FileAssociations" ".hevc" "NASVIdeo.Video"
 WriteRegStr HKCU "Software\Classes\Applications\NASVIdeo.exe\SupportedTypes" ".h265" ""
 WriteRegStr HKCU "Software\Classes\.h265\OpenWithProgids" "NASVIdeo.Video" ""
 WriteRegStr HKCU "Software\NASVIdeo\Capabilities\FileAssociations" ".h265" "NASVIdeo.Video"
 WriteRegStr HKCU "Software\Classes\Applications\NASVIdeo.exe\SupportedTypes" ".rmvb" ""
 WriteRegStr HKCU "Software\Classes\.rmvb\OpenWithProgids" "NASVIdeo.Video" ""
 WriteRegStr HKCU "Software\NASVIdeo\Capabilities\FileAssociations" ".rmvb" "NASVIdeo.Video"
 WriteRegStr HKCU "Software\Classes\Applications\NASVIdeo.exe\SupportedTypes" ".divx" ""
 WriteRegStr HKCU "Software\Classes\.divx\OpenWithProgids" "NASVIdeo.Video" ""
 WriteRegStr HKCU "Software\NASVIdeo\Capabilities\FileAssociations" ".divx" "NASVIdeo.Video"
 WriteRegStr HKCU "Software\Classes\Applications\NASVIdeo.exe\SupportedTypes" ".3gp" ""
 WriteRegStr HKCU "Software\Classes\.3gp\OpenWithProgids" "NASVIdeo.Video" ""
 WriteRegStr HKCU "Software\NASVIdeo\Capabilities\FileAssociations" ".3gp" "NASVIdeo.Video"
 WriteRegStr HKCU "Software\Classes\Applications\NASVIdeo.exe\SupportedTypes" ".mxf" ""
 WriteRegStr HKCU "Software\Classes\.mxf\OpenWithProgids" "NASVIdeo.Video" ""
 WriteRegStr HKCU "Software\NASVIdeo\Capabilities\FileAssociations" ".mxf" "NASVIdeo.Video"
 System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
 IfFileExists "$SMPROGRAMS\NASVIdeo.lnk" doneStart
 ClearErrors
 CreateShortcut "$SMPROGRAMS\NASVIdeo.lnk" "$INSTDIR\NASVIdeo.exe"
 IfErrors doneStart
 GetFileTime "$SMPROGRAMS\NASVIdeo.lnk" $2 $3
 WriteRegStr HKCU "${KEY}" "StartLink" "$2:$3"
 doneStart:
 WriteRegStr HKCU "${KEY}" "DisplayName" "NASVIdeo"
 WriteRegStr HKCU "${KEY}" "DisplayVersion" "0.3.0 Open Beta 1"
 WriteRegStr HKCU "${KEY}" "DisplayIcon" "$INSTDIR\NASVIdeo.exe"
 WriteRegStr HKCU "${KEY}" "InstallLocation" "$INSTDIR"
 WriteRegStr HKCU "${KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
 WriteRegDWORD HKCU "${KEY}" "NoModify" 1
 WriteRegDWORD HKCU "${KEY}" "NoRepair" 1
 WriteRegStr HKCU "${KEY}" "Publisher" "Neo Axis Systems"
 WriteRegDWORD HKCU "${KEY}" "EstimatedSize" 700
SectionEnd
Section /o "$(str12)" DesktopLink
 IfFileExists "$DESKTOP\NASVIdeo.lnk" doneDesk
 ClearErrors
 CreateShortcut "$DESKTOP\NASVIdeo.lnk" "$INSTDIR\NASVIdeo.exe"
 IfErrors doneDesk
 GetFileTime "$DESKTOP\NASVIdeo.lnk" $2 $3
 WriteRegStr HKCU "${KEY}" "DeskLink" "$2:$3"
 doneDesk:
SectionEnd
Section "Uninstall"
 SetShellVarContext current
 SetRegView 64
 ReadRegStr $0 HKCU "${KEY}" "InstallLocation"
 StrCmp $0 "$INSTDIR" +2
 Abort
 !insertmacro CheckFile "NASVIdeo.exe"
 !insertmacro CheckFile "LICENSE"
 !insertmacro CheckFile "Terms-ja.txt"
 !insertmacro CheckFile "Terms-en.txt"
 !insertmacro CheckFile "LLVM-License.txt"
 !insertmacro CheckFile "NSIS-COPYING.txt"
 !insertmacro CheckFile "Readme.txt"
 !insertmacro CheckFile "NASVIdeo.Core.exe"
 Goto readyDelete
 busy:
 MessageBox MB_OK|MB_ICONSTOP "$(str8)" /SD IDOK
 Abort
 readyDelete:
 ClearErrors
 Delete "$INSTDIR\NASVIdeo.exe"
 IfErrors 0 +3
 MessageBox MB_OK|MB_ICONSTOP "$(str8)" /SD IDOK
 Abort
 DeleteRegValue HKCU "Software\RegisteredApplications" "NASVIdeo"
 DeleteRegKey HKCU "Software\NASVIdeo\Capabilities"
 DeleteRegKey /ifempty HKCU "Software\NASVIdeo"
 DeleteRegKey HKCU "Software\Classes\NASVIdeo.Video"
 DeleteRegKey HKCU "Software\Classes\Applications\NASVIdeo.exe"
 DeleteRegValue HKCU "Software\Classes\.mp4\OpenWithProgids" "NASVIdeo.Video"
 DeleteRegKey /ifempty HKCU "Software\Classes\.mp4\OpenWithProgids"
 DeleteRegKey /ifempty HKCU "Software\Classes\.mp4"
 DeleteRegValue HKCU "Software\Classes\.m4v\OpenWithProgids" "NASVIdeo.Video"
 DeleteRegKey /ifempty HKCU "Software\Classes\.m4v\OpenWithProgids"
 DeleteRegKey /ifempty HKCU "Software\Classes\.m4v"
 DeleteRegValue HKCU "Software\Classes\.wmv\OpenWithProgids" "NASVIdeo.Video"
 DeleteRegKey /ifempty HKCU "Software\Classes\.wmv\OpenWithProgids"
 DeleteRegKey /ifempty HKCU "Software\Classes\.wmv"
 DeleteRegValue HKCU "Software\Classes\.avi\OpenWithProgids" "NASVIdeo.Video"
 DeleteRegKey /ifempty HKCU "Software\Classes\.avi\OpenWithProgids"
 DeleteRegKey /ifempty HKCU "Software\Classes\.avi"
 DeleteRegValue HKCU "Software\Classes\.mov\OpenWithProgids" "NASVIdeo.Video"
 DeleteRegKey /ifempty HKCU "Software\Classes\.mov\OpenWithProgids"
 DeleteRegKey /ifempty HKCU "Software\Classes\.mov"
 DeleteRegValue HKCU "Software\Classes\.mkv\OpenWithProgids" "NASVIdeo.Video"
 DeleteRegKey /ifempty HKCU "Software\Classes\.mkv\OpenWithProgids"
 DeleteRegKey /ifempty HKCU "Software\Classes\.mkv"
 DeleteRegValue HKCU "Software\Classes\.webm\OpenWithProgids" "NASVIdeo.Video"
 DeleteRegKey /ifempty HKCU "Software\Classes\.webm\OpenWithProgids"
 DeleteRegKey /ifempty HKCU "Software\Classes\.webm"
 DeleteRegValue HKCU "Software\Classes\.mpg\OpenWithProgids" "NASVIdeo.Video"
 DeleteRegKey /ifempty HKCU "Software\Classes\.mpg\OpenWithProgids"
 DeleteRegKey /ifempty HKCU "Software\Classes\.mpg"
 DeleteRegValue HKCU "Software\Classes\.mpeg\OpenWithProgids" "NASVIdeo.Video"
 DeleteRegKey /ifempty HKCU "Software\Classes\.mpeg\OpenWithProgids"
 DeleteRegKey /ifempty HKCU "Software\Classes\.mpeg"
 DeleteRegValue HKCU "Software\Classes\.flv\OpenWithProgids" "NASVIdeo.Video"
 DeleteRegKey /ifempty HKCU "Software\Classes\.flv\OpenWithProgids"
 DeleteRegKey /ifempty HKCU "Software\Classes\.flv"
 DeleteRegValue HKCU "Software\Classes\.ts\OpenWithProgids" "NASVIdeo.Video"
 DeleteRegKey /ifempty HKCU "Software\Classes\.ts\OpenWithProgids"
 DeleteRegKey /ifempty HKCU "Software\Classes\.ts"
 DeleteRegValue HKCU "Software\Classes\.m2ts\OpenWithProgids" "NASVIdeo.Video"
 DeleteRegKey /ifempty HKCU "Software\Classes\.m2ts\OpenWithProgids"
 DeleteRegKey /ifempty HKCU "Software\Classes\.m2ts"
 DeleteRegValue HKCU "Software\Classes\.mts\OpenWithProgids" "NASVIdeo.Video"
 DeleteRegKey /ifempty HKCU "Software\Classes\.mts\OpenWithProgids"
 DeleteRegKey /ifempty HKCU "Software\Classes\.mts"
 DeleteRegValue HKCU "Software\Classes\.vob\OpenWithProgids" "NASVIdeo.Video"
 DeleteRegKey /ifempty HKCU "Software\Classes\.vob\OpenWithProgids"
 DeleteRegKey /ifempty HKCU "Software\Classes\.vob"
 DeleteRegValue HKCU "Software\Classes\.ogv\OpenWithProgids" "NASVIdeo.Video"
 DeleteRegKey /ifempty HKCU "Software\Classes\.ogv\OpenWithProgids"
 DeleteRegKey /ifempty HKCU "Software\Classes\.ogv"
 DeleteRegValue HKCU "Software\Classes\.ogg\OpenWithProgids" "NASVIdeo.Video"
 DeleteRegKey /ifempty HKCU "Software\Classes\.ogg\OpenWithProgids"
 DeleteRegKey /ifempty HKCU "Software\Classes\.ogg"
 DeleteRegValue HKCU "Software\Classes\.hevc\OpenWithProgids" "NASVIdeo.Video"
 DeleteRegKey /ifempty HKCU "Software\Classes\.hevc\OpenWithProgids"
 DeleteRegKey /ifempty HKCU "Software\Classes\.hevc"
 DeleteRegValue HKCU "Software\Classes\.h265\OpenWithProgids" "NASVIdeo.Video"
 DeleteRegKey /ifempty HKCU "Software\Classes\.h265\OpenWithProgids"
 DeleteRegKey /ifempty HKCU "Software\Classes\.h265"
 DeleteRegValue HKCU "Software\Classes\.rmvb\OpenWithProgids" "NASVIdeo.Video"
 DeleteRegKey /ifempty HKCU "Software\Classes\.rmvb\OpenWithProgids"
 DeleteRegKey /ifempty HKCU "Software\Classes\.rmvb"
 DeleteRegValue HKCU "Software\Classes\.divx\OpenWithProgids" "NASVIdeo.Video"
 DeleteRegKey /ifempty HKCU "Software\Classes\.divx\OpenWithProgids"
 DeleteRegKey /ifempty HKCU "Software\Classes\.divx"
 DeleteRegValue HKCU "Software\Classes\.3gp\OpenWithProgids" "NASVIdeo.Video"
 DeleteRegKey /ifempty HKCU "Software\Classes\.3gp\OpenWithProgids"
 DeleteRegKey /ifempty HKCU "Software\Classes\.3gp"
 DeleteRegValue HKCU "Software\Classes\.mxf\OpenWithProgids" "NASVIdeo.Video"
 DeleteRegKey /ifempty HKCU "Software\Classes\.mxf\OpenWithProgids"
 DeleteRegKey /ifempty HKCU "Software\Classes\.mxf"
 System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
 Delete "$INSTDIR\LICENSE"
 Delete "$INSTDIR\Terms-ja.txt"
 Delete "$INSTDIR\Terms-en.txt"
 Delete "$INSTDIR\LLVM-License.txt"
 Delete "$INSTDIR\NSIS-COPYING.txt"
 Delete "$INSTDIR\Readme.txt"
 IfFileExists "$SMPROGRAMS\NASVIdeo.lnk" 0 skipStart
 GetFileTime "$SMPROGRAMS\NASVIdeo.lnk" $2 $3
 ReadRegStr $1 HKCU "${KEY}" "StartLink"
 StrCmp $1 "$2:$3" 0 skipStart
 Delete "$SMPROGRAMS\NASVIdeo.lnk"
 skipStart:
 IfFileExists "$DESKTOP\NASVIdeo.lnk" 0 skipDesk
 GetFileTime "$DESKTOP\NASVIdeo.lnk" $2 $3
 ReadRegStr $1 HKCU "${KEY}" "DeskLink"
 StrCmp $1 "$2:$3" 0 skipDesk
 Delete "$DESKTOP\NASVIdeo.lnk"
 skipDesk:
 DeleteRegKey HKCU "${KEY}"
 Delete "$INSTDIR\Uninstall.exe"
 RMDir "$INSTDIR"
SectionEnd
