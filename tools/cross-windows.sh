#!/bin/bash
# Cross-compiles AceCursor.exe from Linux or macOS with zig (pip install ziglang).
# usage: tools/cross-windows.sh x86_64|aarch64
set -e
cd "$(dirname "$0")/.."; A=${1:-x86_64}; O=out/obj-$A; mkdir -p $O out/$A build
Z="python3 -m ziglang"; T="-target $A-windows-gnu"; D="-DPLUTOVG_BUILD_STATIC -DPLUTOSVG_BUILD_STATIC -DNDEBUG -O2"
I="-Isrc -Ithird_party/plutovg/include -Ithird_party/plutosvg -Ithird_party/libwebp -Ithird_party/libwebp/src -Ithird_party/json -Ithird_party/stb"
cmake -DOUT=$O/fonts.cpp -DDIR=assets/fonts -P tools/embed.cmake
[ $O/sprites.cpp -nt assets/characters/anime-tabby.acsp ] || cmake -DIN=assets/characters/anime-tabby.acsp -DNAME=sprite_anime_tabby -DOUT=$O/sprites.cpp -P tools/embed-file.cmake
job() { local s=$1 o=$2; shift 2; [ $o -nt $s ] && [ -z "$FORCE" ] && [ "$(find src -name '*.h' -newer $o | head -1)" = "" -o "${s#third_party}" != "$s" ] && return; echo "  $s"; "$@" -c $s -o $o; }
for f in third_party/plutovg/source/*.c third_party/plutosvg/*.c third_party/libwebp/src/{dec,demux,dsp,enc,mux,utils}/*.c third_party/libwebp/sharpyuv/*.c; do o=$O/$(echo $f | tr / _).o; [ -f $o ] || $Z cc $T $D -DPLUTOVG_BUILD -DPLUTOSVG_BUILD $I -w -c $f -o $o & while [ $(jobs -r | wc -l) -ge $(nproc) ]; do wait -n; done; done; wait
for f in src/core/*.cpp src/ui/*.cpp src/win/main.cpp $O/fonts.cpp $O/sprites.cpp; do job $f $O/$(basename $f).o $Z c++ $T $D -std=c++20 -DUNICODE -D_UNICODE $I & while [ $(jobs -r | wc -l) -ge $(nproc) ]; do wait -n; done; done; wait
$Z rc /:auto-includes gnu src/win/app.rc $O/app.res
$Z c++ $T -O2 -s -municode -Wl,--subsystem,windows $O/*.o $O/app.res -o out/$A/AceCursor.exe -luser32 -lgdi32 -lshell32 -lole32 -lcomdlg32 -ladvapi32 -lwinmm -lwtsapi32 -ldwmapi -lpsapi -luuid
ls -la out/$A/AceCursor.exe
