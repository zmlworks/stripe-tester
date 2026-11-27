#!/bin/sh
# All Wine screenshots and their checks.  Widths 25/15 (period 40) and 5 px/s keep a 3 s move under half a period.
set -eu
cd "$(dirname "$0")/.."
SZ=1280x720
BASE="FullScreen=1 WidthA=25 WidthB=15 Speed=5"
for a in 0 45 90 135; do
  case $a in 0) i=0;; 45) i=1;; 90) i=2;; 135) i=3;; esac
  for dm in 0 1; do
    tools/shots.sh bw$a-d$dm $SZ "$BASE Angle=$i Direction=$dm" 3
    python3 tools/verify.py bw$a-d$dm $a $((1 - 2*dm)) 25 15
  done
done
# two colours (orange / navy)
tools/shots.sh two45 $SZ "$BASE Mode=1 ColorA=41215 ColorB=9185280 Angle=1" 3
python3 tools/verify.py two45 45 1 25 15 255,160,0 0,40,140
tools/shots.sh two-w $SZ "FullScreen=1 Mode=1 ColorA=41215 ColorB=9185280 WidthA=60 WidthB=12 Speed=5 Angle=2" 3
python3 tools/verify.py two-w 90 1 60 12 255,160,0 0,40,140
