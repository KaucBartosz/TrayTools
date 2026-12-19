@echo off
cd /d "%~dp0"
windres Icons.rc -o Icons.o || exit /b 1
windres -DTRAY_APP=TrayAudio ..\TrayVersion.rc -o Version.o || exit /b 1
g++ -std=c++17 -Os -Wall -Wextra -fno-exceptions -fno-rtti -fno-threadsafe-statics -municode -mwindows -static -s TrayAudio.cpp Version.o Icons.o -o TrayAudio.exe -ladvapi32 -lole32 -luuid -lshell32 -lgdi32 -limm32
set result=%errorlevel%
del Version.o
exit /b %result%
