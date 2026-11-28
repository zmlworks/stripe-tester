#!/bin/sh
# Full screen shows no settings; every way back works.  Under Wine + Xvfb + xfwm4 with xdotool
# (a window manager is needed: without one Wine leaves hidden windows on the screen).
set -eu
cd "$(dirname "$0")/.."
ROOT=$(pwd)
WINE=${WINE:-/home/box/tools/wine-11.22-amd64-wow64/bin/wine}
export WINEPREFIX=${WINEPREFIX:-$HOME/.wine-st} WINEDEBUG=-all
mkdir -p shots build/run
cp build/StripeTester.exe build/run/
printf '[Stripe]\nSpeed=1\n%s\n' "${EXTRA:-}" > build/run/StripeTester.ini
cd build/run
timeout 150 xvfb-run -a -s "-screen 0 1280x800x24" sh -c "
  grab() { ffmpeg -loglevel error -y -f x11grab -video_size 1280x800 -i \$DISPLAY -frames:v 1 -update 1 $ROOT/shots/\$1.png; }
  xfwm4 --compositor=off --sm-client-disable >/dev/null 2>&1 &
  sleep 2
  $WINE StripeTester.exe &
  sleep 5; grab fs-0-windowed
  xdotool mousemove 900 500 click 1; sleep 0.5
  xdotool key F11; sleep 1; xdotool mousemove 905 505; sleep 1; grab fs-1-f11
  xdotool key Escape; sleep 1.5; grab fs-2-esc
  xdotool key F11; sleep 1; xdotool mousemove 900 500; sleep 1; grab fs-3-again
  xdotool click --repeat 2 --delay 80 1; sleep 1.5; grab fs-4-dblclick
  xdotool key F11; sleep 1; xdotool mousemove 905 505; sleep 1
  xdotool key s; sleep 1.5; grab fs-5-s
  xdotool key F11; sleep 1; xdotool mousemove 900 500; sleep 1
  xdotool click 3; sleep 1.5; grab fs-6-rclick
  ${WINE%wine}wineserver -k; true"
cd ../..
for n in fs-1-f11 fs-3-again; do python3 tools/purecheck.py $n 5 5 ${BOX:-}; done
for n in fs-0-windowed fs-2-esc fs-4-dblclick fs-5-s fs-6-rclick; do python3 tools/purecheck.py $n 5 5 && echo "  (unexpected: settings should be visible)" || true; done
