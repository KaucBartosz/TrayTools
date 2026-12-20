@echo off
cd /d "%~dp0"
windres Appearance.rc -o TestResources.o || exit /b 1
g++ -std=c++17 -Os -flto -municode -static -s Test.cpp TestResources.o -o Test.exe -lshell32 -lgdi32 -luser32 -lole32 -luuid -ladvapi32 -lruntimeobject -lwindowscodecs -ldwmapi -lcomdlg32 || exit /b 1
del TestResources.o
Test.exe
exit /b %errorlevel%
