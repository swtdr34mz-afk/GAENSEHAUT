#!/bin/sh
# job.sh OUTDIR board | lit | k N: the panel's renders in shares. board = dark, every knob at zero; lit = the rose window and the two lamps alight; k N = eight of the 64 places of the knobs (0..7)
cd "$(dirname "$0")"; O="$1"; mkdir -p "$O"; shift
python3 -c "import cv2;i=cv2.imread('../../res/design/choir2.png');cv2.imwrite('env.png',cv2.GaussianBlur(cv2.resize(i,(1024,512),interpolation=cv2.INTER_AREA),(0,0),9))"
python3 paint.py; python3 rose.py $([ "$1" = lit ] && echo 1 || echo 0)
MODE="$*" python3 board.py "$O" 2 ${SPP:-64}
