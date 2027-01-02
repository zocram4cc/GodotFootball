#!/bin/bash
# shot.sh NAME: a lossless picture of the hidden PES, and a small one to look at
H=$PES_REAL_WORK; W=$(grep -oE "gamescope-[0-9]+" $H/env | head -1); f=$H/shots/$1.png; rm -f $f; GAMESCOPE_WAYLAND_DISPLAY=$W timeout 10 gamescopectl screenshot $f >/dev/null 2>&1
for i in $(seq 60); do [ "$(tail -c 8 $f 2>/dev/null | xxd -p)" = 49454e44ae426082 ] && break; sleep 0.1; done
/usr/bin/magick $f -resize 960x $H/shots/$1.jpg; /usr/bin/magick identify -format "$1 %wx%h\n" $f
