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
try {
    & $qmake (Join-Path $projectRoot 'FreshKeeper.pro') 'CONFIG+=release' 'CONFIG-=debug' -o Makefile
    if ($LASTEXITCODE -ne 0) { throw "qmake failed: $LASTEXITCODE" }
    & $make -j2
    if ($LASTEXITCODE -ne 0) { throw "Build failed: $LASTEXITCODE" }
} finally { Pop-Location }
if (!(Test-Path -LiteralPath (Join-Path $releaseDir 'FreshKeeper.exe'))) { throw 'Built executable is missing.' }
& $windeployqt --release --compiler-runtime --no-translations (Join-Path $releaseDir 'FreshKeeper.exe')
if ($LASTEXITCODE -ne 0) { throw "Qt deployment failed: $LASTEXITCODE" }
$driverDir = Join-Path $releaseDir 'sqldrivers'
if (!(Test-Path (Join-Path $driverDir 'qsqlite.dll'))) { throw 'SQLite Qt driver qsqlite.dll is missing from the deployment.' }
Get-ChildItem -LiteralPath $driverDir -File | Where-Object { $_.Name -ne 'qsqlite.dll' } | Remove-Item -Force
$manifestPath = Join-Path $releaseDir 'manifest.sha256'
$releaseBase = [IO.Path]::GetFullPath($releaseDir).TrimEnd('\') + '\'
Get-ChildItem -LiteralPath $releaseDir -File -Recurse | Where-Object { $_.FullName -ne $manifestPath } | Sort-Object FullName | ForEach-Object {
    $hash = Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256
    $relativeName = $_.FullName.Substring($releaseBase.Length)
    "$($hash.Hash.ToLowerInvariant())  $relativeName"
} | Set-Content -LiteralPath $manifestPath -Encoding UTF8
Write-Host "Release package generated: $releaseDir"
Write-Host 'Copy or compress the whole release folder, not only the exe.'
