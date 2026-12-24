#!/bin/sh
# import.sh EDITOR – converts pictures, sounds and models of the project once (game/.godot). Needs no display.
set -e
cd "$(dirname "$0")/../.."
"$1" --headless --path game --import > build/import.log 2>&1 || true      # the first run also reports missing scripts classes
"$1" --headless --path game --import > build/import.log 2>&1
