#!/bin/sh
# the panel: paint the gold, draw the glass, render the board (about 15 minutes on two cores), put it together
# needs: pip install bpy opencv-python-headless cairocffi shapely mapbox_earcut pillow
set -e
cd "$(dirname "$0")"
python3 -c "import cv2;i=cv2.imread('../../res/design/choir.png');cv2.imwrite('env.png',cv2.GaussianBlur(cv2.resize(i,(1024,512),interpolation=cv2.INTER_AREA),(0,0),9))"
python3 paint.py; python3 rose.py .7; [ -f board.png ] || python3 board.py board.png 2 56
python3 comp.py panel.png; python3 comp.py hell.png hell
