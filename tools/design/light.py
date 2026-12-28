"""the divine light: calm while a part of the choir sings, shimmering when all of them do. light.py OUT.mp4 | light.py OUT.png SECOND"""
import cv2,numpy as np,sys,subprocess,math
from place import *
from rose import windows,level
f32=np.float32;OUT=sys.argv[1];FPS=24;A0=16.6;DUR=34.6;T0=17.5;BAR=4*60/70.
P0=np.load('P0.npz');al=P0['a'].astype(f32);P0=P0['p'].astype(f32);P1=np.load('P1.npz')['p'].astype(f32);z=np.load('who.npz');fg=np.zeros((H,W),f32);m=z['m'].sum(0).clip(0,255)/255.;fg[:600]=m[:600];fg=np.maximum(fg,al);bg=1-fg
yy,xx=np.mgrid[0:H,0:W].astype(f32);CX,CY=750.,34.;d=np.hypot(xx-CX,yy-CY);th=np.arctan2(yy-CY,xx-CX);lum=P0@np.array([.11,.59,.30],f32)
# the calm picture: the window and its rays held back, the singers as they are
core=cv2.GaussianBlur(cv2.erode((fg*(1-al)>.5).astype(np.uint8),cv2.getStructuringElement(cv2.MORPH_ELLIPSE,(45,45))).astype(f32),(0,0),17);core=np.clip(core*1.35,0,1);cb=(1-core)*(1-al);calm=1-cb*(.45*np.exp(-(d/235)**2)+.20*np.exp(-(d/480)**2));wm=(cb*np.exp(-(d/210)**2)*np.clip(lum*1.5,0,1))[...,None];WM=1-wm*np.array([.52,.20,-.04],f32);P0=P0*calm[...,None]*WM;P1=P1*calm[...,None]*WM
r=np.random.default_rng(5)
# panes: every piece of glass of the big and the small windows twinkles by itself
win=(np.exp(-(np.maximum(0,d-104)/7)**2)+np.exp(-(np.maximum(0,np.hypot((xx-580)/.42,(yy-70))-74)/9)**2)+np.exp(-(np.maximum(0,np.hypot((xx-916)/.42,(yy-70))-74)/9)**2)).clip(0,1)*bg;pane=win*np.clip((lum-.30)/.35,0,1)
s=r.uniform(0,1,(1500,2))*np.array([460,170])+np.array([520,-10]);b=np.zeros((180,460),np.int32);best=np.full((180,460),1e9,f32)
for i,(x,y) in enumerate(s):
    x0,x1,y0,y1=int(max(520,x-26)),int(min(980,x+26)),int(max(0,y-26)),int(min(180,y+26))
    if x1<=x0 or y1<=y0: continue
    q=(xx[y0:y1,x0:x1]-x)**2+(yy[y0:y1,x0:x1]-y)**2;k=q<best[y0:y1,x0-520:x1-520];best[y0:y1,x0-520:x1-520][k]=q[k];b[y0:y1,x0-520:x1-520][k]=i
ph=r.uniform(0,6.28,1500);om=r.uniform(.7,2.6,1500);tint=np.array([[.62,.88,1.],[.80,.90,1.],[1.,.93,.86],[.86,.80,1.]],f32)[r.integers(0,4,1500)]
SH=[cv2.GaussianBlur(r.random((90,230)).astype(f32),(0,0),q) for q in(2.6,2.6,4.2,4.2)];SH=[(q-q.mean())/q.std() for q in SH]
def wander(t):
    a=np.zeros((90,230),f32)
    for i,(q,sp) in enumerate(zip(SH,(.9,.7,.5,.62))): a+=q*math.sin(t*sp*1.6+i*1.7)*.62
    return cv2.resize(1/(1+np.exp(-1.7*a)),(460,180),interpolation=cv2.INTER_CUBIC)
WL=P1[:180,520:980]@np.array([.11,.59,.30],f32);DT=np.clip(1+2.4*(WL-cv2.GaussianBlur(WL,(0,0),5)),.45,1.25);DT=1-win[:180,520:980]*(1-DT)
# rays: slow bands of light turning about the window
NA=1500;ang=((th+.25)/(math.pi+.5)*(NA-1)).clip(0,NA-1).astype(np.int32)[::2,::2];fall=(np.exp(-(np.maximum(d-70,0)/430)**1.25)*np.clip((d-60)/90,0,1)*np.clip((yy+30)/90,0,1))[::2,::2];bgh=cv2.GaussianBlur(cv2.resize(bg,(W//2,H//2)),(0,0),1.2)
u=np.linspace(0,1,NA);tab=[r.random((400,n+3)).astype(f32) for n in(13,29,61)]
def rays(t):
    o=np.zeros(NA,f32)
    for q,w,sp,dr in zip(tab,(.50,.32,.18),(.22,.34,.5),(.10,-.16,.2)):
        n=q.shape[1]-3;tt=t*sp;i=int(tt);k=tt-i;k=k*k*(3-2*k);row=q[i]*(1-k)+q[i+1]*k;x=(u*n+dr*t)%n;j=x.astype(int);g=x-j;g=g*g*(3-2*g);row[n]=row[0];o+=w*(row[j]*(1-g)+row[j+1]*g)
    return np.clip((o-.36)/.36,0,1)**1.5
rim=np.clip(cv2.GaussianBlur(bg*np.exp(-(d/430)**2),(0,0),9)*fg*(1-al)*2.0,0,1);rim=rim*np.clip(lum*1.6,0,1)
ND=210;px=r.uniform(60,1440,ND);py=r.uniform(0,610,ND);vx=r.normal(0,5,ND);vy=r.normal(-5,5,ND);sz=.55+1.5*r.random(ND)**3;pp=r.uniform(0,6.28,ND);po=r.uniform(.5,1.8,ND)
WN=windows();cnt={};IDX=[]
for w,k in WN: IDX.append((w,k,cnt.get(k,0)));cnt[k]=cnt.get(k,0)+1
RR=2;pt=[np.int32((np.array(w.buffer(1.5).exterior.coords)+RG+8)*RR*16) for w,_,_ in IDX];rd=np.hypot(xx-ROSE[0],yy-ROSE[1]);inside=np.clip((RG+3-rd)/2,0,1)
KP=np.array([0,1.5,3.5,4.5,6,7,8,9.2]);RV=np.array([.06,.14,.34,.48,.74,1.,1.,.80]);ss=lambda x:np.clip(x,0,1)**2*(3-2*np.clip(x,0,1))
def state(t):
    b=(t+A0-T0)/BAR;R_=float(np.interp(b,KP,RV));D=float(np.interp(b,[4.0,5.0,6.0,6.9,7.4,8.7,9.8],[0,.12,.40,.88,1.,1.,.0]));return R_*(1-.85*float(ss((b-9.2)/1.))),D**1.15
def frame(t):
    v,D=state(t);q=np.zeros((int((2*RG+16)*RR),)*2,np.uint8);tot=0
    for (w,k,i),p in zip(IDX,pt):
        l=level(k,i,v);tot+=l*w.area
        if l>0: cv2.fillPoly(q,[p],int(255*l),cv2.LINE_AA,4)
    tot/=sum(w.area for w,_,_ in IDX);a=np.full((H,W),tot,f32);S=2*RG+16;x0,y0=ROSE[0]-RG-8,ROSE[1]-RG-8;c=cv2.GaussianBlur(cv2.resize(q,(S,S),interpolation=cv2.INTER_AREA),(0,0),1.3).astype(f32)/255;i_=inside[y0:y0+S,x0:x0+S];a[y0:y0+S,x0:x0+S]=c*i_+tot*(1-i_)
    im=P0+(P1-P0)*a[...,None]
    if D>.004:
        br=1+.10*math.sin(t*.75)+.05*math.sin(t*1.9+1)
        ry=rays(t)[ang]*fall;ry=cv2.resize(cv2.GaussianBlur(ry*(bgh+.10*(1-bgh)),(0,0),1.4),(W,H))*(1-al)
        tw=wander(t);ti=np.stack([.60+.40*(1-tw),.86+.06*tw,np.ones_like(tw)],-1);T=(tw**1.5)[...,None]*ti;G=np.zeros((180,W,3),f32);G[:,520:980]=T*pane[:180,520:980,None];G+=(pane[:180]*.30)[...,None]*np.array([.62,.90,1.],f32)
        G=np.r_[G,np.zeros((H-180,W,3),f32)][::4,::4];bl=cv2.GaussianBlur(G,(0,0),3)*.28+cv2.GaussianBlur(G,(0,0),13)*.55+cv2.GaussianBlur(G,(0,0),42)*1.25;bl=cv2.resize(bl,(W,H))*(bg+.16*fg)[...,None]*(1-al)[...,None]
        L=np.zeros_like(im);tr=(1-.62*win*(1-np.clip(pane*1.5,0,1)))[...,None];L+=bl*.80*tr+ry[...,None]*np.array([.50,.80,1.],f32)*.78*(1-.75*win)[...,None]+(rim*.42)[...,None]*np.array([.42,.74,1.],f32)
        un=1/np.where(calm>.05,calm,1);o_=(1+(un[:620]-1)*min(1,D*1.1))[...,None]*(1+(1/WM[:620]-1)*D*np.array([.62,.85,1.],f32));k_=(pane[:180,520:980]*D)[...,None];o_[:180,520:980]*=(1-k_+k_*(.80+.34*tw[...,None])*(.62+.38*ti))*(1-D+D*DT)[...,None];im[:620]*=o_       # the window opens again
        x=(px+vx*t)%1500;y=(py+vy*t)%600;du=np.zeros((620,W),f32)
        for i in range(ND):
            xi,yi=int(x[i]),int(y[i]);k=(.5+.5*math.sin(pp[i]+po[i]*t))**2*sz[i]*math.exp(-(math.hypot(xi-CX,yi-CY)/520)**2)*min(1,yi/30,(600-yi)/40)*(1-.86*fg[min(yi,599),min(xi,W-1)])
            if 4<xi<W-5 and 4<yi<612: du[yi-1:yi+2,xi-1:xi+2]+=k*np.array([[.25,.5,.25],[.5,1,.5],[.25,.5,.25]],f32)
        du=cv2.GaussianBlur(du,(0,0),.7)*1.9+cv2.GaussianBlur(du,(0,0),4)*4.2;L[:620]+=(du*(1-al[:620]))[...,None]*np.array([.55,.86,1.],f32)
        L*=D*br;im=1-(1-np.clip(im,0,1))*np.exp(-1.0*L)                                 # light adds up softly, nothing burns out
        im[560:]*=1+.10*D*al[560:,:,None]
    return (np.clip(im,0,1)*255+.5).astype(np.uint8)
if __name__=='__main__':
    if OUT.endswith('.png'): cv2.imwrite(OUT,frame(float(sys.argv[2])-A0))
    else:
        n=int(DUR*FPS);part=int(sys.argv[2]);a,b_=(0,n//2) if part==0 else (n//2,n);p=subprocess.Popen(['ffmpeg','-y','-loglevel','error','-f','rawvideo','-pix_fmt','rgb24','-s',f'{W}x{H}','-r',str(FPS),'-i','-','-c:v','libx264','-preset','medium','-crf','17','-pix_fmt','yuv420p',OUT],stdin=subprocess.PIPE)
        for i in range(a,b_): p.stdin.write(frame(i/FPS)[:,:,::-1].tobytes())
        p.stdin.close();p.wait()
