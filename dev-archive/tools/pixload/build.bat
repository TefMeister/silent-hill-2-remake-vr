@echo off
rem builds pixload.asi beside this file (MSVC Build Tools 2022)
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
cd /d "%~dp0"
cl /nologo /O2 /W3 /LD pixload.c /Fe:pixload.asi /link /NOLOGO
