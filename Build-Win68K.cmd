@echo off
setlocal
if "%~1"=="" (
  "%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy RemoteSigned -File "%~dp0scripts\Build.ps1"
) else (
  "%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy RemoteSigned -File "%~dp0scripts\Build.ps1" -Image "%~f1"
)
set "result=%ERRORLEVEL%"
if not "%result%"=="0" echo Build failed. See the first error above.
if not defined WIN68K_NO_PAUSE pause
exit /b %result%
