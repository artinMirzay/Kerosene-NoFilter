@echo off
rem Adapted from the Kerosene Example Addon build (MIT). Run from a Visual Studio x64 prompt.
setlocal
cd /d "%~dp0"

rem The compiler: from an x64 Native Tools prompt, or found with vswhere like Kerosene's own build.bat.
where cl >nul 2>&1 && goto have_cl
set "VCVARS="
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto no_vswhere
rem Delayed expansion (!VSWHERE!) keeps the "Program Files (x86)" path from breaking the command line.
setlocal EnableDelayedExpansion
for /f "usebackq delims=" %%I in (`""!VSWHERE!" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath"`) do if exist "%%I\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS=%%I\VC\Auxiliary\Build\vcvars64.bat"
endlocal & set "VCVARS=%VCVARS%"
:no_vswhere
if not defined VCVARS (echo Visual Studio's C++ compiler was not found: install "Desktop development with C++", or run this from an x64 Native Tools prompt. & goto fail)
call "%VCVARS%" >nul
where cl >nul 2>&1 || (echo cl.exe is still not available. & goto fail)
:have_cl

if not exist build mkdir build
cd build || goto fail
set "MH=..\third_party\minhook"
lib /nologo /machine:x64 /def:..\third_party\vicehook\ViceHook.def /out:ViceHook.lib || goto fail
cl /nologo /O2 /MT /c %MH%\src\buffer.c %MH%\src\hook.c %MH%\src\trampoline.c %MH%\src\hde\hde64.c || goto fail
set "FLAGS=/nologo /std:c++17 /EHsc /O2 /MT /LD /utf-8 /DNOMINMAX /D_CRT_SECURE_NO_WARNINGS"
cl %FLAGS% /I%MH%\include ..\src\timecycle.cpp buffer.obj hook.obj trampoline.obj hde64.obj /Fe:NoFilterTimecycle.dll /link /NOLOGO /IMPLIB:NoFilterTimecycle.lib || goto fail
cl %FLAGS% /I..\third_party\kerosene ..\src\addon.cpp NoFilterTimecycle.lib ViceHook.lib /Fe:NoFilter.asi /link /NOLOGO || goto fail
echo Built build\NoFilter.asi and build\NoFilterTimecycle.dll
exit /b 0
:fail
echo Build stopped.
exit /b 1
