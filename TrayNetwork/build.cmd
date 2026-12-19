@echo off
cd /d "%~dp0"
windres Resource.rc -o Resource.o || exit /b 1
set "out=TrayNetwork.exe"
if defined TRAY_OUTPUT set "out=%TRAY_OUTPUT%"
g++ -std=c++17 -Os -flto -Wall -Wextra -fno-exceptions -fno-rtti -ffunction-sections -fdata-sections -Wl,--gc-sections -municode -mwindows -static -s TrayNetwork.cpp Network.cpp Config.cpp Panel.cpp Indicators.cpp Resource.o -o "%out%" -ladvapi32 -liphlpapi -lws2_32 -lshell32 -lgdi32 -luser32 -lole32 -luuid
exit /b %errorlevel%
