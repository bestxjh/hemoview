@echo off
rem Run HemoView with the exact Qt/MinGW runtime it was built against.
rem Usage: run.cmd [image]
setlocal
set PATH=D:\Qt\6.12.0\mingw_64\bin;D:\Qt\Tools\mingw1310_64\bin;%PATH%
"%~dp0build\hemoview.exe" %*
