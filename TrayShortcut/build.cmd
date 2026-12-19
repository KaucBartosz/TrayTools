@echo off
cd /d "%~dp0"
set "src=TrayShortcut"
set "mode=-mwindows"
if /i "%~1"=="test" set "src=Test"
if /i "%~1"=="test" set "mode=-mconsole"
windres Dialog.rc -o Dialog.o || exit /b 1
set "output=%src%.exe"
if /i "%~1"=="stage" set "output=TrayShortcut.next.exe"
g++ -std=c++17 -Os -Wall -Wextra -fno-exceptions -fno-rtti -municode %mode% -static -s %src%.cpp Dialog.o -o %output% -lcomctl32 -lcomdlg32 -ladvapi32 -lole32 -luuid -lshell32 -lgdi32 -limm32 -lgdiplus -ldwmapi -lshcore
set result=%errorlevel%
del Dialog.o
exit /b %result%
