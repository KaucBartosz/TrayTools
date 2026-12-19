@echo off
cd /d "%~dp0"
set "test=%TEMP%\TrayPointerTests-%RANDOM%.exe"
g++ -std=c++17 -O2 -Wall -Wextra -DUNICODE -D_UNICODE -static Tests.cpp -o "%test%" -ladvapi32 -lole32 -luuid -lshell32 -lgdi32 -lshcore || exit /b 1
"%test%"
set "result=%errorlevel%"
del "%test%"
exit /b %result%
