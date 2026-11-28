#!/bin/sh
# Rough CPU use under Wine + Xvfb (4K).  Not the real thing: Wine paces differently and draws through X11.
#   tools/cpu.sh "Key=Val ..."   prints the exe process and Xvfb CPU as % of one core (ticks are 1/100 s, 10 s window)
set -eu
cd "$(dirname "$0")/.."
WINE=${WINE:-/home/box/tools/wine-11.22-amd64-wow64/bin/wine}
export WINEPREFIX=${WINEPREFIX:-$HOME/.wine-st} WINEDEBUG=-all
mkdir -p build/run
cp ${EXE:-build/StripeTester.exe} build/run/StripeTester.exe
arg=
{ echo "[Stripe]"; for kv in $1; do case $kv in FullScreen=1) arg=/full; [ -n "${KEEPFULL:-}" ] && echo "$kv";; Windowed=1) arg=/window;; *) echo "$kv";; esac; done; } > build/run/StripeTester.ini
cd build/run
timeout 120 xvfb-run -a -s "-screen 0 3840x2160x24" sh -c "
  xfwm4 --compositor=off --sm-client-disable >/dev/null 2>&1 &
  sleep 2
  $WINE StripeTester.exe $arg &
  sleep 6
  exe=\$(pgrep -f 'StripeTester\.exe( /[a-z]+)?$' | tail -1)
  xv=\$(pgrep -n Xvfb)
  ticks() { awk '{print \$14+\$15}' /proc/\$1/stat; }
  e0=\$(ticks \$exe); x0=\$(ticks \$xv); sleep 10; e1=\$(ticks \$exe); x1=\$(ticks \$xv)
  echo \"exe: \$(( (e1-e0) / 10 )) % of one core;  Xvfb: \$(( (x1-x0) / 10 )) %\"
  ${WINE%wine}wineserver -k; true"
