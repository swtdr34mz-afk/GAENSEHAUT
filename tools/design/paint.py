"""the gold tooling of the book cover, painted flat: gold.png (foil), emb.png (pressed relief), glass.png (the rose)"""
import cairocffi as C,numpy as np,math,random,cv2
from PIL import Image,ImageDraw,ImageFont
from place import *
S=4;w,h=W*S,(H-Y0)*S
sf=C.ImageSurface(C.FORMAT_A8,w,h);c=C.Context(sf);c.scale(S,S);c.translate(0,-Y0);c.set_source_rgba(1,1,1,1)
def leaf(x,y,a,l,f=.42):
    """a pointed leaf with a slit"""
    ca,sa=math.cos(a),math.sin(a);P=lambda u,v:(x+ca*u-sa*v,y+sa*u+ca*v);c.move_to(*P(0,0));c.curve_to(*P(l*.25,-l*f),*P(l*.7,-l*f*.8),*P(l,0));c.curve_to(*P(l*.7,l*f*.35),*P(l*.3,l*f*.4),*P(0,0));c.fill()
def vine(x,y,a,L,k0,k1,w0,w1=.5,leaves=(),depth=0,ball=True):
    """a scroll: the bend grows along the way"""
    n=int(L*2)+2;X=[];d=L/n
    for i in range(n+1):
        u=i/n;X.append((x,y,a,w0+(w1-w0)*u));a+=(k0+(k1-k0)*u**1.6)*d;x+=math.cos(a)*d;y+=math.sin(a)*d
    l=[(p[0]-math.sin(p[2])*p[3]/2,p[1]+math.cos(p[2])*p[3]/2) for p in X];r=[(p[0]+math.sin(p[2])*p[3]/2,p[1]-math.cos(p[2])*p[3]/2) for p in X]
    c.move_to(*l[0]);[c.line_to(*q) for q in l[1:]+r[::-1]];c.close_path();c.fill()
    if ball: c.arc(X[-1][0],X[-1][1],w0*.95,0,7);c.fill()
    for u,side,ln in leaves: p=X[int(u*n)];leaf(p[0],p[1],p[2]+side*.75,ln)
    return X
def line(x0,y0,x1,y1,t=.9): c.set_line_width(t);c.move_to(x0,y0);c.line_to(x1,y1);c.stroke()
def dia(x,y,r): c.move_to(x-r,y);c.line_to(x,y-r);c.line_to(x+r,y);c.line_to(x,y+r);c.close_path();c.fill()
# frieze like the hem of the robes
a,b=FR;m=(a+b)/2;line(26,a-3,W-26,a-3,1.1);line(26,b+3,W-26,b+3,1.1)
P=36.;n=int((W-60)/P)
for i in range(n):
    x=W/2+(i-(n-1)/2)*P;s=1 if i%2 else -1
    c.set_line_width(1.5);c.move_to(x-P/2,m);c.curve_to(x-P/4,m+s*13,x+P/4,m+s*13,x+P/2,m);c.stroke()
    vine(x-P*.30,m+s*7.2,-s*.95,27,-s*.02,-s*.42 if 1 else 0,1.7,.6,[(.30,s,7.5),(.55,s,6)])
    leaf(x+P*.12,m+s*9.6,s*.9,8);leaf(x-P*.02,m+s*10,s*2.1,6.5)
    c.arc(x+P/2,m,1.7,0,7);c.fill()
# double frame at the sides
for x in(26,W-26): line(x,626,x,b+3,1.1)
for x in(31,W-31): line(x,632,x,a-9,.6)
line(31,a-9,W-31,a-9,.6)
# corners above the frieze and beside the rose
for sx in(1,-1):
    X=lambda x:W/2+sx*(x-W/2);ang=lambda t:t if sx>0 else math.pi-t
    for (x,y,t,L,k0,k1,w0,lv) in ((603,862,-1.25,84,-.004*1,.115,2.4,[(.2,-1,13),(.38,1,11),(.55,-1,10)]),(604,861,.30,58,.004,-.15,2.0,[(.3,1,10),(.5,-1,8)]),(602,863,2.75,56,.006,.15,2.0,[(.3,-1,10),(.5,1,8)])):
        vine(X(x),y,ang(t),L,sx*k0,sx*k1,w0,.7,[(u,sx*s,l) for u,s,l in lv])
    dia(X(603),863,4)
# sunburst round the rose
for i in range(96):
    t=i/96*2*math.pi
    if abs(t-math.pi/2)<.245: continue
    r0=RO+8;r1=r0+(13 if i%4==0 else 8 if i%2==0 else 5);x,y=ROSE
    c.set_line_width(1.5 if i%4==0 else 1.);c.move_to(x+r0*math.cos(t),y+r0*math.sin(t));c.line_to(x+r1*math.cos(t),y+r1*math.sin(t));c.stroke()
# halo of every knob
for x in KX:
    for i in range(31):
        t=math.radians(135+270*i/30);r0,r1=KR+7,KR+(15 if i%5==0 else 12);c.set_line_width(1.7);c.move_to(x+r0*math.cos(t),KY+r0*math.sin(t));c.line_to(x+r1*math.cos(t),KY+r1*math.sin(t));c.stroke()
orn=np.ndarray((h,sf.get_stride()),np.uint8,sf.get_data())[:,:w].copy()
im=Image.new('L',(w,h),0);d=ImageDraw.Draw(im);F=lambda n,s:ImageFont.truetype(f'fonts/{n}.ttf',int(s*S))
def text(s,x,y,size=15,track=1.2,font='yeseva-one',anchor='m',draw=True):
    f=F(font,size);ws=[f.getlength(q)+track*S for q in s];t=sum(ws)-track*S;px=x*S-(t/2 if anchor=='m' else t if anchor=='r' else 0);x0=px;py=(y-Y0)*S
    if draw:
        for q,v in zip(s,ws): d.text((px,py),q,font=f,fill=255,anchor='ls');px+=v
    return x0/S,(x0+t)/S
WORDS=[]                                                    # text, x0, x1, y, kind
def row(y,x0,x1,items,size=15.5,start=102):
    s,k=items[0];a,b=text(s,x0,y,size,anchor='l');WORDS.append((s,a,b,y,k));x0+=start;items=items[1:]
    ln=[text(s,0,y,size,draw=False) for s,k in items];L=[b-a for a,b in ln];G=[1.7 if k=='head' else 2.4 if i+1<len(items) and items[i+1][1]=='head' else 1. for i,(s,k) in enumerate(items)][:-1];g=(x1-x0-sum(L))/sum(G)
    x=x0
    for i,((s,k),l) in enumerate(zip(items,L)):
        WORDS.append((s,x,x+l,y,k));text(s,x,y,size,anchor='l');x+=l+(G[i]*g if i<len(G) else 0)
for s,x0,x1 in SECT:
    a_,b_=text(s,(x0+x1)/2,SY,14.5,4.);
    for u,v in((x0-34,a_-14),(b_+14,x1+34)): d.line((u*S,(SY-5-Y0)*S,v*S,(SY-5-Y0)*S),fill=230,width=int(1.0*S));q=u if u<a_ else v;d.polygon([((q-3)*S,(SY-5-Y0)*S),(q*S,(SY-8-Y0)*S),((q+3)*S,(SY-5-Y0)*S),(q*S,(SY-2-Y0)*S)],fill=230)
for x,(n_,v) in zip(KX,KNOBS): text(n_,x,LY,15.5)
text('RISE',ROSE[0]+1.5,ROSE[1]+RO+20,14.5,3.2);text('KEY',347,HY+5.5,14.5,anchor='r');text('SCALE',489,HY+5.5,14.5,anchor='r')
row(R1,58,570,[('FOLLOW','head'),('OFF',''),('CHORALE',''),('RITUAL','on'),('CANON','')])
row(R1,930,1442,[('CHORDS','head'),('1','on'),('2',''),('3',''),('LEVEL','head'),('SOFT',''),('MEDIUM','on'),('LOUD','')])
row(R2,58,570,[('RISE','head'),('BY HAND','on'),('AS I PLAY',''),('OCTAVE','head'),('0','on'),('-1','')])
row(R2,930,1442,[('TONES','head'),('LONG','on'),('SHORT',''),('LEGATO','led1'),('MPE','led0')])
nm='Gänsehaut';f=F('elsie-swash-caps',54);d.text((750*S,(918-Y0)*S),nm,font=f,fill=255,anchor='ms')
txt=np.array(im);gold=np.maximum(orn,txt)
cv2.imwrite('gold.png',gold);cv2.imwrite('text.png',txt);import json;json.dump(WORDS,open('words.json','w'))
# relief: raised panel for each section, pressed line round it
em=Image.new('L',(w//2,h//2),0);e=ImageDraw.Draw(em);k=S/2
for x0,x1 in((40,W-40),): pass
E=np.array(em).astype(np.float32)
g=cv2.resize(gold,(w//2,h//2),interpolation=cv2.INTER_AREA).astype(np.float32)/255;E=1-np.clip(cv2.GaussianBlur(g,(0,0),1.6)*1.4,0,1);cv2.imwrite('emb.png',(E*65535).astype(np.uint16))
print(gold.shape,WORDS[:3])
