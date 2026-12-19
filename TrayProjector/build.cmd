@echo off
cd /d "%~dp0"
windres -DTRAY_APP=TrayProjector ..\TrayVersion.rc -o Version.o || exit /b 1
g++ -std=c++17 -Wall -Wextra -Os -flto -fno-exceptions -fno-rtti -municode -mwindows -static -s TrayProjector.cpp Version.o -o TrayProjector.exe -lshell32 -lgdi32 -luser32 -lole32 -luuid -ladvapi32
set result=%errorlevel%
del Version.o
exit /b %result%
