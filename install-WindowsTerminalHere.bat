@echo off
setlocal
title Windows Terminal Here
echo ============================================================
echo   Windows Terminal Here - Installer
echo ============================================================
echo.
echo This adds two options to your right-click menu for folders,
echo folder backgrounds and drives:
echo.
echo   1. Open Windows Terminal Here
echo      Opens Terminal in that location.
echo.
echo   2. Open Terminal as Admin here
echo      Opens Terminal in that location with administrator rights.
echo      Windows will ask for permission each time you use it.
echo.
echo What it changes:
echo   - Adds registry keys under HKEY_CURRENT_USER\Software\Classes
echo   - Affects your user account only
echo   - Copies no files and replaces earlier copies of these two entries
echo.
echo Windows Terminal must already be installed.
echo On Windows 11, look under "Show more options" unless the classic
echo right-click menu is turned on.
echo.
echo USE AT YOUR OWN RISK.
echo.
choice /c YN /n /m "Are you sure you want to do this? [Y/N] "
if errorlevel 2 exit /b 0

set "ICON="
for /f "usebackq delims=" %%I in (`powershell -NoProfile -Command "(Get-AppxPackage Microsoft.WindowsTerminal).InstallLocation"`) do set "ICON=%%I\WindowsTerminal.exe,0"
set "FAILED="

reg add "HKCU\Software\Classes\Directory\Shell\WindowsTerminalHere" /ve /d "Open Windows &Terminal Here" /f >nul || set "FAILED=1"
if defined ICON reg add "HKCU\Software\Classes\Directory\Shell\WindowsTerminalHere" /v Icon /d "%ICON%" /f >nul
reg add "HKCU\Software\Classes\Directory\Shell\WindowsTerminalHere\command" /ve /t REG_EXPAND_SZ /d ^"%%LOCALAPPDATA%%\Microsoft\WindowsApps\wt.exe -d \^"%%1\^"^" /f >nul || set "FAILED=1"
reg add "HKCU\Software\Classes\Directory\Shell\WindowsTerminalHereAdmin" /ve /d "Open Terminal as &Admin here" /f >nul || set "FAILED=1"
if defined ICON reg add "HKCU\Software\Classes\Directory\Shell\WindowsTerminalHereAdmin" /v Icon /d "%ICON%" /f >nul
reg add "HKCU\Software\Classes\Directory\Shell\WindowsTerminalHereAdmin\command" /ve /t REG_EXPAND_SZ /d ^"cmd.exe /d /c set \^"WTDIR=%%V.\^" ^&^& powershell.exe -NoProfile -WindowStyle Hidden -Command \^"Start-Process wt.exe -Verb RunAs -ArgumentList ^('-d \\\^"' + $env:WTDIR.Replace^(';','\;'^) + '\\\^"'^)\^"^" /f >nul || set "FAILED=1"
reg add "HKCU\Software\Classes\Directory\Background\Shell\WindowsTerminalHere" /ve /d "Open Windows &Terminal Here" /f >nul || set "FAILED=1"
if defined ICON reg add "HKCU\Software\Classes\Directory\Background\Shell\WindowsTerminalHere" /v Icon /d "%ICON%" /f >nul
reg add "HKCU\Software\Classes\Directory\Background\Shell\WindowsTerminalHere\command" /ve /t REG_EXPAND_SZ /d ^"%%LOCALAPPDATA%%\Microsoft\WindowsApps\wt.exe -d \^"%%V\^"^" /f >nul || set "FAILED=1"
reg add "HKCU\Software\Classes\Directory\Background\Shell\WindowsTerminalHereAdmin" /ve /d "Open Terminal as &Admin here" /f >nul || set "FAILED=1"
if defined ICON reg add "HKCU\Software\Classes\Directory\Background\Shell\WindowsTerminalHereAdmin" /v Icon /d "%ICON%" /f >nul
reg add "HKCU\Software\Classes\Directory\Background\Shell\WindowsTerminalHereAdmin\command" /ve /t REG_EXPAND_SZ /d ^"cmd.exe /d /c set \^"WTDIR=%%V.\^" ^&^& powershell.exe -NoProfile -WindowStyle Hidden -Command \^"Start-Process wt.exe -Verb RunAs -ArgumentList ^('-d \\\^"' + $env:WTDIR.Replace^(';','\;'^) + '\\\^"'^)\^"^" /f >nul || set "FAILED=1"
reg add "HKCU\Software\Classes\Drive\Shell\WindowsTerminalHere" /ve /d "Open Windows &Terminal Here" /f >nul || set "FAILED=1"
if defined ICON reg add "HKCU\Software\Classes\Drive\Shell\WindowsTerminalHere" /v Icon /d "%ICON%" /f >nul
reg add "HKCU\Software\Classes\Drive\Shell\WindowsTerminalHere\command" /ve /t REG_EXPAND_SZ /d ^"%%LOCALAPPDATA%%\Microsoft\WindowsApps\wt.exe -d \^"%%V.\^"^" /f >nul || set "FAILED=1"
reg add "HKCU\Software\Classes\Drive\Shell\WindowsTerminalHereAdmin" /ve /d "Open Terminal as &Admin here" /f >nul || set "FAILED=1"
if defined ICON reg add "HKCU\Software\Classes\Drive\Shell\WindowsTerminalHereAdmin" /v Icon /d "%ICON%" /f >nul
reg add "HKCU\Software\Classes\Drive\Shell\WindowsTerminalHereAdmin\command" /ve /t REG_EXPAND_SZ /d ^"cmd.exe /d /c set \^"WTDIR=%%V.\^" ^&^& powershell.exe -NoProfile -WindowStyle Hidden -Command \^"Start-Process wt.exe -Verb RunAs -ArgumentList ^('-d \\\^"' + $env:WTDIR.Replace^(';','\;'^) + '\\\^"'^)\^"^" /f >nul || set "FAILED=1"

if defined FAILED (echo Something went wrong. See the messages above.) else (echo Done.)
timeout /t 5 >nul
