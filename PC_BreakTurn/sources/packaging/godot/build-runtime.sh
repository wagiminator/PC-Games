#!/bin/bash
# build-runtime.sh linux|windows – builds the slim Godot runtime that is packed in this folder (runtime-*.zip).
# It contains only what this game uses: no physics, navigation, XR, video, network and no import of models at run time.
# About half an hour on two processor cores. Needs git, python3 and scons, and
#   linux:   clang, lld and the -dev packages of x11, xcursor, xinerama, xi, xrandr, gl, asound, pulse, udev, wayland
#   windows: mingw-w64 with POSIX threads (update-alternatives --set x86_64-w64-mingw32-g++ /usr/bin/x86_64-w64-mingw32-g++-posix, same for gcc)
set -e
cd "$(dirname "$0")/../.."
. packaging/name.sh
OUT=$PWD/packaging/godot; mkdir -p build; cd build
[ -d godot-src ] || git clone --depth 1 -b $GODOT https://github.com/godotengine/godot.git godot-src
cd godot-src
M=""; for m in gdscript freetype text_server_fb glslang ogg vorbis webp jpg; do M="$M module_${m}_enabled=yes"; done
A="target=template_release arch=x86_64 optimize=size debug_symbols=no modules_enabled_by_default=no $M deprecated=no disable_physics_2d=yes disable_physics_3d=yes disable_navigation_2d=yes disable_navigation_3d=yes disable_xr=yes disable_advanced_gui=yes accesskit=no openxr=no progress=no -j$(nproc)"
if [ "$1" = linux ]; then
  scons platform=linuxbsd use_llvm=yes linker=lld lto=thin speechd=no use_static_cpp=yes $A
  strip -o runtime-linux-x86_64 bin/godot.linuxbsd.template_release.x86_64.llvm
  rm -f "$OUT/runtime-linux-x86_64.zip"; zip -9 "$OUT/runtime-linux-x86_64.zip" runtime-linux-x86_64
else
  # Wine and Proton stop at the empty pointer in this call, Windows only ignores it
  sed -i 's/8, old_protect, nullptr)/8, old_protect, \&old_protect)/' platform/windows/os_windows.cpp
  scons platform=windows use_mingw=yes lto=none d3d12=no angle=no $A
  x86_64-w64-mingw32-strip -o runtime-windows-x86_64.exe bin/godot.windows.template_release.x86_64.exe
  rm -f "$OUT/runtime-windows-x86_64.zip"; zip -9 "$OUT/runtime-windows-x86_64.zip" runtime-windows-x86_64.exe
fi
