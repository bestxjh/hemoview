@echo off
rem Wrapper: run build.ps1 with ExecutionPolicy Bypass (no system setting change).
rem Usage: build.cmd            (build, links OpenCV)
rem        build.cmd -NoOpenCV  (Qt decoding only)
rem        build.cmd -Clean     (wipe build dir first)
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0build.ps1" %*
exit /b %ERRORLEVEL%
