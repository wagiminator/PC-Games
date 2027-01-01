# CI (and local) build for Windows with Visual Studio and NSIS: dist\NothingOnTonight-<ver>-x64-setup.exe and -portable.zip
# Run from the sources folder in PowerShell. Needs CMake, Visual Studio 2022 (C++) and NSIS (makensis).
$ErrorActionPreference = "Stop"
Set-Location (Join-Path $PSScriptRoot "..\..")
$ver = (Select-String -Path CMakeLists.txt -Pattern 'project\(nothingon VERSION ([0-9.]+)').Matches[0].Groups[1].Value
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed" }
cmake --build build --config Release
if ($LASTEXITCODE -ne 0) { throw "build failed" }
$exe = Get-ChildItem -Recurse build -Filter nothingon.exe | Select-Object -First 1
New-Item -ItemType Directory -Force dist\windows | Out-Null
Copy-Item $exe.FullName dist\windows\
Copy-Item -Recurse -Force data dist\windows\
$nsis = (Get-Command makensis -ErrorAction SilentlyContinue).Source
if (-not $nsis) { $nsis = "${env:ProgramFiles(x86)}\NSIS\makensis.exe" }
Push-Location packaging\windows
& $nsis /V2 /DSRC=..\..\dist\windows /DOUT=..\..\dist\NothingOnTonight-$ver-x64-setup.exe installer.nsi
Pop-Location
$port = "dist\NothingOnTonight-$ver-x64-portable"
New-Item -ItemType Directory -Force $port | Out-Null
Copy-Item -Recurse -Force dist\windows\* $port
"Progress and settings are kept in the folder NothingOnTonight-Data next to the program as long as this file is here.`r`nSpielstand und Einstellungen liegen im Ordner NothingOnTonight-Data neben dem Programm, solange diese Datei da ist." | Out-File -Encoding ascii "$port\portable.txt"
Compress-Archive -Force $port "$port.zip"
Remove-Item -Recurse -Force $port, dist\windows
Get-ChildItem dist
