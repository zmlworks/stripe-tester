#!/bin/sh
# Rough CPU use under Wine + Xvfb (4K).  Not the real thing: Wine paces differently and draws through X11.
#   tools/cpu.sh "Key=Val ..."   prints CPU seconds per wall second for the exe process and for Xvfb
set -eu
cd "$(dirname "$0")/.."
WINE=${WINE:-/home/box/tools/wine-11.22-amd64-wow64/bin/wine}
export WINEPREFIX=${WINEPREFIX:-$HOME/.wine-st} WINEDEBUG=-all
mkdir -p build/run
cp build/StripeTester.exe build/run/
{ echo "[Stripe]"; for kv in $1; do echo "$kv"; done; } > build/run/StripeTester.ini
cd build/run
timeout 120 xvfb-run -a -s "-screen 0 3840x2160x24" sh -c "
  $WINE StripeTester.exe &
  sleep 6
  exe=\$(pgrep -f 'StripeTester\.exe$' | tail -1)
  xv=\$(pgrep -n Xvfb)
  ticks() { awk '{print \$14+\$15}' /proc/\$1/stat; }
  e0=\$(ticks \$exe); x0=\$(ticks \$xv); sleep 10; e1=\$(ticks \$exe); x1=\$(ticks \$xv)
  echo \"exe pid \$exe: \$(( (e1-e0) )) ticks in 10 s = \$(( (e1-e0) )) % of one core;  Xvfb: \$(( (x1-x0) )) %\"
  ${WINE%wine}wineserver -k; true"
