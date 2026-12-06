@echo off
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Launch-Bunker-VR.ps1" %*
rem R88ad (player reports: the window flashed and closed with no message). "if errorlevel 1" is false for the
rem NEGATIVE codes a crash reports (0xC0000005 = -1073741819), so any non-zero result now stops here.
if not "%errorlevel%"=="0" (
    echo.
    echo Bunker VR did not start ^(exit code %errorlevel%^).
    echo A record of this launch: %LOCALAPPDATA%\BunkerVR\launcher-last.log
    echo If your antivirus blocked or removed bunker_vr_injector.exe, allow it and run the installer again.
    pause
)
