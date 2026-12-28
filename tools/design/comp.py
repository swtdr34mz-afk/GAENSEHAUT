"""puts the panel together: the choir, the fog, the board, the light in rays, windows, words and displays. comp.py OUT.png [heaven|hell]"""
import cv2,numpy as np,math,json,sys
from PIL import Image,ImageDraw,ImageFont
from place import *
from rose import level
K=2;OUT=sys.argv[1];MODE=sys.argv[2] if len(sys.argv)>2 else 'heaven';RISE=float(sys.argv[3]) if len(sys.argv)>3 else .7
r=np.random.default_rng(7);f32=np.float32
def fbm(w,h,s,o=6,stretch=1.):
    a=np.zeros((h,w),f32);t=0
    for i in range(o):
        q=max(2,int(w/s*2**i));p=max(2,int(h/s*2**i*stretch));a+=cv2.resize(r.random((p+1,q+1)).astype(f32),(w,h),interpolation=cv2.INTER_CUBIC)*.55**i;t+=.55**i
    return a/t
pic=cv2.imread('../../res/design/choir.png').astype(f32)/255;sh=int(round(W/pic.shape[1]*pic.shape[0]*K));pic=cv2.resize(pic,(W*K,sh),interpolation=cv2.INTER_CUBIC);b=cv2.GaussianBlur(pic,(0,0),1.6);pic=np.clip(pic+.45*(pic-b),0,1)
pic=pic+(r.normal(size=pic.shape[:2])[...,None]*.008).astype(f32)
can=np.zeros((H*K,W*K,3),f32);can[:min(sh,H*K)]=pic[:H*K];yy,xx=np.mgrid[0:H*K,0:W*K].astype(f32)/K;lum=can@np.array([.11,.59,.30],f32)
bd=cv2.imread('board.png',cv2.IMREAD_UNCHANGED).astype(f32)/65535;al=np.zeros((H*K,W*K),f32);al[Y0*K:]=bd[...,3];B=np.zeros_like(can);B[Y0*K:]=np.where(bd[...,3:]>0,bd[...,:3]/np.maximum(bd[...,3:],1e-4),0)
HELL=MODE=='hell'
def fire(x,p=1.25,t=(0,.18,.46,.74,1.)):
    l=np.clip(x@np.array([.11,.59,.30],f32),0,1)**p;Q=np.array([(.012,.006,.018),(.030,.018,.17),(.035,.10,.66),(.10,.42,.98),(.50,.84,1.)],f32);return np.stack([np.interp(l,t,Q[:,i]) for i in range(3)],-1).astype(f32)
if HELL:
    can=.16*can*np.array([.35,.55,.95],f32)+.84*fire(can,1.45)
    q=B[...,0]>B[...,2]*1.05;ro=(np.hypot(xx-ROSE[0],yy-ROSE[1])<RG+2);q=(q&ro)[...,None];B=np.where(q,np.stack([B[...,2]*.4,B[...,1]*.22,np.maximum(B[...,0],B[...,2])],-1),B);k=np.where(ro,.30,.40)[...,None];B=(1-k)*B*np.array([.50,.66,.94],f32)+k*fire(B,1.0)*.92
# scene
sun=np.exp(-(((xx-750)/520)**2+((yy-40)/420)**2));dark=np.clip((yy-430)/190,0,1)
if MODE=='heaven': can*=(1-.42*dark)[...,None]*np.array([.97,1.,1.02],f32);can+=(sun*.05)[...,None]*np.array([.35,.75,1.],f32)
fog=fbm(W*K,H*K,900,6,1.0);fog=np.clip((fog-.36)/.34,0,1);band=np.exp(-((yy-(604-34*np.exp(-((xx-750)/190)**2)))/46)**2);fa=np.clip(fog*band*.95,0,.86)
col=np.array([.42,.66,.90],f32)*.62 if not HELL else np.array([.03,.075,.36],f32)*.9
can=can*(1-fa[...,None])+col*fa[...,None]*(.75+.5*fog[...,None])
# shadow of the board on the scene, then the board
s=cv2.GaussianBlur(al,(0,0),16);s=np.roll(s,-6*K,0);can*=(1-.55*np.clip(s,0,1)*(1-al))[...,None]
can=can*(1-al[...,None])+B*al[...,None]
# a thin veil of fog runs over the edge of the book
f2=np.clip((fbm(W*K,H*K,700,6)-.47)/.33,0,1)*np.exp(-((yy-(607-30*np.exp(-((xx-750)/175)**2)))/13)**2)*.42*(1-np.exp(-((xx-750)/120)**2)*.8);can=can*(1-f2[...,None])+col*1.12*f2[...,None]
glow=np.zeros_like(can)
CORE=[.36,.74,1.] if not HELL else [.16,.50,1.]
def light(mask,c,a=1.,soft=((1.6,.9),(5,.55),(13,.34))):
    """light lies in the thing and runs out softly around it"""
    global can,glow
    c=np.array(c[::-1],f32);core=np.array(CORE,f32);c=c*np.array([.4,.42,1.],f32) if HELL else c;can=can*(1-.92*mask[...,None]*a)+mask[...,None]*core*.92*a
    for s_,g in soft: glow+=cv2.GaussianBlur(mask,(0,0),s_*K)[...,None]*c*g*a
A=(1.,.46,.10)
# rays of the knobs
im=Image.new('L',(W*K*2,H*K*2),0);d=ImageDraw.Draw(im);Z=K*2
for x,(n,v) in zip(KX,KNOBS):
    for i in range(31):
        if i/30<=v+1e-6:
            t=math.radians(135+270*i/30);r0,r1=KR+7,KR+(15 if i%5==0 else 12);d.line([((x+q*math.cos(t))*Z,(KY+q*math.sin(t))*Z) for q in(r0,r1)],fill=255,width=int(1.9*Z))
light(cv2.resize(np.array(im),(W*K,H*K),interpolation=cv2.INTER_AREA).astype(f32)/255,A,.80,((1.5,.42),(4,.26),(11,.16)))
# light out of the rose
g=np.zeros((H*K,W*K),f32);x0,y0=(ROSE[0]-RG)*K,(ROSE[1]-RG)*K;N=2*RG*K;L=cv2.resize(cv2.imread('g_lit.png',cv2.IMREAD_UNCHANGED).astype(f32)/65535,(N,N),interpolation=cv2.INTER_AREA);C_=cv2.resize(cv2.imread('g_col.png').astype(f32)/255,(N,N),interpolation=cv2.INTER_AREA)
if HELL: C_=np.stack([C_[...,2]*.03,np.maximum(C_[...,2],C_[...,0])*.18,np.maximum(C_[...,2],C_[...,0])],-1)
G=np.zeros_like(can);G[y0:y0+N,x0:x0+N]=C_*L[...,None]
for s_,q in((2,.30),(7,.30),(20,.34),(52,.40)): glow+=cv2.GaussianBlur(G,(0,0),s_*K)*q
# words that are on
F=lambda n,s:ImageFont.truetype(f'fonts/{n}.ttf',int(round(s*Z)))
def words(items,font='yeseva-one'):
    im=Image.new('L',(W*Z,H*Z),0);d=ImageDraw.Draw(im)
    for s_,x,y,size,track,anc in items:
        f=F(font,size);ws=[f.getlength(q)+track*Z for q in s_];t=sum(ws)-track*Z;px=x*Z-(t/2 if anc=='m' else 0)
        for q,v in zip(s_,ws): d.text((px,y*Z),q,font=f,fill=255,anchor='ls');px+=v
    return cv2.resize(np.array(im),(W*K,H*K),interpolation=cv2.INTER_AREA).astype(f32)/255
WD=json.load(open('words.json'));light(words([(s_,a,y,15.5,1.2,'l') for s_,a,b_,y,k in WD if k=='on']),(1.,.44,.09),1.,((1.8,.62),(6,.46),(15,.30)))
off=words([(s_,a,y,15.5,1.2,'l') for s_,a,b_,y,k in WD if k in('','led0')]);can*=(1-.24*off)[...,None]
# displays
xa,xb,y=BOX[2];light(words([('D',(BOX[0][0]+BOX[0][1])/2,HY+6.3,17,1.,'m'),('MINOR',(BOX[1][0]+BOX[1][1])/2,HY+5.8,15.5,1.,'m'),('INIT' if not HELL else 'KIRCHENVERBOT',(xa+xb)/2-22,HY+6.6,18.5,3.,'m')]),(1.,.48,.12),.96,((1.6,.45),(5,.30),(12,.16)))
im=Image.new('L',(W*Z,H*Z),0);d=ImageDraw.Draw(im);tri=lambda x,s:d.polygon([((x-6*s)*Z,y*Z),((x+5*s)*Z,(y-7)*Z),((x+5*s)*Z,(y+7)*Z)],fill=255);tri(xa+24,1);tri(xb-24,-1);d.rounded_rectangle([(xb-104)*Z,(y-10)*Z,(xb-50)*Z,(y+10)*Z],4*Z,outline=200,width=int(1.2*Z));f=F('yeseva-one',12.5);d.text(((xb-77)*Z,(y+4.6)*Z),'SAVE',font=f,fill=255,anchor='ms')
light(cv2.resize(np.array(im),(W*K,H*K),interpolation=cv2.INTER_AREA).astype(f32)/255,(1.,.48,.12),.82,((1.5,.3),(5,.2)))
# soft mirror in the glass of the displays
for a,b_,y in BOX:
    m=np.zeros((H*K,W*K),f32);cv2.rectangle(m,(int((a+5)*K),int((y-11)*K)),(int((b_-5)*K),int((y+11)*K)),1,-1);can+=(m*np.clip(1-(yy-(y-11))/13,0,1)**1.6*.055*(.6+.4*np.cos((xx-a)/(b_-a)*math.pi)))[...,None]*np.array([.8,.9,1.],f32)
if HELL:                                                    # sparks rise in front of the choir
    e=np.zeros((H*K,W*K),f32)
    for i in range(420):
        z=r.random()**2.6;x=r.uniform(0,W);y=r.uniform(0,600)**1.0;a=r.normal(-1.45,.5);l=(1.2+9*z)*r.uniform(.4,1.);n=int(l*3)+2;w_=.45+1.5*z;bend=r.normal()*.10
        if np.hypot(x-750,y-ROSE[1])<RO+30: continue
        P_=[]
        for j in range(n): P_.append((x*K,y*K));x+=math.cos(a)*.4;y+=math.sin(a)*.4;a+=bend*.4
        cv2.polylines(e,[np.int32(np.array(P_)*8)],False,float(r.uniform(.45,1.)),max(1,int(w_*K*.9)),cv2.LINE_AA,3)
    e=cv2.GaussianBlur(e,(0,0),.8)*(1-al);can=can*(1-e[...,None])+e[...,None]*np.array([.22,.62,1.],f32)
    for s_,g_ in((2.2,.8),(7,.8),(20,.7)): glow+=cv2.GaussianBlur(e,(0,0),s_*K)[...,None]*np.array([.01,.17,1.],f32)*g_
# maker's mark, help and coffee
tag=Image.open('../../res/swtdr34mz-tag.png').convert('RGBA');tw=158*K;tag=tag.resize((tw,int(tag.height*tw/tag.width)),Image.LANCZOS);T=np.array(tag).astype(f32)/255;ty=int(HY*K-tag.height/2);tx=54*K;m=T[...,3:];can[ty:ty+tag.height,tx:tx+tw]=can[ty:ty+tag.height,tx:tx+tw]*(1-m)+np.array([.44,.70,.93],f32)*m*(.55+.45*T[...,:3].mean(-1,keepdims=True))
im=Image.new('L',(W*Z,H*Z),0);d=ImageDraw.Draw(im)
for x in(240,276): d.ellipse([(x-12.5)*Z,(HY-12.5)*Z,(x+12.5)*Z,(HY+12.5)*Z],outline=255,width=int(1.7*Z))
d.text((240*Z,(HY+6.2)*Z),'?',font=F('yeseva-one',17),fill=255,anchor='ms');cx,cy=275,HY+.4
d.rounded_rectangle([(cx-6)*Z,(cy-4.6)*Z,(cx+3.6)*Z,(cy+5)*Z],2.4*Z,fill=255);d.arc([(cx+1.2)*Z,(cy-3.4)*Z,(cx+8)*Z,(cy+2.8)*Z],-90,90,fill=255,width=int(1.6*Z))
q=cv2.resize(np.array(im),(W*K,H*K),interpolation=cv2.INTER_AREA).astype(f32)/255;can=can*(1-q[...,None])+np.array([.40,.68,.95],f32)*.86*q[...,None]
if HELL: can*=np.array([.8,.9,1.],f32)
can=can+glow;ed=np.clip(np.minimum.reduce([xx,W-xx,(H-yy)*1.2])/70,0,1);can*=(.62+.38*ed**.7)[...,None]
can=np.where(can>.86,.86+.14*np.tanh((can-.86)/.14),can);cv2.imwrite(OUT,(np.clip(can,0,1)*255+r.random(can.shape)*.8).astype(np.uint8));cv2.imwrite(OUT.replace('.png','_1x.png'),cv2.resize((np.clip(can,0,1)*255).astype(np.uint8),(W,H),interpolation=cv2.INTER_AREA))
