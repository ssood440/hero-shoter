@echo off
setlocal
if not defined UE_ROOT set "UE_ROOT=%USERPROFILE%\Epic Games\UE_5.9"
call "%UE_ROOT%\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%~dp0RelayUE.uproject" -noP4 -unattended -platform=Win64 -clientconfig=Shipping -build -cook -map=/Engine/Maps/Entry -stage -pak -compressed -archive -archivedirectory="%~dp0Release" -nodebuginfo -prereqs -ubtargs="-MaxParallelActions=6"
exit /b %errorlevel%
