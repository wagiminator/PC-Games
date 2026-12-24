#!/bin/sh
# Adds "Traps & Manners" to the games menu of this user. Remove: rm ~/.local/share/applications/traps-and-manners.desktop
D="$(dirname "$(readlink -f "$0")")"; A="${XDG_DATA_HOME:-$HOME/.local/share}/applications"; mkdir -p "$A"
cat > "$A/traps-and-manners.desktop" <<X
[Desktop Entry]
Type=Application
Name=Traps & Manners
Comment=Two master thieves at one elegant party
Comment[de]=Zwei Meisterdiebe auf einem eleganten Fest
Exec="$D/TrapsAndManners"
Icon=$D/icon.png
Categories=Game;ActionGame;
Terminal=false
X
echo "OK: $A/traps-and-manners.desktop"
