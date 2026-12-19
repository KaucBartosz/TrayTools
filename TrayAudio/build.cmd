@echo off
cd /d "%~dp0"
g++ -std=c++17 -Os -Wall -Wextra -fno-exceptions -fno-rtti -fno-threadsafe-statics -municode -mwindows -static -s TrayAudio.cpp -o TrayAudio.exe -lole32 -luuid -lshell32 -lgdi32 -limm32
