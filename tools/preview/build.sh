#!/usr/bin/env bash
# Renders every screen to PNG on a PC, without the board.
#   LVGL=/path/to/libraries/lvgl ./build.sh [output-dir]
set -euo pipefail
cd "$(dirname "$0")"
: "${LVGL:?set LVGL to your lvgl 8.3 library folder}"
app=../../PublicTransportBoard
out=${1:-out}
mkdir -p "$out/obj"
flags=(-O1 -g $(cat $app/build_opt.h) -Ishim -I"$LVGL" -I"$LVGL/src" -I$app ${EXTRA:-})
if [ ! -f "$out/obj/liblvgl.a" ]; then
  find "$LVGL/src" -name '*.c' -print0 | (cd "$out/obj" && xargs -0 -P"$(nproc)" -I{} sh -c \
    'gcc "$@" -c "{}" -o "$(echo "{}" | tr / _).o"' _ -O1 -g $(cat "$OLDPWD/$app/build_opt.h") ${EXTRA:-} -I"$LVGL")
  ar rcs "$out/obj/liblvgl.a" "$out"/obj/*.o
fi
gcc "${flags[@]}" -c $app/UiAssets.c -o "$out/obj/assets.obj"
g++ -std=c++17 -Wall -Wextra "${flags[@]}" -o "$out/preview" preview.cpp \
  $app/Ui*.cpp $app/AppState.cpp "$out/obj/assets.obj" "$out/obj/liblvgl.a" -lm
"$out/preview" "$out"
magick mogrify -format png "$out"/*.ppm && rm "$out"/*.ppm
