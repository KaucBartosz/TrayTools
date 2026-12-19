@echo off
cd /d "%~dp0"
g++ -std=c++17 -Wall -Wextra -municode -Os -flto -DTRAY_TEST Tests.cpp Network.cpp Config.cpp -ladvapi32 -o Tests.exe -static -liphlpapi -lws2_32 -lole32 -luuid || exit /b 1
Tests.exe %*
exit /b %errorlevel%
