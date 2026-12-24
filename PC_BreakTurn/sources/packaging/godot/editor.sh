#!/bin/sh
# Finds the Godot editor 4.6.2 or downloads it into build/, and prints its path. GODOT_BIN=/path/to/godot uses your own.
set -e
cd "$(dirname "$0")/../.."
. packaging/name.sh
if [ -n "$GODOT_BIN" ]; then echo "$GODOT_BIN"; exit 0; fi
mkdir -p build
U="https://github.com/godotengine/godot/releases/download/$GODOT"
get() { curl -fsSL --retry 5 --retry-delay 10 -o "build/$1" "$U/$1" >&2; }
case "$(uname -s)" in
  Darwin) E="build/Godot.app/Contents/MacOS/Godot"
    [ -x "$E" ] || { get "Godot_v${GODOT}_macos.universal.zip"; unzip -qo "build/Godot_v${GODOT}_macos.universal.zip" -d build; } ;;
  *) E="build/Godot_v${GODOT}_linux.x86_64"
    [ -x "$E" ] || { get "Godot_v${GODOT}_linux.x86_64.zip"; unzip -qo "build/Godot_v${GODOT}_linux.x86_64.zip" -d build; chmod +x "$E"; } ;;
esac
echo "$PWD/$E"
