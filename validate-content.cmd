@echo off
setlocal
if not defined UE_ROOT exit /b 2
set "PROJECT=%~dp0RTSmachine.uproject"
set "EDITOR=%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
if not exist "%EDITOR%" exit /b 2
call "%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" RTSmachineEditor Win64 Development "-Project=%PROJECT%" -WaitMutex
if not "%errorlevel%"=="0" exit /b 1
if not exist "%~dp0Saved" mkdir "%~dp0Saved"
set "LOG=%~dp0Saved\ContentValidation.log"
"%EDITOR%" "%PROJECT%" -run=RTSValidateContent -NullRHI -unattended -NoSound -NoP4 -nopause -stdout >"%LOG%" 2>&1
if not "%errorlevel%"=="0" goto failed
findstr /C:"RTS validation passed" "%LOG%" || goto failed
exit /b 0
:failed
echo Content validation failed. See "%LOG%".
findstr /C:"Error:" "%LOG%"
exit /b 1
