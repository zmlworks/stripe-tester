#!/bin/sh
# Drive the keyboard shortcuts under Wine + Xvfb with xdotool and check the effects.
set -eu
cd "$(dirname "$0")/.."
ROOT=$(pwd)
WINE=${WINE:-/home/box/tools/wine-11.22-amd64-wow64/bin/wine}
export WINEPREFIX=${WINEPREFIX:-$HOME/.wine-st} WINEDEBUG=-all
mkdir -p shots build/run
cp build/StripeTester.exe build/run/
printf '[Stripe]\nWidthA=25\nWidthB=15\nSpeed=10\n' > build/run/StripeTester.ini
cd build/run
timeout 120 xvfb-run -a -s "-screen 0 1280x800x24" sh -c "
  grab() { ffmpeg -loglevel error -y -f x11grab -video_size 1280x800 -i \$DISPLAY -frames:v 1 -update 1 $ROOT/shots/\$1.png; }
  $WINE StripeTester.exe &
  sleep 5
  xdotool mousemove 800 500 click 1; sleep 0.5
  xdotool key space; sleep 1; grab keys-paused-1; sleep 2; grab keys-paused-2
  xdotool key space
  xdotool key Up Up Up
  xdotool key 3
  sleep 1
  xdotool key F11; sleep 2; grab keys-full
  xdotool key alt+F4; sleep 2
  ${WINE%wine}wineserver -k; true"
cat StripeTester.ini
cd ../..
python3 - <<'PY'
from PIL import Image
import numpy as np
a, b = (np.asarray(Image.open(f"shots/keys-paused-{i}.png")) for i in (1, 2))
print("paused shots identical:", np.array_equal(a, b))
PY
