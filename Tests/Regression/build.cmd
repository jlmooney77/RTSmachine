@echo off
call "%RTS_BUILD_BATCH%" RTSmachineEditor Win64 Development "-Project=%RTS_PROJECT%" -WaitMutex
exit /b %errorlevel%
