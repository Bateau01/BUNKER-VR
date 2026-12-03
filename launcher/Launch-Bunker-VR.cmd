@echo off
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Launch-Bunker-VR.ps1" %*
if errorlevel 1 pause
