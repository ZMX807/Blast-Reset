@echo off
setlocal
title Blast Reset - Starting
cd /d "%~dp0Game\Windows"
if not exist "Campus.exe" (
 echo Keep the Game folder next to this launcher.
 pause
 exit /b 1
)
echo Loading the model. The first launch can take a moment.
start "" "%CD%\Campus.exe" -enablehighdpi -NoTrace -NoMessaging -NoScreenMessages -dx11 -SafeView
