@echo off
rem Copy Qt DLLs/plugins + MinGW runtime next to build\hemoview.exe,
rem so it can be double-clicked without setting PATH.
setlocal
set QT_BIN=D:\Qt\6.12.0\mingw_64\bin
set MINGW_BIN=D:\Qt\Tools\mingw1310_64\bin
set PATH=%QT_BIN%;%MINGW_BIN%;%PATH%
"%QT_BIN%\windeployqt.exe" --compiler-runtime --no-translations --no-opengl-sw "%~dp0build\hemoview.exe"
exit /b %ERRORLEVEL%
