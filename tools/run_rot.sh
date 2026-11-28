#!/bin/sh
# Rotation, random change, FPS label: fits and screens (Wine + Xvfb).
set -eu
cd "$(dirname "$0")/.."
tools/rot_test.sh rot-cw    "FullScreen=1 WidthA=25 WidthB=15 Rotate=1 RotateSpeed=2700 Angle=0" 4 25 15
tools/rot_test.sh rot-ccw   "FullScreen=1 WidthA=7 WidthB=3 Rotate=1 RotateSpeed=1200 RotateClockwise=0 MovePivot=1 Angle=2" 3 7 3
tools/rot_test.sh rot-aa    "FullScreen=1 WidthA=6 WidthB=6 Rotate=1 RotateSpeed=1800 AntiAlias=1 EdgeTenths=10 Angle=1" 3 6 6
tools/rot_test.sh rot-two   "FullScreen=1 WidthA=20 WidthB=10 Rotate=1 RotateSpeed=1800 Mode=1 ColorA=41215 ColorB=9185280 Angle=3" 3 20 10
tools/rot_test.sh rot-auto  "FullScreen=1 RandomChange=1 ChangeSize=500" 8 8 8
tools/rot_test.sh rot-45    "FullScreen=1 WidthA=12 WidthB=12 Rotate=1 RotateSpeed=0 Angle=1" 2 12 12
tools/shots.sh rot-fade 1280x720 "FullScreen=1 WidthA=8 WidthB=8 Rotate=1 RotateSpeed=1800 EdgeFade=1 EdgeFadeWidth=100" 4
tools/shots.sh rot-split 1280x720 "FullScreen=1 WidthA=8 WidthB=8 Rotate=1 RotateSpeed=1800 Split=1 SplitCount=5" 3
tools/shots.sh fps-full 1280x720 "FullScreen=1 WidthA=25 WidthB=15 Speed=50 ShowFps=1" 4
python3 tools/purecheck.py fps-full 25 15 6,6,196,30
tools/shots.sh fps-off 1280x720 "FullScreen=1 WidthA=25 WidthB=15 Speed=50" 4
python3 tools/purecheck.py fps-off 25 15
