"""the sun behind the choir, out of three pictures: no rays (part of the choir), some sun (women and men), full light (all). It grows from the window into the room and shimmers.
light.py OUT.mp4 0|1 (half of the preview) | light.py OUT.png SECOND"""
import cv2,numpy as np,sys,subprocess,math
from place import *
from rose import windows,level
f32=np.float32;FPS=24;A0=16.6;DUR=34.6;T0=17.5;BAR=4*60/70.
S=[np.load(f'S{k}.npz') for k in range(4)];al=S[0]['a'].astype(f32);S=[s['p'].astype(f32) for s in S];RD=S[3]-S[2];D1=S[1]-S[0];D2=S[2]-S[1];S0=S[0];del S
fg=np.zeros((H,W),f32);fg[:600]=(np.load('who.npz')['m'].sum(0).clip(0,255)/255.)[:600];fg=np.maximum(fg,al);bg=(1-fg)
yy,xx=np.mgrid[0:H,0:W].astype(f32);CX,CY=750.,34.;d=np.hypot(xx-CX,yy-CY);th=np.arctan2(yy-CY,xx-CX);r=np.random.default_rng(5)
ell=lambda x,y,a,b,s:np.exp(-(np.maximum(0,np.hypot((xx-x)/a,(yy-y)/b)-1)/s)**2);win=np.clip(ell(750,20,104,100,.06)+ell(580,72,40,92,.10)+ell(918,72,40,92,.10),0,1)*bg*np.clip((130-yy)/60,0,1)
far=np.clip(d/820,0,1)
def grow(w): x=np.clip(w*1.6-.6*far,0,1);return x*x*(3-2*x)                       # the light comes in at the window and spreads
NA=1500;ang=((th+.25)/(math.pi+.5)*(NA-1)).clip(0,NA-1).astype(np.int32)[::2,::2];near=(np.clip((d-70)/110,0,1)*(1-win))[::2,::2];u=np.linspace(0,1,NA);tab=[r.random((400,n+3)).astype(f32) for n in(11,24,52)]
def rays(t,off=0):
    o=np.zeros(NA,f32)
    for q,w,sp,dr in zip(tab,(.50,.32,.18),(.20,.31,.46),(.07,-.11,.15)):
        n=q.shape[1]-3;tt=t*sp+off;i=int(tt);k=tt-i;k=k*k*(3-2*k);row=q[i]*(1-k)+q[i+1]*k;row[n]=row[0];x=(u*n+dr*t)%n;j=x.astype(int);g=x-j;g=g*g*(3-2*g);o+=w*(row[j]*(1-g)+row[j+1]*g)
    return cv2.GaussianBlur(np.clip((o-.28)/.44,0,1)[None],(0,0),3)[0]                 # 0..1, about .5 in the mean
field=lambda t,off:cv2.resize(rays(t,off)[ang]*near+.5*(1-near),(W,H))
SH=[cv2.GaussianBlur(r.random((100,240)).astype(f32),(0,0),q) for q in(2.4,2.4,4.,4.)];SH=[(q-q.mean())/q.std() for q in SH]
def wander(t):
    a=np.zeros((100,240),f32)
    for i,(q,sp) in enumerate(zip(SH,(1.45,1.1,.8,1.))): a+=q*math.sin(t*sp+i*1.7)*.62
    return cv2.resize(1/(1+np.exp(-1.8*a)),(480,200),interpolation=cv2.INTER_CUBIC)
ND=260;px=r.uniform(40,1460,ND);py=r.uniform(0,610,ND);vx=r.normal(0,5,ND);vy=r.normal(-4,5,ND);sz=.5+1.6*r.random(ND)**3;pp=r.uniform(0,6.28,ND);po=r.uniform(.5,1.8,ND)
RR=2;cnt={};IDX=[]
for w,k in windows(): IDX.append((w,k,cnt.get(k,0)));cnt[k]=cnt.get(k,0)+1
pt=[np.int32((np.array(w.buffer(1.5).exterior.coords)+RG+8)*RR*16) for w,_,_ in IDX];inside=np.clip((RG+3-np.hypot(xx-ROSE[0],yy-ROSE[1]))/2,0,1);AR=sum(w.area for w,_,_ in IDX)
KP=np.array([0,1.5,3.5,4.5,6,7,8,9.2]);RV=np.array([.06,.14,.34,.48,.74,1.,1.,.85])
def smooth(x,y,n,sig):
    b=(np.arange(n)/FPS+A0-T0)/BAR;v=np.interp(b,x,y);k=np.exp(-.5*(np.arange(-3*sig,3*sig+1)/sig)**2);return np.convolve(np.pad(v,3*sig,'edge'),k/k.sum(),'valid')
N=int(DUR*FPS);LI=smooth([4.0,5.5,6.1,7.0,8.6,9.75],[0,.92,1.12,2,2,0],N,14);RI=smooth(np.r_[KP,9.8],np.r_[RV,.0],N,6)
def scene(s,t):
    """s: 0 no rays, 1 some sun, 2 all of it"""
    if s<.002: return S0.copy()
    w1,w2=min(s,1.),max(0.,s-1);wa=wander(t);WA=np.full((H,W),.5,f32);WA[:200,510:990]=wa
    a1=grow(w1)*(1+((field(t,0)-.5)*.70*bg+(WA-.5)*.45*win)*(1-.35*w2));im=S0+D1*a1[...,None]
    if w2>.002:
        f2=field(t,7.3);g2=grow(w2);br=1+.05*math.sin(t*.8)+.03*math.sin(t*2.1+1);a2=g2*(1-win)*np.minimum(1.18,.97+(f2-.5)*.92*bg)*br+g2*win*(.34+.50*WA);im+=D2*a2[...,None]
        x=(px+vx*t)%1500;y=(py+vy*t)%600;du=np.zeros((620,W),f32)
        for i in range(ND):
            xi,yi=int(x[i]),int(y[i])
            if 4<xi<W-5 and 4<yi<612:
                k=(.5+.5*math.sin(pp[i]+po[i]*t))**2*sz[i]*math.exp(-(math.hypot(xi-CX,yi-CY)/540)**2)*min(1,yi/30,(600-yi)/40)*(1-.88*fg[min(yi,599),xi])*(.35+1.3*f2[yi,xi]);du[yi-1:yi+2,xi-1:xi+2]+=k*np.array([[.25,.5,.25],[.5,1,.5],[.25,.5,.25]],f32)
        du=cv2.GaussianBlur(du,(0,0),.7)*1.7+cv2.GaussianBlur(du,(0,0),3.5)*3.2;q=(du*(1-al[:620])*w2)[...,None]*np.array([.55,.86,1.],f32);im[:620]=1-(1-np.clip(im[:620],0,1))*np.exp(-q)
    return im
def frame(i):
    t=i/FPS;v=float(RI[i]);q=np.zeros((int((2*RG+16)*RR),)*2,np.uint8);tot=0
    for (w,k,j),p in zip(IDX,pt):
        l=level(k,j,v);tot+=l*w.area
        if l>0: cv2.fillPoly(q,[p],int(255*l),cv2.LINE_AA,4)
    tot/=AR;a=np.full((H,W),tot,f32);Z=2*RG+16;x0,y0=ROSE[0]-RG-8,ROSE[1]-RG-8;c=cv2.GaussianBlur(cv2.resize(q,(Z,Z),interpolation=cv2.INTER_AREA),(0,0),1.3).astype(f32)/255;i_=inside[y0:y0+Z,x0:x0+Z];a[y0:y0+Z,x0:x0+Z]=c*i_+tot*(1-i_)
    im=scene(float(LI[i]),t)+RD*a[...,None];pk=im.max(-1,keepdims=True);im=np.where(pk>.92,im*(.92+.08*np.tanh((pk-.92)/.16))/np.maximum(pk,1e-4)+.35*np.maximum(pk-.92,0)*(1-im/np.maximum(pk,1e-4)),im);return (np.clip(im,0,1)*255+.5).astype(np.uint8)
if __name__=='__main__':
    OUT=sys.argv[1]
    if OUT.endswith('.png'): cv2.imwrite(OUT,frame(int((float(sys.argv[2])-A0)*FPS)))
    else:
        a,b_=((0,N//2),(N//2,N))[int(sys.argv[2])];p=subprocess.Popen(['ffmpeg','-y','-loglevel','error','-f','rawvideo','-pix_fmt','bgr24','-s',f'{W}x{H}','-r',str(FPS),'-i','-','-c:v','libx264','-preset','veryfast','-crf','12','-pix_fmt','yuv420p',OUT],stdin=subprocess.PIPE)
        for i in range(a,b_): p.stdin.write(frame(i).tobytes())
        p.stdin.close();p.wait()
