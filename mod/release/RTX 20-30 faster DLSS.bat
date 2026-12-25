@echo off
rem Only for GeForce RTX 20 and 30 cards: puts a separate free tool in place that makes DLSS faster on them.
rem 1. Double-click this file: the tool's download page opens. Take the newest .zip and unpack it.
rem 2. Drop the unpacked folder on this file. To take the tool out again: type OFF when asked.
cd /d "%~dp0"
if not "%~1"=="" goto place
SH2VR.exe --older-card page
echo.
set "answer="
set /p answer=Type OFF and Enter to take the tool out again, or just press Enter to close:
if /i "%answer%"=="OFF" SH2VR.exe --older-card off
pause
exit /b
:place
SH2VR.exe --older-card "%~1"
pause
