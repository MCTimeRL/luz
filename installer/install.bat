@echo off
rem Installs or updates LuzHook in every layer's mods folder: install.ps1 says how.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1" %*
echo.
pause
