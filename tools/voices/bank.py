"""Each held note: made perfectly level in pitch, then split into voice (source) and mouth (envelope)."""
import pickle,sys,numpy as np
from scipy.signal import butter,sosfiltfilt,fftconvolve,firwin
from scan import load,SR
from multiprocessing import Pool
import numba as nb
NF=8192;FR=np.fft.rfftfreq(NF,1/SR);HF=2.**np.arange(np.log2(50),np.log2(16000),1/12)      # log frequency grid of the mouth
TAPS=24;PH=512
_t=np.arange(TAPS)-(TAPS//2-1);TAB=np.array([np.sinc((_t-p/PH)*.95)*.95*np.kaiser(TAPS+2,8.)[1:-1] for p in range(PH+1)]);TAB/=TAB.sum(1,keepdims=True)
@nb.njit(fastmath=True,cache=True)
def read(x,pos,T):
    n=len(x);o=np.zeros(len(pos))
    for i in range(len(pos)):
        p=pos[i];k=int(p);f=(p-k)*512;j=int(f);w=f-j
        if k<12 or k>=n-13: continue
        s=0.
        for t in range(24): s+=x[k+t-11]*((1-w)*T[j,t]+w*T[min(j+1,512),t])
        o[i]=s
    return o
def minphase(logdb,n=2048):
    L=np.log(10)/20*logdb;c=np.fft.irfft(L,NF);w=np.zeros(NF);w[0]=1;w[1:NF//2]=2;w[NF//2]=1
    h=np.fft.irfft(np.exp(np.fft.rfft(c*w)),NF)[:n];h[-400:]*=.5+.5*np.cos(np.linspace(0,np.pi,400));return h
def curve(e): return np.interp(np.log2(np.maximum(FR,30)),np.log2(HF),e)
def flat(x,k):
    """phase of the voice -> constant pitch"""
    f=440*2**((k-69)/12);n=len(x);t=np.arange(n)/SR;ph=2*np.pi*f*t
    lp=firwin(2*int(.045*SR)+1,16,fs=SR);D=np.zeros(n);W=np.zeros(n)
    for it,(bw,H) in enumerate(((None,(1,2,3)),(None,(1,2,3,4,5,6)))):
        num=np.zeros(n);den=np.zeros(n)
        for h in H:
            y=fftconvolve(x*np.exp(-1j*h*ph),lp,'same');a=abs(y);dp=np.angle(y[1:]*np.conj(y[:-1]));dp=np.r_[dp[0],dp]
            w=a*a;num+=w*h*dp;den+=w*h*h
        d=num/(den+1e-15);ph=ph+np.cumsum(d);lp=firwin(2*int(.03*SR)+1,24,fs=SR)
    # y(theta): sample where the phase reaches a steady line
    P=SR/f;m=int((ph[-1]-ph[0])/(2*np.pi)*P)-1;tgt=ph[0]+2*np.pi*np.arange(m)/P;pos=np.interp(tgt,ph,np.arange(n));z=read(x,pos,TAB)
    fi=np.gradient(ph)*SR/2/np.pi;dev=12*np.log2(np.maximum(fi,20)/f);dev=np.interp(pos,np.arange(n),dev);return z,dev
def harm(z,k,nmax=90):
    """levels of the overtones, averaged over the note"""
    f=440*2**((k-69)/12);P=SR/f;c=int(9);w=int(round(c*P));hop=max(1,int(2*P));win=np.hanning(w);acc=[]
    N=16384*2
    for i in range(0,len(z)-w,hop*2): acc.append(abs(np.fft.rfft(z[i:i+w]*win,N))**2)
    S=np.mean(acc,0);H=[];df=SR/N
    for h in range(1,nmax+1):
        q=h*f
        if q>15000: break
        a,b=int((q-.35*f)/df),int((q+.35*f)/df)+2;H.append((q,10*np.log10(S[a:b].max()/(win.sum()/2)**2+1e-14)))
    return np.array(H)
def one(r):
    a,b=r['a'],r['b'];x=X[r['p']] if r['p'] in X else load('raw/'+r['p']);A=max(0,a-2400);seg=x[A:b+2400]
    if r['dur']<.55 or r['clear']<.9: return None
    sos=butter(2,45,'high',fs=SR,output='sos');seg=sosfiltfilt(sos,seg)
    z,dev=flat(seg,r['k']);i0=int((a-A)*1.0)+int(.09*SR);i1=len(z)-(A+len(seg)-b)-int(.07*SR)
    z=z[i0:i1];dev=dev[i0:i1]
    if len(z)<.4*SR or abs(np.percentile(dev,[3,97])).max()>1.3: return None
    rms=np.sqrt((z*z).mean());z=z/rms*.1
    H=harm(z,r['k']);e=np.interp(np.log2(HF),np.log2(H[:,0]),H[:,1])
    w=np.hanning(5);w/=w.sum();e=np.convolve(np.pad(e,2,'edge'),w,'valid')
    lo=HF<H[0,0];e[lo]=H[0,1]
    inv=minphase(-curve(np.maximum(e,e.max()-70)));s=fftconvolve(np.r_[np.zeros(100),z],inv)[100:100+len(z)][1200:]
    s/=np.sqrt((s*s).mean());dev=dev[1200:]
    g=np.sqrt(np.convolve(s*s,np.ones(4801)/4801,'same'));
    s=s/np.maximum(g/np.median(g),.3)**.6
    q=dict(r);q.update(z=s.astype(np.float32),e=e.astype(np.float32),dev=dev[::48].astype(np.float32),vib=float(np.std(dev)),rms=float(20*np.log10(rms)));return q
X={}
def job(R): return [q for q in map(one,R) if q]
if __name__=='__main__':
    R=pickle.load(open('notes.pkl','rb'));by={}
    for r in R: r['oct']=r['k'];by.setdefault(r['p'],[]).append(r)
    with Pool(2) as P: O=[q for o in P.imap_unordered(job,list(by.values()),4) for q in o]
    pickle.dump(O,open('bank.pkl','wb'));print(len(R),'->',len(O),sum(len(o['z']) for o in O)/SR/60,'min')
