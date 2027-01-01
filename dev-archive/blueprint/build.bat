@echo off
rem Builds Gameworld Blueprint into dist\ (C#, the compiler that ships with Windows' .NET Framework 4, as Enhanced VR Presence).
rem kit\*.cs and app\Term.cs, TermButton.cs, Themes.cs, fonts\ are COPIES from enhanced-vr-presence (the family's look); not edited here.
setlocal
set HERE=%~dp0
if not exist "%HERE%dist" mkdir "%HERE%dist"
"%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:winexe /optimize+ /main:Program /platform:x64 /win32icon:"%HERE%app\blueprint.ico" /resource:"%HERE%app\fonts\ChakraPetch-Medium.ttf",ChakraPetch-Medium.ttf /resource:"%HERE%app\fonts\ChakraPetch-Bold.ttf",ChakraPetch-Bold.ttf ^
   /out:"%HERE%dist\GameworldBlueprint.exe" "%HERE%app\*.cs" "%HERE%kit\*.cs"
if errorlevel 1 (echo APP BUILD FAILED & exit /b 1)
copy /y "%HERE%app\fonts\ChakraPetch-OFL.txt" "%HERE%dist\ChakraPetch-OFL.txt" >nul
copy /y "%HERE%app\blueprint.ico" "%HERE%dist\blueprint.ico" >nul
echo BUILD OK: %HERE%dist
