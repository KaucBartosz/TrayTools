@echo off
cd /d "%~dp0"
windres -DTRAY_APP=TrayMediaControl ..\TrayVersion.rc -o Version.o || exit /b 1
g++ -std=c++17 -Wall -Wextra -Os -flto -fno-exceptions -fno-rtti -municode -mwindows -static -s TrayMediaControl.cpp Version.o -o TrayMediaControl.exe -lshell32 -lgdi32 -luser32 -lole32 -luuid -ladvapi32 -lruntimeobject
set result=%errorlevel%
del Version.o
exit /b %result%
