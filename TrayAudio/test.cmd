@echo off
cd /d "%~dp0"
windres Icons.rc -o Icons.o || exit /b 1
g++ -std=c++17 -Os -flto -Wall -Wextra -municode -static -s Test.cpp Icons.o -o Test.exe -ladvapi32 -lole32 -luuid -lshell32 -lgdi32 -limm32 || exit /b 1
Test.exe
exit /b %errorlevel%
