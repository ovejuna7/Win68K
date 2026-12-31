@echo off
setlocal
"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy RemoteSigned -File "%~dp0scripts\Write-SE30Floppy.ps1" -VerifyA
set "result=%ERRORLEVEL%"
pause
exit /b %result%
