#!/bin/sh
# CI (and local) build for Linux: dist/<Name>-<ver>-linux-x86_64.tar.gz and dist/<Name>-<ver>-x86_64.flatpak
# Needs curl and unzip (the Godot editor is downloaded); the Flatpak part needs flatpak and flatpak-builder (skipped with NO_FLATPAK=1).
set -e
cd "$(dirname "$0")/../.."
. packaging/name.sh
PKG="$NAME-$VER-linux-x86_64"
rm -rf "dist/$PKG"; mkdir -p "dist/$PKG"
sh packaging/ci/export.sh linux "dist/$PKG"
cp packaging/icons/$SLUG-256.png "dist/$PKG/icon.png"
cp packaging/linux/*.sh "dist/$PKG/"; chmod +x "dist/$PKG/"*.sh
tar -C dist -czf "dist/$PKG.tar.gz" "$PKG"
# the Flatpak takes the same files
rm -rf build/stage; mv "dist/$PKG" build/stage
if [ -z "$NO_FLATPAK" ]; then sh packaging/flatpak/build-flatpak.sh; fi
ls -la dist
