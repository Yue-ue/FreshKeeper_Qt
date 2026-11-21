$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$qtRoot = 'D:\software\qt\6.11.2\mingw_64'
$mingwRoot = 'D:\software\qt\Tools\mingw1310_64'
$buildRoot = Join-Path $projectRoot 'build_release'
$releaseDir = Join-Path $buildRoot 'release'
$qmake = Join-Path $qtRoot 'bin\qmake.exe'
$make = Join-Path $mingwRoot 'bin\mingw32-make.exe'
$windeployqt = Join-Path $qtRoot 'bin\windeployqt.exe'
if (!(Test-Path $qmake) -or !(Test-Path $make) -or !(Test-Path $windeployqt)) { throw 'Qt toolchain not found under D:\software\qt.' }
New-Item -ItemType Directory -Force -Path $buildRoot | Out-Null
$env:PATH = "$($mingwRoot)\bin;$($qtRoot)\bin;" + $env:PATH
Push-Location $buildRoot
try { & $qmake (Join-Path $projectRoot 'FreshKeeper.pro') -o Makefile; & $make -j2 } finally { Pop-Location }
& $windeployqt --release --compiler-runtime --no-translations (Join-Path $releaseDir 'FreshKeeper.exe')
$driverDir = Join-Path $releaseDir 'sqldrivers'
if (!(Test-Path (Join-Path $driverDir 'qsqlite.dll'))) { throw 'SQLite Qt driver qsqlite.dll is missing from the deployment.' }
Get-ChildItem -LiteralPath $driverDir -File | Where-Object { $_.Name -ne 'qsqlite.dll' } | Remove-Item -Force
Write-Host "Release package generated: $releaseDir"
Write-Host 'Copy or compress the whole release folder, not only the exe.'
