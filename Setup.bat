@echo off
setlocal

cd /d "%~dp0"

echo Setting up Friday Night Funkin' - Amethyst Engine for Windows...

py -3 --version >NUL 2>&1
if errorlevel 1 goto PythonNotInstalledError

call py -3 Scripts\funkin_assets_downloader.py
if errorlevel 1 goto AssetsDownloadError

call GenerateProjectFiles.bat nopause
if errorlevel 1 goto ProjectGenError

echo Setup complete!
pause
exit /b 0

:PythonNotInstalledError
echo Python 3 was not found! Please install Python, ensure the py launcher is available and then rerun this script.
pause
exit /b 1

:AssetsDownloadError
echo Failed to download the Friday Night Funkin' assets! Check your network connection and rerun this script.
pause
exit /b 1

:ProjectGenError
echo Failed to generate Visual Studio project files!
pause
exit /b 1
