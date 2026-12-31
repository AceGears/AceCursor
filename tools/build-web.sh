#!/bin/bash
# Builds the browser demo engine: tools/build-web.sh out.wasm   (needs: pip install ziglang)
set -e; cd "$(dirname "$0")/.."; O=$(mktemp -d); mkdir $O/inc
# The rasteriser uses longjmp only to retry with a bigger pool. Give it a big pool instead.
printf '#pragma once\ntypedef int jmp_buf[1];\n#define setjmp(b) (0)\n#define longjmp(b, v) __builtin_trap()\n' > $O/inc/setjmp.h
F="-target wasm32-wasi -O2 -DNDEBUG -DPLUTOVG_BUILD_STATIC -DPLUTOVG_BUILD -DPVG_FT_MINIMUM_POOL_SIZE=1048576 -I$O/inc -Ithird_party/plutovg/include -fno-exceptions -msimd128 -D_WASI_EMULATED_MMAN"
for f in third_party/plutovg/source/*.c; do python3 -m ziglang cc $F -w -c $f -o $O/$(basename $f).o; done
# The drawn characters are WebP frames, so the decoder and the frame pack come along.
for f in third_party/libwebp/src/{dec,dsp,utils}/*.c; do python3 -m ziglang cc $F -Ithird_party/libwebp -w -c $f -o $O/webp_$(basename $(dirname $f))_$(basename $f).o; done
cmake -DIN=assets/characters/anime-tabby.acsp -DNAME=sprite_anime_tabby -DOUT=$O/sprites.cpp -P tools/embed-file.cmake
python3 -m ziglang c++ $F -std=c++20 -mexec-model=reactor -s -Wl,-z,stack-size=4194304 -Ithird_party/libwebp/src src/core/{gfx,species,rig,behavior,effects,sprite}.cpp $O/sprites.cpp src/web/demo.cpp $O/*.o -lwasi-emulated-mman -o "$1"
