@echo off
cd /d "%~dp0"
g++ -std=c++17 -Wall -Wextra -Os -flto -fno-exceptions -fno-rtti -municode -mwindows -static -s TrayProjector.cpp -o TrayProjector.exe -lshell32 -lgdi32 -luser32 -lole32 -luuid -ladvapi32 
exit /b %errorlevel%
