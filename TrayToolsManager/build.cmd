@echo off
setlocal
cd /d "%~dp0"
windres -c 65001 Manager.rc -o Manager.o || exit /b 1
g++ -std=c++17 -Wall -Wextra -Os -municode -mwindows -static -s Manager.cpp Manager.o -o TrayToolsManager.exe -lshell32 -lole32 -luuid -ladvapi32 -lcomctl32 -lgdi32
set result=%errorlevel%
del Manager.o
exit /b %result%
