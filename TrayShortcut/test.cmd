@echo off
cd /d "%~dp0"
call build.cmd test || exit /b 1
Test.exe %*
set result=%errorlevel%
del Test.exe
exit /b %result%
