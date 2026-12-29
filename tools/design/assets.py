"""from the renders (job.sh: board.png rose1.png led1.png kNNl.png kNNr.png) and the three pictures of the choir to the plugin's pictures: assets.py RENDERDIR   -> res/gui, src/Places.h
Everything the owner accepted on 28.12.2026 (docs/light0-2.jpg): the choir, the fog, the book's shadow, the light in rays, windows and words. What moves or is chosen is left out here and drawn by the plugin."""
import cv2,numpy as np,math,json,os,sys,shutil
from PIL import Image,ImageDraw,ImageFont
D=os.path.dirname(os.path.abspath(__file__));os.chdir(D);sys.path.insert(0,D)
from place import *
from rose import windows,level
R=sys.argv[1];OUT='../../res/gui/';K=2;f32=np.float32;SH=640;BY=552;os.makedirs(OUT,exist_ok=True)
rd=lambda n:cv2.imread(f'{R}/{n}.png',cv2.IMREAD_UNCHANGED).astype(f32)/65535
jpg=lambda n,a,q=90:cv2.imwrite(OUT+n+'.jpg',(np.clip(a,0,1)*255+.5).astype(np.uint8),[cv2.IMWRITE_JPEG_QUALITY,q,cv2.IMWRITE_JPEG_OPTIMIZE,1]+([cv2.IMWRITE_JPEG_SAMPLING_FACTOR,cv2.IMWRITE_JPEG_SAMPLING_FACTOR_444] if q>=90 else []))
png=lambda n,a:cv2.imwrite(OUT+n+'.png',(np.clip(a,0,1)*255+.5).astype(np.uint8),[cv2.IMWRITE_PNG_COMPRESSION,9])
yy,xx=np.mgrid[0:H*K,0:W*K].astype(f32)/K
ed=(.62+.38*np.clip(np.minimum.reduce([xx,W-xx,(H-yy)*1.2])/70,0,1)**.7)[...,None]
film=lambda c,e=ed:(lambda q:np.where(q>.86,.86+.14*np.tanh((q-.86)/.14),q))(c*e)
def board(name='board'):
    b=rd(name);a=np.zeros((H*K,W*K),f32);a[Y0*K:]=b[...,3];B=np.zeros((H*K,W*K,3),f32);B[Y0*K:]=np.where(b[...,3:]>0,b[...,:3]/np.maximum(b[...,3:],1e-4),0)
    n=B[868*K:940*K,604*K:896*K];d=np.clip((n.max(-1,keepdims=True)-.20)/.16,0,1);n*=1+.34*d;return a,B      # the name: burnished as in the accepted picture
al,B0=board();col=np.array([.42,.66,.90],f32)*.62
def fogs(r):
    def fbm(w,h,s,o=6):
        a=np.zeros((h,w),f32);t=0
        for i in range(o): q=max(2,int(w/s*2**i));p=max(2,int(h/s*2**i));a+=cv2.resize(r.random((p+1,q+1)).astype(f32),(w,h),interpolation=cv2.INTER_CUBIC)*.55**i;t+=.55**i
        return a/t
    fog=np.clip((fbm(W*K,H*K,900)-.36)/.34,0,1);band=np.exp(-((yy-(604-34*np.exp(-((xx-750)/190)**2)))/46)**2);veil=np.clip((fbm(W*K,H*K,700)-.47)/.33,0,1)*np.exp(-((yy-(607-30*np.exp(-((xx-750)/175)**2)))/13)**2)*.42*(1-np.exp(-((xx-750)/120)**2)*.8);return fog,band,veil
def scene(k):
    r=np.random.default_rng(7);p=cv2.imread(f'../../res/design/choir{k}.png').astype(f32)/255;sh=int(round(W/p.shape[1]*p.shape[0]*K));p=cv2.resize(p,(W*K,sh),interpolation=cv2.INTER_CUBIC);p=np.clip(p+.45*(p-cv2.GaussianBlur(p,(0,0),1.6)),0,1);p=p+(r.normal(size=p.shape[:2])[...,None]*.008).astype(f32)
    c=np.zeros((H*K,W*K,3),f32);c[:min(sh,H*K)]=p[:H*K];sun=np.exp(-(((xx-750)/520)**2+((yy-40)/420)**2));dark=np.clip((yy-430)/190,0,1);c*=(1-.42*dark)[...,None]*np.array([.97,1.,1.02],f32);c+=(sun*.025*k)[...,None]*np.array([.35,.75,1.],f32)
    fog,band,veil=fogs(r);fa=np.clip(fog*band*.95,0,.86);c=c*(1-fa[...,None])+col*fa[...,None]*(.75+.5*fog[...,None]);s=np.roll(cv2.GaussianBlur(al,(0,0),16),-6*K,0);c*=(1-.55*np.clip(s,0,1))[...,None];c=c*(1-veil[...,None])+col*1.12*veil[...,None];return c,veil
for k in(0,1,2): c,veil=scene(k);jpg(f's{k}',cv2.resize(film(c)[:SH*K],(W,SH),interpolation=cv2.INTER_AREA),92)
# the book in the dark, and with everything alight
A=(1.,.46,.10);Z=K*2;F=lambda n,s:ImageFont.truetype(f'fonts/{n}.ttf',int(round(s*Z)));small=lambda im:cv2.resize(np.array(im),(W*K,H*K),interpolation=cv2.INTER_AREA).astype(f32)/255
def words(items):
    im=Image.new('L',(W*Z,H*Z),0);d=ImageDraw.Draw(im);f=F('yeseva-one',15.5)
    for s,x,y in items:
        px=x*Z
        for q in s: d.text((px,y*Z),q,font=f,fill=255,anchor='ls');px+=f.getlength(q)+1.2*Z
    return small(im)
class Light:
    def __init__(s,c): s.c=c;s.g=np.zeros_like(c)
    def on(s,m,c,a,soft):
        c=np.array(c[::-1],f32);s.c=s.c*(1-.92*m[...,None]*a)+m[...,None]*np.array([.36,.74,1.],f32)*.92*a
        for q,g in soft: s.g+=cv2.GaussianBlur(m,(0,0),q*K)[...,None]*c*g*a
WD=json.load(open('words.json'));pick=[(s,a,y) for s,a,b,y,k in WD if k!='head'];lamps=[(s,a,y) for s,a,b,y,k in WD if k!='head' and not k.startswith('led')]
sheen=np.zeros((H*K,W*K,3),f32)
for a,b,y in BOX: m=np.zeros((H*K,W*K),f32);cv2.rectangle(m,(int((a+5)*K),int((y-11)*K)),(int((b-5)*K),int((y+11)*K)),1,-1);sheen+=(m*np.clip(1-(yy-(y-11))/13,0,1)**1.6*.055*(.6+.4*np.cos((xx-a)/(b-a)*math.pi)))[...,None]*np.array([.8,.9,1.],f32)
tag=Image.open('../../res/swtdr34mz-tag.png').convert('RGBA');tw=158*K;tag=tag.resize((tw,int(tag.height*tw/tag.width)),Image.LANCZOS);T=np.array(tag).astype(f32)/255
def rest(c):
    c=c+sheen;ty=int(HY*K-tag.height/2);tx=54*K;m=T[...,3:];c[ty:ty+tag.height,tx:tx+tw]=c[ty:ty+tag.height,tx:tx+tw]*(1-m)+np.array([.44,.70,.93],f32)*m*(.55+.45*T[...,:3].mean(-1,keepdims=True));return c
v3=lambda c:c*(1-veil[...,None])+col*1.12*veil[...,None]
dark=rest(v3(B0)*(1-.24*words(pick))[...,None]);P0=film(dark)
B1=B0.copy()
def lay(n,x,y): q=rd(n);B1[y*K:y*K+q.shape[0],x*K:x*K+q.shape[1]]=q[...,:3]/np.maximum(q[...,3:],1e-4)
lay('led1',1236,912);L=Light(v3(B1));im=Image.new('L',(W*Z,H*Z),0);d=ImageDraw.Draw(im)
for x in KX:
    for i in range(31): t=math.radians(135+270*i/30);d.line([((x+q*math.cos(t))*Z,(KY+q*math.sin(t))*Z) for q in(KR+7,KR+(15 if i%5==0 else 12))],fill=255,width=int(1.9*Z))
L.on(small(im),A,.80,((1.5,.42),(4,.26),(11,.16)));L.on(words(lamps),(1.,.44,.09),1.,((1.8,.62),(6,.46),(15,.30)));P1=film(rest(L.c)+L.g)
jpg('dark',P0[BY*K:],91);jpg('lit',P1[BY*K:],91);png('edge',al[BY*K:SH*K])
# the rose: dark, alight, its light on what lies around, and which window is which
B1=B0.copy();lay('rose1',634,596);import subprocess;subprocess.run([sys.executable,'rose.py','1'],check=True);N=2*RG*K;C_=cv2.resize(cv2.imread('g_col.png').astype(f32)/255,(N,N),interpolation=cv2.INTER_AREA);l=cv2.resize(cv2.imread('g_lit.png',-1).astype(f32)/65535,(N,N),interpolation=cv2.INTER_AREA);G=np.zeros((H*K,W*K,3),f32);x0,y0=(ROSE[0]-RG)*K,(ROSE[1]-RG)*K;G[y0:y0+N,x0:x0+N]=C_*l[...,None];glow=sum(cv2.GaussianBlur(G,(0,0),s*K)*q for s,q in((2,.30),(7,.30),(20,.34),(52,.40)))
RS=130;cut=lambda a,r:a[(ROSE[1]-r)*K:(ROSE[1]+r)*K,(ROSE[0]-r)*K:(ROSE[0]+r)*K];jpg('rose0',cut(P0,RS),92);jpg('rose1',cut(film(v3(B1)+glow),RS),92)
HS=230;g=np.clip(cut(np.pad(glow,((0,2*HS*K),(0,0),(0,0))),HS),0,1);jpg('halo',cv2.resize(g,(2*HS,2*HS),interpolation=cv2.INTER_AREA),92)
idx=np.zeros((2*RS*K,2*RS*K),np.uint8);best=np.full(idx.shape,1e9,f32)
for i,(w,k) in enumerate(windows()):
    m=np.full(idx.shape,255,np.uint8);cv2.fillPoly(m,[np.int32((np.array(w.exterior.coords)+RS)*K)],0);q=cv2.distanceTransform(m,cv2.DIST_L2,5);c=q<best;idx[c]=i;best[c]=q[c]
cv2.imwrite(OUT+'windows.png',idx,[cv2.IMWRITE_PNG_COMPRESSION,9])
# the knobs at 64 places
e=ed[(KY-50)*K:(KY+50)*K];near=np.zeros((100*K,1080*K,1),f32);gx=np.concatenate([np.arange(540*K)/K+42,np.arange(540*K)/K+918]);gy=np.arange(100*K)/K-50
for x in KX: near[...,0]=np.maximum(near[...,0],np.clip(46-np.hypot(gx[None]-x,gy[:,None]),0,1))      # only the knobs themselves are used from these
for n in range(64): q=[rd('k%02d%s'%(n,s))[...,:3] for s in 'lr'];a=np.hstack([film(q[0],e[:,42*K:582*K]),film(q[1],e[:,918*K:1458*K])]);jpg('k%02d'%n,a*near+np.array([.02,.04,.07],f32)*(1-near),84)
# who stands before the light
subprocess.run([sys.executable,'who.py'],check=True);fg=np.zeros((SH,W),f32);fg[:600]=(np.load('who.npz')['m'].sum(0).clip(0,255)/255.)[:600];fg=np.maximum(fg,cv2.resize(al,(W,H),interpolation=cv2.INTER_AREA)[:SH]);png('before',fg)
shutil.copy('fonts/yeseva-one.ttf',OUT+'yeseva.ttf')
par={'FOLLOW':'FOLLOW','RISE':'HOW','OCTAVE':'OCT','CHORDS':'SONG','LEVEL':'LEVEL','TONES':'TONES'};o=[];led=[];h=None;n=0
for s,a,b,y,k in WD:
    if k=='head': h=par[s];n=0
    elif k.startswith('led'): led.append((s,a,b,y))
    else: o.append((h,n,a,b,y));n+=1
f=lambda v:('%.1ff'%v)
W_=windows();cnt={};ring=[]
for w,k in W_: ring.append((k,cnt.get(k,0),w.area));cnt[k]=cnt.get(k,0)+1
A_=sum(r[2] for r in ring)
open('../../src/Places.h','w').write(f'''/* made by tools/design/assets.py: where things are on the panel ({W} x {H}) */
#pragma once
namespace places {{
constexpr int SCENE_H = {SH}, BOOK_Y = {BY}, KNOB_Y = {KY}, KNOB_R = {KR}, ROSE_X = {ROSE[0]}, ROSE_Y = {ROSE[1]}, ROSE_R = {RG}, ROSE_S = {RS}, HALO_S = {HS}, ROW_L = 42, ROW_R = 918, ROW_W = 540, ROW_H = 100, WORDS = {len(o)}, WINDOWS = {len(ring)};
static const float KNOB_X[] = {{{", ".join(f(x) for x in KX)}}};
struct Sign {{ int param, value; float x0, x1, y; }};      /* y: the line they stand on */
static const Sign WORD[] = {{{", ".join("{gp::%s, %d, %s, %s, %s}"%(h,n,f(a),f(b),f(y)) for h,n,a,b,y in o)}}};
static const Sign LAMP[] = {{{", ".join("{gp::%s, 1, %s, %s, %s}"%(s,f(a),f(b),f(y)) for s,a,b,y in led)}}};      /* the stone stands 13 before */
static const float BOX[3][3] = {{{", ".join("{%s, %s, %s}"%(f(a),f(b),f(y)) for a,b,y in BOX)}}};      /* key, scale, sound */
struct Window {{ int ring, at; float share; }};
static const Window WINDOW[] = {{{", ".join("{%d, %d, %.5ff}"%(k,i,a/A_) for k,i,a in ring)}}};
}}
''')
print({n:os.path.getsize(OUT+n)//1000 for n in sorted(os.listdir(OUT)) if n[0]!='k'},'knobs',sum(os.path.getsize(OUT+'k%02d.jpg'%i) for i in range(64))//1000)
