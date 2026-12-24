#!/bin/sh
# export.sh linux|windows|pack FOLDER – exports the game into FOLDER (run from anywhere; used by linux.sh and macos.sh)
set -e
W="$1"; OUT="$2"
cd "$(dirname "$0")/../.."
. packaging/name.sh
mkdir -p build "$OUT"; OUT=$(cd "$OUT" && pwd)
ED=$(sh packaging/godot/editor.sh)
sh packaging/godot/import.sh "$ED"
cp game/export_presets.cfg build/presets.orig
trap 'cp build/presets.orig game/export_presets.cfg' EXIT
case "$W" in
  linux) unzip -qo packaging/godot/runtime-linux-x86_64.zip -d build; P=Linux; F="$OUT/$NAME"
    sed -i "s|@RUNTIME@|$PWD/build/runtime-linux-x86_64|" game/export_presets.cfg
    "$ED" --headless --path game --export-release $P "$F"; chmod +x "$F" ;;
  windows) unzip -qo packaging/godot/runtime-windows-x86_64.zip -d build
    sed -i "s|@RUNTIME@|$PWD/build/runtime-windows-x86_64.exe|; s|@ICON@|$PWD/packaging/windows/$SLUG.ico|" game/export_presets.cfg
    "$ED" --headless --path game --export-release Windows "$OUT/$NAME.exe" ;;
  pack) "$ED" --headless --path game --export-pack Linux "$OUT/$NAME.pck" ;;
esac
[ -s "$OUT/$NAME.pck" ] || { echo "export failed"; exit 1; }
cp packaging/files/* "$OUT/"
