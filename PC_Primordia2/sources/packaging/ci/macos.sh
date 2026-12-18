#!/bin/sh
# CI (and local) build for macOS (Apple silicon): dist/Primordia2-<ver>-macos-arm64.zip with "Primordia 2.app"
# Run from the sources folder. Needs Xcode command line tools and CMake. The app is signed ad hoc only:
# open it the first time with right click -> Open.
set -e
cd "$(dirname "$0")/../.."
VER=$(sed -n 's/^project(primordia2 VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)
# SDL3 and Blend2D are always built from source (a Homebrew copy on the runner would make the app depend on it)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 -DCMAKE_DISABLE_FIND_PACKAGE_SDL3=ON -DCMAKE_DISABLE_FIND_PACKAGE_blend2d=ON
cmake --build build
APP="dist/Primordia 2.app"
rm -rf "$APP"
mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources"
cp build/primordia2 "$APP/Contents/MacOS/"
cp -R data "$APP/Contents/Resources/"
rm -rf build/icon.iconset && mkdir build/icon.iconset
for s in 16 32 128 256 512; do
  sips -z $s $s packaging/icons/primordia-2-1024.png --out build/icon.iconset/icon_${s}x${s}.png >/dev/null
  sips -z $((s*2)) $((s*2)) packaging/icons/primordia-2-1024.png --out build/icon.iconset/icon_${s}x${s}@2x.png >/dev/null
done
iconutil -c icns build/icon.iconset -o "$APP/Contents/Resources/primordia2.icns"
sed "s/@VERSION@/$VER/g" packaging/macos/Info.plist > "$APP/Contents/Info.plist"
codesign --force --deep -s - "$APP"
(cd dist && rm -f "Primordia2-$VER-macos-arm64.zip" && ditto -c -k --keepParent "Primordia 2.app" "Primordia2-$VER-macos-arm64.zip" && rm -rf "Primordia 2.app")
ls -la dist
