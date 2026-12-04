# simstart.ps1: Silent Hill 2 on the pretend headset (the OpenXR Simulator), the installed plugin left as it is.
# The launcher's build folder has no uevr folder of its own (FAULTS.md 2026-12-04), so the AFW build is named here.
$exe = Join-Path $env:USERPROFILE 'github-backups\silent-hill-2-remake-vr\dev-archive\launcher\build\Release\SH2VR.exe'
$uevr = 'D:\claude video game stuff\tools\UEVR-nightly-AFW-beta.6'
$out = Join-Path $env:TEMP 'sh2vr_launch.txt'
Start-Process -FilePath $exe -ArgumentList 'play', '--sim', '--no-install', '--uevr', ('"' + $uevr + '"') -WorkingDirectory (Split-Path $exe) -RedirectStandardOutput $out -RedirectStandardError (Join-Path $env:TEMP 'sh2vr_launch_err.txt') -WindowStyle Minimized
for ($i = 0; $i -lt 40; $i++) { Start-Sleep -Seconds 3; if ((Get-Content $out -ErrorAction SilentlyContinue) -match 'UEVR loaded|went wrong') { break } }
Get-Content $out | Select-Object -Last 3
