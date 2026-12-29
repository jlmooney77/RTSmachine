@echo off
setlocal
if not defined UE_ROOT (
    echo Set UE_ROOT to the UE installation containing Engine.
    exit /b 2
)
set "UAT=%UE_ROOT%\Engine\Build\BatchFiles\RunUAT.bat"
if not exist "%UAT%" (
    echo RunUAT.bat not found in "%UE_ROOT%".
    exit /b 2
)
call "%~dp0validate-content.cmd"
if not "%errorlevel%"=="0" exit /b 1
if not defined RTS_ARCHIVE set "RTS_ARCHIVE=%~dp0.out\Packages"
call "%UAT%" BuildCookRun "-project=%~dp0RTSmachine.uproject" -noP4 -platform=Win64 -clientconfig=Development -unattended -utf8output -build -cook -map=/Engine/Maps/Entry -stage -pak -archive "-archivedirectory=%RTS_ARCHIVE%"
if not "%errorlevel%"=="0" exit /b 1
if not exist "%RTS_ARCHIVE%\Windows\RTSmachine.exe" (
    echo Windows game launcher missing after archive.
    exit /b 1
)
echo Game ready in "%RTS_ARCHIVE%\Windows"
exit /b 0
