# Wie das APK gebaut wird
Das offizielle Android-NDK war in der Bauumgebung nicht erreichbar, deshalb:

- `mkroot.py` baut aus dem AOSP-Quellcode (Bionic-Header und die Symbollisten `*.map.txt`) einen Sysroot für arm64, API 27. Compiler ist Zig 0.17.1 (Clang 22 mit libc++), Einstellungen in `arm64.cmake`. Beide enthalten feste Pfade, die anzupassen sind.
- SDL 3.2.28 (Optionen in `sdl-options.txt`), Blend2D 58ca946 und asmjit c5e044a werden damit statisch gebaut.
- `make -f Makefile.arm64 S=<sources> O=<Arbeitsordner>/o CXX=… CC=… D=<Ordner mit SDL3 und Blend2D>` macht daraus `libmain.so`.
- `KSPASS=… bash apk.sh <Arbeitsordner> <SDL>/android-project/app/src/main/java <Keystore>` übersetzt den Java-Teil, packt, richtet aus und signiert. Der Java-Teil ist der von SDL 3.2.28, nur `HIDDeviceManager.java` ist ersetzt. `Patch.java` und `stubs` ergänzen die android.jar (API 23) aus Ubuntu um die von SDL benutzten neueren Signaturen.
- `ld.c` ist nur ein Testlader: Er führt `libmain.so` unter QEMU mit einer nachgebildeten Android-Umgebung aus.

Mit einem normalen NDK (r27 oder neuer) fallen `mkroot.py`, `arm64.cmake`, `Patch.java` und `stubs` weg: alle `src/*.cpp`, `src/music/*.cpp` und `src/vorbis.c` mit `-DMA_NO_OPENSL -DMA_NO_ENCODING -DBL_STATIC` als `libmain.so` bauen und gegen `android log EGL GLESv2 dl m` linken.

Dateien in `assets` öffnet Android nur unter ihrem genauen Namen: Pfade mit `..` funktionieren dort nicht. Der Testlader weist sie deshalb ebenfalls ab.
