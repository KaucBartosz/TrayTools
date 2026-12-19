@echo off
cd /d "%~dp0"
windres -DTRAY_APP=TrayPointer ..\TrayVersion.rc -o Version.o || exit /b 1
g++ -std=c++17 -Os -Wall -Wextra -fno-exceptions -fno-rtti -municode -mwindows -static -s -Wl,--no-insert-timestamp TrayPointer.cpp Version.o -o TrayPointer.exe -ladvapi32 -lole32 -luuid -lshell32 -lgdi32 -lshcore
set result=%errorlevel%
del Version.o
exit /b %result%
