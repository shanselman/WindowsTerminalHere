@echo off
setlocal
title Uninstall Windows Terminal Here

rem Administrator rights are needed; ask for them if missing.
net session >nul 2>&1
if errorlevel 1 (
    set "SELF=%~f0"
    powershell -NoProfile -Command "Start-Process -FilePath $env:SELF -Verb RunAs"
    exit /b
)

echo This removes both Windows Terminal entries from the right-click menu.
echo It changes the registry. USE AT YOUR OWN RISK.
echo.
choice /c YN /n /m "Continue? [Y/N] "
if errorlevel 2 exit /b 0

set "FAILED="
call :DelKey "HKCR\Directory\Shell\WindowsTerminalHere"
call :DelKey "HKCR\Directory\Background\Shell\WindowsTerminalHere"
call :DelKey "HKCR\Drive\Shell\WindowsTerminalHere"
call :DelKey "HKCR\Directory\Shell\WindowsTerminalHereAdmin"
call :DelKey "HKCR\Directory\Background\Shell\WindowsTerminalHereAdmin"
call :DelKey "HKCR\Drive\Shell\WindowsTerminalHereAdmin"
call :DelKey "HKLM\Software\Microsoft\Windows\CurrentVersion\Uninstall\WindowsTerminalHere"

if exist "%SystemRoot%\INF\WindowsTerminalHere.inf" (
    del /f /q "%SystemRoot%\INF\WindowsTerminalHere.inf"
    if exist "%SystemRoot%\INF\WindowsTerminalHere.inf" set "FAILED=1"
)

echo.
if defined FAILED (
    echo Some items could not be removed. See the messages above.
) else (
    echo Uninstall complete.
)
pause
exit /b

:DelKey
reg query "%~1" >nul 2>&1
if errorlevel 1 (
    echo Not found, skipping: %~1
    exit /b
)
reg delete "%~1" /f >nul
if errorlevel 1 (
    set "FAILED=1"
    echo FAILED: %~1
) else (
    echo Removed: %~1
)
exit /b
