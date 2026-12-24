#!/bin/sh
# CI (and local) build for macOS (Apple silicon): dist/<Name>-<ver>-macos-arm64.zip with the app
# Uses the official Godot runtime for macOS, reduced to Apple silicon. Editor and runtime are downloaded (1.4 GB in all).
# The app is signed ad hoc only: open it the first time with right click -> Open.
set -e
cd "$(dirname "$0")/../.."
. packaging/name.sh
mkdir -p build dist
sh packaging/ci/export.sh pack build/mac
T="Godot_v${GODOT}_export_templates.tpz"
if [ ! -f build/macos.zip ]; then
  curl -fsSL --retry 5 --retry-delay 10 -o "build/$T" "https://github.com/godotengine/godot/releases/download/$GODOT/$T"
  unzip -qjo "build/$T" templates/macos.zip -d build; rm -f "build/$T"
fi
rm -rf build/macos_template.app; unzip -qo build/macos.zip -d build
APP="dist/$TITLE.app"
rm -rf "$APP"; mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources"
lipo build/macos_template.app/Contents/MacOS/godot_macos_release.universal -thin arm64 -output "$APP/Contents/MacOS/$NAME"
chmod +x "$APP/Contents/MacOS/$NAME"
cp build/mac/* "$APP/Contents/Resources/"
rm -rf build/icon.iconset && mkdir build/icon.iconset
for s in 16 32 128 256 512; do
  sips -z $s $s packaging/icons/$SLUG-1024.png --out build/icon.iconset/icon_${s}x${s}.png >/dev/null
  sips -z $((s*2)) $((s*2)) packaging/icons/$SLUG-1024.png --out build/icon.iconset/icon_${s}x${s}@2x.png >/dev/null
done
iconutil -c icns build/icon.iconset -o "$APP/Contents/Resources/icon.icns"
sed "s/@VERSION@/$VER/g" packaging/macos/Info.plist > "$APP/Contents/Info.plist"
codesign --force --deep -s - "$APP"
(cd dist && rm -f "$NAME-$VER-macos-arm64.zip" && ditto -c -k --keepParent "$TITLE.app" "$NAME-$VER-macos-arm64.zip" && rm -rf "$TITLE.app")
ls -la dist
