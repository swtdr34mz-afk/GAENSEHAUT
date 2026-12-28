"""How much of the highs lies between the overtones, that is hiss"""
import sys,re,numpy as np,soundfile as sf
from versus import C
c=lambda z:(lambda t:np.full(len(np.atleast_1d(t)),float(z)))
V={'example 2':open('choir2.py').read(),'now':open('choir4.py').read()}
from scipy.signal import butter,sosfiltfilt
def hn(x,f0,lo,hi):
    """part of a band that lies between the overtones, dB against the whole tone"""
    N=16384;W=np.hanning(N);S=np.mean([abs(np.fft.rfft(x[i:i+N]*W))**2 for i in range(0,len(x)-N,N//2)],0);f=np.fft.rfftfreq(N,1/48000);h=(f/f0)%1;b=(f>=lo)&(f<hi);between=b&(h>.35)&(h<.65);return 10*np.log10(S[between].sum()*1/.3/S.sum()),10*np.log10(S[b].sum()/S.sum())
for n,s in V.items():
    G={};exec(compile(s.replace('cache=True,',''),'c','exec'),G);P=G['person'];o=[]
    for i,q in enumerate(('male11','male2','male3','male6','male4','female3','female7')):
        k=(69 if q[0]=='f' else 48 if q=='male4' else 58)+i%3;y=P(q,[(.2,2.6,k,0)],3.4,c(.7),c(.96),i,cents=0,**({} if n=='example 2' else dict(press=1.)));f=440*2**((k-69)/12);x=y[int(.9*48000):int(2.4*48000)];o.append([hn(x,f,a,b) for a,b in((1500,4000),(4000,7000),(7000,14000))])
    o=np.median(np.array(o),0);print('%-22s'%n,'noise/all 1.5-4k %.0f/%.0f  4-7k %.0f/%.0f  7-14k %.0f/%.0f'%tuple(o.ravel()))
