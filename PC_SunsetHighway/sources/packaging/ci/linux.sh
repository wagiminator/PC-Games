#!/bin/sh
# CI (and local) build for Linux: dist/SunsetHighway-<ver>-linux-x86_64.tar.gz and dist/SunsetHighway-<ver>-x86_64.flatpak
# Run from the sources folder. Needs cmake, ninja, a C++17 compiler and the SDL3 build headers (see the README);
# the Flatpak part needs flatpak and flatpak-builder (skipped with NO_FLATPAK=1).
set -e
cd "$(dirname "$0")/../.."
VER=$(sed -n 's/^project(sunsethighway VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
mkdir -p dist
PKG="SunsetHighway-$VER-linux-x86_64"
rm -rf "dist/$PKG"
mkdir -p "dist/$PKG"
strip -o "dist/$PKG/sunsethighway" build/sunsethighway
cp -r data "dist/$PKG/"
tar -C dist -czf "dist/$PKG.tar.gz" "$PKG"
rm -rf "dist/$PKG"
if [ -z "$NO_FLATPAK" ]; then sh packaging/flatpak/build-flatpak.sh; fi
ls -la dist
