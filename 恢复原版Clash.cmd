@echo off
powershell.exe -NoProfile -File "%~dp0design\windows-start\install-cfw-adapter.ps1" -Restore
echo.
pause
