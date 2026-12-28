#!/bin/sh
# the panel: paint the gold, draw the glass, render the board (about 15 minutes on two cores), put it together
# needs: pip install bpy opencv-python-headless cairocffi shapely mapbox_earcut pillow
set -e
cd "$(dirname "$0")"
python3 -c "import cv2;i=cv2.imread('../../res/design/choir.png');cv2.imwrite('env.png',cv2.GaussianBlur(cv2.resize(i,(1024,512),interpolation=cv2.INTER_AREA),(0,0),9))"
python3 paint.py; python3 rose.py .7; [ -f board.png ] || python3 board.py board.png 2 56
python3 comp.py panel.png
# the moving light (preview): sh make.sh light
if [ "$1" = light ]; then
  python3 who.py; for v in 0 1; do python3 rose.py $v; cp g_lit.png g_l$v.png; CROP=634,596,866,828 python3 board.py r$v.png 2 56; python3 comp.py P$v.png $v; done; python3 rose.py .7
  python3 light.py v0.mp4 0; python3 light.py v1.mp4 1
fi
