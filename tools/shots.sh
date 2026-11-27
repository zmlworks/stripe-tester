#!/bin/sh
# Run build/StripeTester.exe under Wine + Xvfb with a prepared ini and grab a screenshot,
# then another one 3 seconds later (NAME-later.png) for the motion check.
#   tools/shots.sh NAME WxH "Key=Val Key=Val ..." [seconds]
# The Wine prefix needs a CJK font for "Yu Gothic UI", e.g.
#   wine reg add 'HKCU\Software\Wine\Fonts\Replacements' /v "Yu Gothic UI" /d "Noto Sans CJK JP" /f
set -eu
cd "$(dirname "$0")/.."
ROOT=$(pwd)
WINE=${WINE:-/home/box/tools/wine-11.22-amd64-wow64/bin/wine}
export WINEPREFIX=${WINEPREFIX:-$HOME/.wine-st} WINEDEBUG=-all
name=$1 size=$2 opts=$3 secs=${4:-3}
mkdir -p shots build/run
cp build/StripeTester.exe build/run/
{ echo "[Stripe]"; for kv in $opts; do echo "$kv"; done; } > build/run/StripeTester.ini
cd build/run
timeout 90 xvfb-run -a -s "-screen 0 ${size}x24" sh -c "
  $WINE StripeTester.exe &
  sleep $secs
  ffmpeg -loglevel error -y -f x11grab -video_size $size -i \$DISPLAY -frames:v 1 -update 1 $ROOT/shots/$name.png
  sleep 3
  ffmpeg -loglevel error -y -f x11grab -video_size $size -i \$DISPLAY -frames:v 1 -update 1 $ROOT/shots/$name-later.png
  ${WINE%wine}wineserver -k; true"
