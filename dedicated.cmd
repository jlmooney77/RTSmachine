@echo off
setlocal
if not defined UE_ROOT (
    echo Set UE_ROOT to a Win64 Server and Client capable Unreal engine.
    exit /b 2
)
set "UAT=%UE_ROOT%\Engine\Build\BatchFiles\RunUAT.bat"
if not exist "%UAT%" (
    echo Missing "%UAT%"
    exit /b 2
)
if not defined RTS_DEDICATED_ARCHIVE set "RTS_DEDICATED_ARCHIVE=%~dp0.out\Dedicated"
if /i "%~1"=="server" goto server
if /i "%~1"=="client" goto client
if not "%~1"=="" exit /b 2
:server
call :package Server -server -noclient
if errorlevel 1 exit /b %errorlevel%
if /i "%~1"=="server" exit /b 0
:client
call :package Client -client
exit /b %errorlevel%

:package
call "%UAT%" BuildCookRun "-project=%~dp0RTSmachine.uproject" -noP4 -unattended -utf8output -platform=Win64 -serverplatform=Win64 -serverconfig=Development -clientconfig=Development %2 %3 -build -cook -map=/Engine/Maps/Entry -stage -pak -archive "-archivedirectory=%RTS_DEDICATED_ARCHIVE%"
if errorlevel 1 exit /b %errorlevel%
if not exist "%RTS_DEDICATED_ARCHIVE%\Windows%1\RTSmachine%1.exe" (
    echo Missing Windows%1 launcher in "%RTS_DEDICATED_ARCHIVE%".
    exit /b 1
)
exit /b 0
