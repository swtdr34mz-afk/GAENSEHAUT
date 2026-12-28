"""Short tones for RITUAL: the singers of choir5, each with a real beginning and let-go out of shorts.pkl"""
from choir5 import *
GES=pickle.load(open('shorts.pkl','rb'))
def gesture(wom,k,ln,loud,rng):
    """a real short tone near this key and length; only what comes after its peak is stretched, the push at the start stays as it was sung"""
    q=[o for o in GES if o['w']==bool(wom) and o['rise']<=70];c=[abs(np.log2(o['len6']/ln))*2.2+abs(o['k']-k)*.06+(.5 if o['loud']!=loud else 0)+1.3*rng.random() for o in q];o=q[int(np.argmin(c))];L=o['L'];P=o['P'];h=int(np.argmax(L));st=np.clip(ln/o['len6'],.7,2.4);m=int(round((len(L)-1-h)*st));u=np.r_[np.arange(h),h+np.linspace(0,len(L)-1-h,m+1)]
    return np.interp(u,np.arange(len(L)),L),np.interp(u,np.arange(len(P)),P)
def shortline(s,notes,T,open_,seed,size=0.,late=.020,cents=12.,form=-7.,ground=False):
    """notes: time, length in ms (-6 dB), key, strength 0..1"""
    rng=np.random.default_rng(seed);n=int(T*SR);y=np.zeros(n);wom=int(s.startswith('f'));me=rng.normal()*late*.7;own=0. if ground else rng.normal()*cents/100;FF={};CALM=[o for o in BY[s] if o['tech']!='belt' and len(o['z'])>.75*SR and o['clear']>.93];sm=smear(rng)
    for a,ln,k,st in notes:
        kk=round(k);low=k<49.5
        if kk not in FF: FF[kk]=filters(s,k,size,rng,form)
        F=FF[kk];L,P=gesture(wom,k,ln*np.exp(.16*rng.normal()),st>.6,rng);pre=int(np.argmax(L>-6));t0=a+me+rng.normal()*late*(.45 if ground else 1.)-pre*.01*.6;m=len(L);N=int((m+3)*.01*SR);tt=np.arange(N)/SR/.01;A=np.interp(tt,np.arange(m),L,right=-60)
        A=np.where(tt>m-1,L[-1]-(tt-m+1)*14,A);A=A-np.interp(tt,[0,3.],[16,0])*(L[0]>-24);amp=10**(np.convolve(np.pad(A,120,'edge'),np.hanning(241)/120,'valid')[:N]/20);f=min(960,N//4);amp[:f]*=np.sin(np.linspace(0,np.pi/2,f))**2;amp[-480:]*=np.cos(np.linspace(0,np.pi/2,480))**2;K=k+own*.7+.06*rng.normal()+np.interp(tt,np.arange(m),P)*(.25 if ground else .45 if low else .65)
        c=[abs(o['k']-k)*(1. if o['k']>=k else 1.35)+rng.random()*2.2+3*max(0,o['vib']-.2) for o in CALM];o=CALM[int(np.argmin(c))]
        z=excite(o['z'].astype(float),np.clip(o['dev'],-1,1).astype(float),SR/(440*2**((o['k']-69)/12)),float(o['k']),K,.25,TAB,rng.random(64),float(int(.13*SR)),14+rng.random()*len(o['z'])*.4)
        x=z*amp
        if low: x=fftconvolve(x,sm)
        else: x=np.r_[x,np.zeros(64)]
        A=np.r_[A,np.full(len(x)-N,A[-1])];op=np.clip(open_(a)+.05*rng.normal()+.10*np.clip(1+A/14,-1,0),0,1)*5;d=np.clip(st+.05*rng.normal(),0,1);dy_=d*np.clip(1+np.clip(A,-14,0)/20,0,1);q9=dy_**1.8;o_=np.zeros(len(x)+4096)
        for e in(0,1):
            for v in range(6):
                w=np.clip(1-abs(op-v),0,1)*(q9 if e else 1-q9)
                if w.max()>1e-3: r=fftconvolve(w*x,F[e*6+v]);o_[:min(len(r),len(o_))]+=r[:len(o_)]
        i0=int(t0*SR);b=max(0,-i0);i1=min(n,i0+len(o_));y[max(0,i0):i1]+=o_[b:i1-i0]*10**((d-1)*13/20)
    return y
