@echo off
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS exit /b 2
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" -vcvars_ver=14.50
if errorlevel 1 exit /b 2
pushd "%~dp0.."
if not exist Intermediate mkdir Intermediate
cl /nologo /W4 /WX /EHsc /std:c++20 Tests\ObjectiveTests.cpp /Fo:Intermediate\ObjectiveTests.obj /Fe:Intermediate\ObjectiveTests.exe
if errorlevel 1 exit /b 1
Intermediate\ObjectiveTests.exe
exit /b %errorlevel%
