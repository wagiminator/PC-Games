#!/bin/bash
# apk.sh WORK SDLJAVA KEYSTORE: Java part, packing, signing. WORK/o/libmain.so was built with Makefile.arm64 before,
# SDLJAVA is android-project/app/src/main/java of SDL 3.2.28. Password of the keystore in KSPASS.
# Needs javac, asm (libasm-java), dalvik-exchange, aapt, zipalign, apksigner and the platform of API 23 (libandroid-23-java).
set -e
HERE=$(cd "$(dirname "$0")" && pwd); P=$HERE/..; S=$HERE/../../..; W=$1; SDLJ=$2; KS=$(realpath -m "$3"); J=${ANDROID_JAR:-/usr/lib/android-sdk/platforms/android-23/android.jar}; N=TudoBem-1.0.0-android
unset JAVA_TOOL_OPTIONS _JAVA_OPTIONS; cd "$W"; ASM=/usr/share/java/asm.jar
# Java: SDL's activity, the small own classes; the platform gets the newer signatures SDL uses
rm -rf java stubs pt cls stage; mkdir -p java stubs pt cls stage/lib/arm64-v8a stage/assets
cp -r "$SDLJ/org" java/; rm -f java/org/libsdl/app/HIDDevice*.java; cp -r "$P/java/"* java/
javac -nowarn -source 8 -target 8 -bootclasspath $J -d stubs $(find "$HERE/stubs" -name '*.java') 2>/dev/null; rm stubs/android/view/WindowInsets.class
javac -cp $ASM -d pt "$HERE/Patch.java"; java -cp pt:$ASM Patch $J plat.jar stubs
javac -nowarn -source 8 -target 8 -bootclasspath plat.jar -d cls $(find java -name '*.java') 2>javac.log || { cat javac.log; exit 1; }
dalvik-exchange --dex --min-sdk-version=26 --output=stage/classes.dex cls
# package
cp o/libmain.so stage/lib/arm64-v8a/; cp -r "$S/data" stage/assets/data; rm stage/assets/data/icon.png
rm -f u.apk al.apk; aapt package -f -M "$P/AndroidManifest.xml" -S "$P/res" -A stage/assets -I $J -F u.apk -0 arsc -0 ttf
unzip -q -o u.apk AndroidManifest.xml -d stage; python3 -I "$HERE/cfg.py" stage/AndroidManifest.xml; aapt remove u.apk AndroidManifest.xml >/dev/null
(cd stage; aapt add ../u.apk AndroidManifest.xml classes.dex lib/arm64-v8a/libmain.so >/dev/null)
python3 -I "$HERE/align.py" u.apk al.apk; zipalign -c 4 al.apk
[ -f "$KS" ] || keytool -genkeypair -keystore "$KS" -storetype PKCS12 -storepass "$KSPASS" -alias tudobem -keyalg RSA -keysize 4096 -validity 18250 -dname "CN=Tudo bem, O=wagiminator" 2>/dev/null
mkdir -p dist; apksigner sign --ks "$KS" --ks-pass env:KSPASS --ks-key-alias tudobem --out dist/$N.apk al.apk
rm -f dist/*.idsig; apksigner verify -v dist/$N.apk | grep -v WARN; aapt dump badging dist/$N.apk | head -20; ls -la dist
