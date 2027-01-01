@echo off
setlocal
if not defined UE_ROOT set "UE_ROOT=%USERPROFILE%\Epic Games\UE_5.9"
if not exist "%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" (
  echo UE 5.9 installation incomplete. Set UE_ROOT if installed elsewhere.
  exit /b 2
)
call "%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" RelayUEEditor Win64 Development -Project="%~dp0RelayUE.uproject" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=6 -NoUBA
exit /b %errorlevel%
