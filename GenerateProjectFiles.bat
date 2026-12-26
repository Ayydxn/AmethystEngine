@echo off

echo Generating Visual Studio project files...

call Source\ThirdParty\Premake\premake5.exe vs2026
if /i not "%~1"=="nopause" pause
