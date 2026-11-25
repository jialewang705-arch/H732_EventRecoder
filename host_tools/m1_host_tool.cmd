@echo off
rem m1_host_tool.cmd - wrapper for m1_host_tool.py
rem Tries: py -3 -> python -> DSH runtime python (last resort on this machine).
setlocal
set DIR=%~dp0
set PY=
where py >nul 2>nul
if not errorlevel 1 set PY=py -3
if "%PY%"=="" (
  where python >nul 2>nul
  if not errorlevel 1 set PY=python
)
if "%PY%"=="" (
  set PY=C:\Users\27813\.dsh\dsh-runtimes\dsh-primary-runtime\dependencies\python\python.exe
)
"%PY%" "%DIR%m1_host_tool.py" %*
exit /b %ERRORLEVEL%
