@echo off
setlocal
set "action=%~1"
if not defined action set "action=preview"
powershell.exe -NoProfile -ExecutionPolicy RemoteSigned -File "%~dp0scripts\Win68K.ps1" "%action%" "%~2"
if errorlevel 1 (
  echo Win68K failed. See the message above.
  if "%~1"=="" pause
  exit /b 1
)
