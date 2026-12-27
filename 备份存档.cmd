@echo off
setlocal
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%~dp0tools\backup.ps1"
set "rc=%ERRORLEVEL%"
pause
exit /b %rc%
