"""where everything is. panel 1500 x 1000, y down"""
W,H=1500,1000;Y0=560                      # the board is rendered from Y0 to H
ROSE=(750,712);RG=106;RO=123              # glass, outer ring
KY=764;KR=34
XL=[92,198,304,424,530];XR=[1500-x for x in XL[::-1]]
KNOBS=[('MEN',.80),('WOMEN',.55),('CROWD',.70),('MOUTH',.62),('PRESS',.36),('SWELL',.45),('LIFE',.52),('NAVE',.60),('SIZE',.72),('VOLUME',.76)]
KX=XL+XR
SECT=[('CHOIR',XL[0],XL[2]),('THROAT',XL[3],XL[4]),('BREATH',XR[0],XR[1]),('CHURCH',XR[2],XR[4])]
SY=700;LY=832;HY=644;R1=888;R2=936;FR=(966,990)
BOX=[(361,420,HY),(504,594,HY),(950,1446,HY)]     # key, scale, preset
