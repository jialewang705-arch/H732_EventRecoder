@echo off
rem sync_keil_sources.cmd - wrapper for sync_keil_sources.ps1 (ASCII only: cmd reads ANSI)
rem Usage: tools\sync_keil_sources.cmd [project.uvprojx]
setlocal
set ROOT=%~dp0..
set PROJ=%~1
if "%PROJ%"=="" set PROJ=%ROOT%\firmware\h723_event_recorder\MDK-ARM\h723_event_recorder.uvprojx
powershell -NoProfile -ExecutionPolicy Bypass -File "%ROOT%\tools\sync_keil_sources.ps1" -Project "%PROJ%"
exit /b %ERRORLEVEL%
