@echo off
setlocal
where cl.exe >nul 2>nul || call :findTools || exit /b 1
pushd "%~dp0" || exit /b 1
rc /nologo /fo "%TEMP%\LightDeskClock.res" clock.rc || exit /b 1
cl /nologo /utf-8 /std:c++17 /EHsc /O1 /MT /W4 clock.cpp "%TEMP%\LightDeskClock.res" user32.lib gdi32.lib advapi32.lib shell32.lib d2d1.lib dwrite.lib winhttp.lib dwmapi.lib windowsapp.lib bcrypt.lib version.lib /Fe:DeskClock.next.exe /Fo:"%TEMP%\LightDeskClock-build.obj" /link /SUBSYSTEM:WINDOWS
if errorlevel 1 exit /b 1
move /y DeskClock.next.exe DeskClock.exe >nul
set "build_result=%errorlevel%"
popd
exit /b %build_result%
:findTools
set "locator=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if exist "%locator%" for /f "usebackq delims=" %%D in (`"%locator%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
    call "%%D\VC\Auxiliary\Build\vcvars64.bat"
    exit /b
)
echo Visual Studio x64 C++ build tools not found. 1>&2
exit /b 1
