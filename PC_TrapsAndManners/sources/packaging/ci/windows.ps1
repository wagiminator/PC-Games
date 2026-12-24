# CI (and local) build for Windows with NSIS: dist\<Name>-<ver>-x64-setup.exe and -portable.zip
# Run in PowerShell. Needs NSIS (makensis); the Godot editor is downloaded. No compiler needed.
$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue"
Set-Location (Join-Path $PSScriptRoot "..\..")
$NAME = "TrapsAndManners"; $SLUG = "traps-and-manners"; $GODOT = "4.6.2-stable"
$ver = (Select-String -Path game\project.godot -Pattern '^config/version="([0-9.]+)"').Matches[0].Groups[1].Value
New-Item -ItemType Directory -Force build, dist | Out-Null
$ed = "build\Godot_v$($GODOT)_win64_console.exe"
if (-not (Test-Path $ed)) {
  $zip = "Godot_v$($GODOT)_win64.exe.zip"
  for ($i = 1; $i -le 5; $i++) {
    try { Invoke-WebRequest "https://github.com/godotengine/godot/releases/download/$GODOT/$zip" -OutFile "build\$zip"; break }
    catch { if ($i -eq 5) { throw }; Start-Sleep 15 }
  }
  Expand-Archive -Force "build\$zip" build
}
Expand-Archive -Force packaging\godot\runtime-windows-x86_64.zip build
function Run-Godot([string[]]$a) { $p = Start-Process -FilePath (Resolve-Path $ed) -ArgumentList $a -NoNewWindow -Wait -PassThru; return $p.ExitCode }
$here = (Get-Location).Path.Replace("\", "/")
Run-Godot @("--headless", "--path", "game", "--import") | Out-Null      # twice: the first run also builds the list of scripts
Run-Godot @("--headless", "--path", "game", "--import") | Out-Null
$win = "dist\windows"
if (Test-Path $win) { Remove-Item -Recurse -Force $win }
New-Item -ItemType Directory -Force $win | Out-Null
$orig = [IO.File]::ReadAllText("$here/game/export_presets.cfg")
try {
  $new = $orig.Replace("@RUNTIME@", "$here/build/runtime-windows-x86_64.exe").Replace("@ICON@", "$here/packaging/windows/$SLUG.ico")
  [IO.File]::WriteAllText("$here/game/export_presets.cfg", $new)      # without a byte order mark
  Run-Godot @("--headless", "--path", "game", "--export-release", "Windows", "$here/dist/windows/$NAME.exe") | Out-Null
} finally { [IO.File]::WriteAllText("$here/game/export_presets.cfg", $orig) }
if (-not (Test-Path "$win\$NAME.exe") -or -not (Test-Path "$win\$NAME.pck")) { throw "export failed" }
Copy-Item packaging\files\* $win
Copy-Item packaging\windows\start-weak-pc.bat $win
$nsis = (Get-Command makensis -ErrorAction SilentlyContinue).Source
if (-not $nsis) { $nsis = "${env:ProgramFiles(x86)}\NSIS\makensis.exe" }
Push-Location packaging\windows
& $nsis /V2 /DVERSION=$ver /DSRC=..\..\dist\windows /DOUT=..\..\dist\$NAME-$ver-x64-setup.exe installer.nsi
if ($LASTEXITCODE -ne 0) { Pop-Location; throw "NSIS failed" }
Pop-Location
$port = "dist\$NAME-$ver-x64-portable"
if (Test-Path $port) { Remove-Item -Recurse -Force $port }
Move-Item $win $port
"Settings and progress are kept in the folder $NAME-Data next to the program while this file is here." | Out-File -Encoding ascii "$port\portable.txt"
Compress-Archive -Force $port "$port.zip"
Remove-Item -Recurse -Force $port
Get-ChildItem dist
