#!/bin/sh
# Adds "Break Turn" to the games menu of this user. Remove: rm ~/.local/share/applications/break-turn.desktop
D="$(dirname "$(readlink -f "$0")")"; A="${XDG_DATA_HOME:-$HOME/.local/share}/applications"; mkdir -p "$A"
cat > "$A/break-turn.desktop" <<X
[Desktop Entry]
Type=Application
Name=Break Turn
Comment=World War II dogfights
Comment[de]=Luftkämpfe des Zweiten Weltkriegs
Exec="$D/BreakTurn"
Icon=$D/icon.png
Categories=Game;ActionGame;
Terminal=false
X
echo "OK: $A/break-turn.desktop"
