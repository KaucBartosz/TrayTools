@echo off
cd /d "%~dp0"
g++ -std=c++17 -Os -Wall -Wextra -fno-exceptions -fno-rtti -municode -mwindows -static -s -Wl,--no-insert-timestamp TrayPointer.cpp -o TrayPointer.exe -ladvapi32 -lole32 -luuid -lshell32 -lgdi32 -lshcore
exit /b %errorlevel%
