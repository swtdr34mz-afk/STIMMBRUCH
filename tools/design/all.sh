#!/bin/sh
# every picture of the panel; about 40 minutes on two cores. Needs: pip install bpy shapely opencv-python-headless pillow
O=${1:-/tmp/stimmbruch}; mkdir -p "$O"; cd "$(dirname "$0")"; F="python3 front.py $O"
$F 100 64 pro
$F 200 64 pro crop=-6.9,2.9,-1.6,3.7 && mv "$O/pro_crop.png" "$O/name.png"
$F 100 64 body
$F 100 24 line
$F 100 40 tile
$F 100 24 pro glow
$F 100 24 easy glow
$F 100 64 easy
