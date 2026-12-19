@echo off
cd /d "%~dp0"
g++ -std=c++17 -Os -municode -static -s Test.cpp -o Test.exe -lshell32 -lgdi32 -luser32 -lole32 -luuid -ladvapi32  || exit /b 1
Test.exe
exit /b %errorlevel%
