#!/bin/sh
# 更新 (R) works without split too: a random direction is re-rolled, and with split the layout changes.
# Wine + Xvfb + xfwm4.  Writes shots/upd-*.png and prints whether the shots differ.
set -eu
cd "$(dirname "$0")/.."
ROOT=$(pwd)
WINE=${WINE:-/home/box/tools/wine-11.22-amd64-wow64/bin/wine}
export WINEPREFIX=${WINEPREFIX:-$HOME/.wine-st} WINEDEBUG=-all
mkdir -p shots build/run
cp build/StripeTester.exe build/run/
run() {   # run NAME "ini lines" ; takes NAME-0, presses R, NAME-1, NAME-2
  printf '[Stripe]\n%s\n' "$2" > build/run/StripeTester.ini
  ( cd build/run && timeout 90 xvfb-run -a -s "-screen 0 1280x720x24" sh -c "
    grab() { ffmpeg -loglevel error -y -f x11grab -draw_mouse 0 -video_size 1280x720 -i \$DISPLAY -frames:v 1 -update 1 $ROOT/shots/\$1.png; }
    xfwm4 --compositor=off --sm-client-disable >/dev/null 2>&1 &
    sleep 2
    $WINE StripeTester.exe /full &
    sleep 4; xdotool key space; sleep 1; grab upd-$1-0
    xdotool key r; sleep 1; grab upd-$1-1
    xdotool key r; sleep 1; grab upd-$1-2
    ${WINE%wine}wineserver -k; true" )
}
run split "Split=1
Count=6"
run dir "Speed=1
Direction=2
Angle=0
WidthA=25
WidthB=15"
python3 - <<'PY'
import numpy as np
from PIL import Image
def im(n): return np.asarray(Image.open(f"shots/upd-{n}.png").convert("L")).astype(int)
for n in ("split", "dir"):
    a, b, c = (im(f"{n}-{i}") for i in range(3))
    print(f"{n}: R changed the picture (random: each press re-rolls, so it may stay the same): {not np.array_equal(a, b)} / {not np.array_equal(b, c)}")
PY
