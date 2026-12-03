@echo off
rem Bunker VR with the CPU performance profile. Developer-only: not part of the
rem player installer since 1.00-R26JB (user decision, no profiling launcher in
rem release builds; absent from tools/stage_runtime.py SUPPORT_FILES).
rem Adds per-frame CPU busy/wait statistics to the runtime log and a 1 kHz
rem main-thread sample report, bunker-vr-<pid>-cpu.txt in the log folder
rem (rewritten every 20 s; the launcher prunes old reports, the support
rem collector does not gather them). The sampler briefly pauses the game's
rem main thread about 1000 times a second; expect slightly lower performance
rem than a normal launch.
set BUNKER_VR_PERF_PROFILE=2
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Launch-Bunker-VR.ps1" %*
if errorlevel 1 pause
