@echo off
setlocal
if not defined UE_ROOT set "UE_ROOT=%USERPROFILE%\Epic Games\UE_5.9"
call "%~dp0Build.cmd"
if errorlevel 1 (
  pause
  exit /b 1
)
"%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0RelayUE.uproject" -game -windowed -ResX=1920 -ResY=1080 -NoSplash
