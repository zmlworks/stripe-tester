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
# anti-alias: white priority keeps white at 255; symmetric ramps; edge fade
B="FullScreen=1 Speed=1"
tools/shots.sh aa-prio $SZ "$B WidthA=1 WidthB=5 AntiAlias=1 WhitePriority=1 EdgeTenths=10 Angle=0" 3
python3 tools/verify_aa.py aa aa-prio 0 1 5 10 1
tools/shots.sh aa-prio-w4 $SZ "$B WidthA=4 WidthB=3 AntiAlias=1 WhitePriority=1 EdgeTenths=6 Angle=0" 3
python3 tools/verify_aa.py aa aa-prio-w4 0 4 3 6 1
tools/shots.sh aa-sym $SZ "$B WidthA=3 WidthB=4 AntiAlias=1 WhitePriority=0 EdgeTenths=10 Angle=1" 3
python3 tools/verify_aa.py aa aa-sym 45 3 4 10 0
tools/shots.sh aa-sym90 $SZ "$B WidthA=6 WidthB=6 AntiAlias=1 EdgeTenths=3 Angle=2" 3
python3 tools/verify_aa.py aa aa-sym90 90 6 6 3 0
tools/shots.sh aa-sym135 $SZ "$B WidthA=2 WidthB=7 AntiAlias=1 EdgeTenths=10 Angle=3" 3
python3 tools/verify_aa.py aa aa-sym135 135 2 7 10 0
tools/shots.sh fade $SZ "$B WidthA=5 WidthB=5 EdgeFade=1 EdgeFadeWidth=64" 3
python3 tools/verify_aa.py fade fade 5 5 64
tools/shots.sh fade-w $SZ "$B WidthA=8 WidthB=2 EdgeFade=1 EdgeFadeWidth=100" 3
python3 tools/verify_aa.py fade fade-w 8 2 100
# two colours ignore both options
tools/shots.sh two-aa $SZ "FullScreen=1 Speed=5 WidthA=25 WidthB=15 Mode=1 ColorA=41215 ColorB=9185280 Angle=1 AntiAlias=1 EdgeFade=1" 3
python3 tools/verify.py two-aa 45 1 25 15 255,160,0 0,40,140
