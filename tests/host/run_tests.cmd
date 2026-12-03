@echo off
rem run_tests.cmd - host-side pure C unit tests (MinGW gcc)
rem
rem Notes:
rem   * compiles only HAL-free modules; app_m1.c is linked with stub_bsp.c;
rem   * test binaries go to tests\host\build (git-ignored);
rem   * when adding tests, append their .c files to the compile commands below.
rem
rem Usage: tests\host\run_tests.cmd from any directory.

setlocal
set ROOT=%~dp0..\..
set GCC=D:\MinGW\x86_64-13.1.0-release-win32-seh-msvcrt-rt_v11-rev1\mingw64\bin\gcc.exe
if not exist "%GCC%" set GCC=gcc

set OUT=%ROOT%\tests\host\build
if not exist "%OUT%" mkdir "%OUT%"

set INCLUDES=-I"%ROOT%\firmware\app" -I"%ROOT%\firmware\protocol" -I"%ROOT%\firmware\bsp" -I"%ROOT%\firmware\sensors"
set CFLAGS=-std=c11 -Wall -Wextra -Werror -O1 -g

echo [1/18] compiling test_smoke ...
"%GCC%" %CFLAGS% %INCLUDES% ^
  "%ROOT%\tests\host\test_smoke.c" ^
  "%ROOT%\tests\host\stub_bsp.c" ^
  "%ROOT%\firmware\app\app_m1.c" ^
  "%ROOT%\firmware\app\ring_buffer.c" ^
  "%ROOT%\firmware\app\synth_source.c" ^
  "%ROOT%\firmware\app\sensor_source.c" ^
  "%ROOT%\firmware\app\event_window.c" ^
  -o "%OUT%\test_smoke.exe"
if errorlevel 1 (
  echo [FAIL] compile test_smoke
  exit /b 1
)

echo [2/18] compiling test_timebase ...
"%GCC%" %CFLAGS% %INCLUDES% ^
  "%ROOT%\tests\host\test_timebase.c" ^
  "%ROOT%\firmware\bsp\timebase_math.c" ^
  -o "%OUT%\test_timebase.exe"
if errorlevel 1 (
  echo [FAIL] compile test_timebase
  exit /b 1
)

echo [3/18] compiling test_ring ...
"%GCC%" %CFLAGS% %INCLUDES% ^
  "%ROOT%\tests\host\test_ring.c" ^
  "%ROOT%\firmware\app\ring_buffer.c" ^
  -o "%OUT%\test_ring.exe"
if errorlevel 1 (
  echo [FAIL] compile test_ring
  exit /b 1
)

echo [4/18] compiling test_synth ...
"%GCC%" %CFLAGS% %INCLUDES% ^
  "%ROOT%\tests\host\test_synth.c" ^
  "%ROOT%\firmware\app\synth_source.c" ^
  -o "%OUT%\test_synth.exe"
if errorlevel 1 (
  echo [FAIL] compile test_synth
  exit /b 1
)

echo [5/18] compiling test_window ...
"%GCC%" %CFLAGS% %INCLUDES% ^
  "%ROOT%\tests\host\test_window.c" ^
  "%ROOT%\firmware\app\ring_buffer.c" ^
  "%ROOT%\firmware\app\event_window.c" ^
  -o "%OUT%\test_window.exe"
if errorlevel 1 (
  echo [FAIL] compile test_window
  exit /b 1
)

echo [6/18] compiling test_frame ...
"%GCC%" %CFLAGS% %INCLUDES% ^
  "%ROOT%\tests\host\test_frame.c" ^
  "%ROOT%\firmware\protocol\crc32.c" ^
  "%ROOT%\firmware\protocol\frame.c" ^
  -o "%OUT%\test_frame.exe"
if errorlevel 1 (
  echo [FAIL] compile test_frame
  exit /b 1
)

echo [7/18] running test_smoke ...
"%OUT%\test_smoke.exe"
if errorlevel 1 (
  echo [FAIL] test_smoke
  exit /b 1
)

echo [8/18] running test_timebase ...
"%OUT%\test_timebase.exe"
if errorlevel 1 (
  echo [FAIL] test_timebase
  exit /b 1
)

echo [9/18] running test_ring ...
"%OUT%\test_ring.exe"
if errorlevel 1 (
  echo [FAIL] test_ring
  exit /b 1
)

echo [10/18] running test_synth ...
"%OUT%\test_synth.exe"
if errorlevel 1 (
  echo [FAIL] test_synth
  exit /b 1
)

echo [11/18] running test_window ...
"%OUT%\test_window.exe"
if errorlevel 1 (
  echo [FAIL] test_window
  exit /b 1
)

echo [12/18] running test_frame ...
"%OUT%\test_frame.exe"
if errorlevel 1 (
  echo [FAIL] test_frame
  exit /b 1
)

echo [13/18] compiling test_sensor_source ...
"%GCC%" %CFLAGS% %INCLUDES% ^
  "%ROOT%\tests\host\test_sensor_source.c" ^
  "%ROOT%\firmware\app\sensor_source.c" ^
  "%ROOT%\firmware\app\synth_source.c" ^
  -o "%OUT%\test_sensor_source.exe"
if errorlevel 1 (
  echo [FAIL] compile test_sensor_source
  exit /b 1
)

echo [14/18] running test_sensor_source ...
"%OUT%\test_sensor_source.exe"
if errorlevel 1 (
  echo [FAIL] test_sensor_source
  exit /b 1
)

echo [15/18] compiling test_lsm6dsv16x_units ...
"%GCC%" %CFLAGS% %INCLUDES% ^
  "%ROOT%\tests\host\test_lsm6dsv16x_units.c" ^
  -o "%OUT%\test_lsm6dsv16x_units.exe"
if errorlevel 1 (
  echo [FAIL] compile test_lsm6dsv16x_units
  exit /b 1
)

echo [16/18] running test_lsm6dsv16x_units ...
"%OUT%\test_lsm6dsv16x_units.exe"
if errorlevel 1 (
  echo [FAIL] test_lsm6dsv16x_units
  exit /b 1
)

echo [17/18] compiling test_lsm6dsv16x_selftest_logic ...
"%GCC%" %CFLAGS% %INCLUDES% ^
  "%ROOT%\tests\host\test_lsm6dsv16x_selftest_logic.c" ^
  -o "%OUT%\test_lsm6dsv16x_selftest_logic.exe"
if errorlevel 1 (
  echo [FAIL] compile test_lsm6dsv16x_selftest_logic
  exit /b 1
)

echo [18/18] running test_lsm6dsv16x_selftest_logic ...
"%OUT%\test_lsm6dsv16x_selftest_logic.exe"
if errorlevel 1 (
  echo [FAIL] test_lsm6dsv16x_selftest_logic
  exit /b 1
)

echo.
echo ALL HOST TESTS PASSED
exit /b 0
