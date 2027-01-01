"""a choir out of real, untouched recordings: every voice is one held note of one singer, only its speed is turned (at most 2.5 semitones); its own vibrato, breath and mouth stay"""
import pickle,sys,os,numpy as np,soundfile as sf
from scipy.signal import butter,sosfiltfilt,sosfilt,fftconvolve,resample_poly
sys.path.insert(0,'/home/claude/work/v');from scan_notesf import load,pitch
SR=48000;V='/home/claude/work/v/'
NF=[dict(r,root=V+'rawf/',wom=1) for r in pickle.load(open(V+'notesf.pkl','rb'))];NM=[dict(r,root=V+'raw/',wom=0) for r in pickle.load(open(V+'notes.pkl','rb'))]
CACHE='/tmp/realcache';os.makedirs(CACHE,exist_ok=True)
def tone(r):
    """cut, pitch line (10 ms), loop"""
    f='%s/%s_%d_%d.npz'%(CACHE,r['p'].split('/')[-1][:-4],r['a'],r['b'])
    if os.path.exists(f):
        z=np.load(f);return (z['x'],z['m'],int(z['lo']),int(z['hi'])) if z['x'].size else None
    x=load(r['root']+r['p']);a,b=max(0,r['a']-4800),min(len(x),r['b']+2400);x=x[a:b];m,c=pitch(x,70 if not r['wom'] else 140,700 if not r['wom'] else 1150,4096 if not r['wom'] else 2048)
    k=r['k'];ok=(abs(m-k)<2.2)&(c>.75);res=None
    # the longest stretch without a hole
    best=(0,0);i=0
    while i<len(ok):
        if not ok[i]: i+=1;continue
        j=i
        while j<len(ok) and ok[j:j+4].any(): j+=1
        if j-i>best[1]-best[0]: best=(i,j)
        i=j+1
    i,j=best
    if (j-i)*.01>.75:
        s0,s1=(i+9)*480,(j-7)*480;m=np.interp(np.arange(len(m)),np.where(ok)[0],m[ok])
        # loop: the place near the end that is most like one at least .45 s before it
        W=2400;lp=sosfiltfilt(butter(3,[100,4000],'band',fs=SR,output='sos'),x);bst=(-1,0,0)
        for e in range(s1-W,max(s1-W-9600,s0+21600+W),-960):
            ref=lp[e-W:e+W]; lo,hi=s0+W,e-19200
            if hi-lo<4800: continue
            z=lp[lo-W:hi+W];cc=fftconvolve(z,ref[::-1],'valid');en=np.sqrt(np.convolve(z*z,np.ones(2*W),'valid').clip(1e-12)*(ref@ref+1e-12));q=cc/en;q=q-abs(np.interp((np.arange(len(q))+lo)/480,np.arange(len(m)),m)-m[e//480])*.3;n=int(q.argmax())
            if q[n]>bst[0]: bst=(q[n],lo+n,e)
        if bst[0]>.55: res=(x,m,bst[1],bst[2],bst[0])
    if res is None: np.savez(f,x=np.zeros(0),m=0,lo=0,hi=0);return None
    np.savez(f,x=res[0].astype('f4'),m=res[1],lo=res[2],hi=res[3]);return res[:4]
def sing(t,key,n,det=0,start=None,slow=.75,rng=None,vib=26):
    """n samples of this voice at this key (a line of semitones is fine too)"""
    x,m,lo,hi=t;L=hi-lo;w=np.hanning(41);w/=w.sum();ms=np.convolve(np.pad(m,20,'edge'),w,'valid');mean=np.median(m[lo//480:hi//480+1]);fast=m-ms;big=100*np.std(fast[max(10,lo//480-20):hi//480])+1e-6;line=slow*ms+(1-slow)*mean+max(0,1-vib/big)*fast
    key=np.broadcast_to(np.asarray(key,float)+det,(n//64+2,)) if np.ndim(key)==0 else np.interp(np.arange(n//64+2)*64,np.arange(len(key))*64,key)+det
    pos=np.zeros(n//64+2);p=float(lo-min(lo-2400,4000) if start is None else start);X=1440
    for i in range(len(pos)):
        pos[i]=p;q=p
        while q>=hi: q-=L
        p+=64*2**((key[i]-line[min(len(line)-1,int(q/480))])/12)
    P=np.interp(np.arange(n),np.arange(len(pos))*64,pos)
    def rd(a):
        i=a.astype(int).clip(1,len(x)-3);f=a-i;y0,y1,y2,y3=x[i-1],x[i],x[i+1],x[i+2];return y1+.5*f*(y2-y0+f*(2*y0-5*y1+4*y2-y3+f*(3*(y1-y2)+y3-y0)))
    k=np.floor((P-lo)/L).clip(0);q=P-k*L;o=rd(q)
    # the crossfade at the end of the loop goes over to the place before its beginning
    g=((q-(hi-X))/X).clip(0,1)*(P>lo);z=np.where(g>0,rd(np.maximum(q-L,1)),0);g2=g*g*(3-2*g);return o*(1-g2)+z*g2
