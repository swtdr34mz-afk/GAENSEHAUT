"""every file: pitch line, notes held long enough"""
import os,sys,glob,re,pickle,numpy as np,soundfile as sf
from scipy.signal import resample_poly,butter,sosfiltfilt
from math import gcd
from multiprocessing import Pool
SR=48000;HOP=480
def load(p):
    x,r=sf.read(p,always_2d=True);x=x.mean(1)
    if r!=SR: g=gcd(SR,int(r));x=resample_poly(x,SR//g,int(r)//g)
    return x
def pitch(x,lo=60,hi=620,n=3072):
    """autocorrelation with a path through it; returns midi, clearness"""
    lp=sosfiltfilt(butter(4,2200,fs=SR,output='sos'),x);W=np.hanning(n);N=8192;rw=np.fft.irfft(abs(np.fft.rfft(W,N))**2);a,b=SR//hi,SR//lo
    fr=[];pad=np.r_[np.zeros(n//2),lp,np.zeros(n)]
    I=range(0,len(x),HOP);K=8;C=np.zeros((len(I),K));V=np.full((len(I),K),-9.)
    for j,i in enumerate(I):
        s=pad[i:i+n]*W;q=np.fft.irfft(abs(np.fft.rfft(s,N))**2)[:b+2]/rw[:b+2].clip(1e-3);r=q/(q[0]+1e-9)
        m=np.where((r[a:b]>r[a-1:b-1])&(r[a:b]>=r[a+1:b+1]))[0]+a
        if not len(m): C[j]=C[j-1] if j else 50;V[j]=-.5;continue
        m=m[np.argsort(-(r[m]-.00012*m))][:K]
        for k,c in enumerate(m):
            d=.5*(r[c-1]-r[c+1])/(r[c-1]-2*r[c]+r[c+1]-1e-12);C[j,k]=69+12*np.log2(SR/(c+np.clip(d,-1,1))/440);V[j,k]=r[c]-.00012*c
    S=V[0].copy();B=np.zeros((len(I),K),int)
    for j in range(1,len(I)):
        t=S[None]-np.minimum(1.2,.10*abs(C[j][:,None]-C[j-1][None]));B[j]=t.argmax(1);S=V[j]+t.max(1)
    k=S.argmax();o=np.zeros(len(I));v=np.zeros(len(I))
    for j in range(len(I)-1,-1,-1): o[j]=C[j,k];v[j]=V[j,k]+.00012*SR/(440*2**((o[j]-69)/12));k=B[j,k]
    return o,v
def one(p):
    q=p.split('/');s,ctx,tech=q[1],q[2],q[3];vow=p[-5];x=load(p);m,c=pitch(x);e=np.sqrt(np.convolve(x*x,np.ones(960)/960,'same'))[::HOP][:len(m)];pk=np.percentile(e,97);ok=(c>.80)&(e>pk*.08)
    # slow line: vibrato averaged away
    w=np.hanning(23);w/=w.sum();g=np.where(ok,m,np.nan);ms=np.array([np.nanmedian(g[max(0,i-9):i+10]) if ok[max(0,i-9):i+10].any() else np.nan for i in range(len(g))])
    o=[];i=0
    while i<len(ms):
        if not ok[i] or np.isnan(ms[i]): i+=1;continue
        j=i;ref=ms[i]
        while j<len(ms) and not np.isnan(ms[j]) and ok[max(0,j-3):j+4].any() and abs(ms[j]-ref)<.65: j+=1;ref=np.median(ms[max(i,j-60):j])
        if (j-i)*HOP/SR>.45: k=np.median(ms[i:j]);o.append(dict(s=s,ctx=ctx,tech=tech,vow=vow,p=p,a=i*HOP,b=j*HOP,k=float(k),dur=(j-i)*HOP/SR,lev=20*np.log10(np.median(e[i:j])+1e-9),clear=float(np.median(c[i:j])),pk=20*np.log10(pk+1e-9)))
        i=max(j,i+1)
    fl=20*np.log10(np.percentile(e,2)+1e-9)
    for r in o: r['floor']=fl
    return o
if __name__=='__main__':
    F=sorted(glob.glob('FULL/*/*/*/*.wav'))
    with Pool(2) as P: R=[r for o in P.imap(one,F,4) for r in o]
    pickle.dump(R,open('../notes.pkl','wb'));print(len(R))
