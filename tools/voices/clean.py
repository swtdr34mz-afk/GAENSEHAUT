"""how clean every recorded tone is, harmonics against everything else: clean.py PCMDIR TONES   (the list at the end goes into ROUGH in Tank::people)"""
import sys
import numpy as np
P=[np.fromfile(sys.argv[1]+'/men.s16','i2').astype(float),np.fromfile(sys.argv[1]+'/women.s16','i2').astype(float)];R=[]
for l in open(sys.argv[2]):
    s,i,k,at,n=l.split();s=int(s);k=float(k);at=int(at);n=int(n);x=P[s>=11][at:at+n];f0=440*2**((k-69)/12);N=8192;v=[]
    for a in range(0,max(1,n-N),4096):
        w=x[a:a+N]
        if len(w)<N:continue
        S=np.abs(np.fft.rfft(w*np.hanning(N)))**2;f=np.fft.rfftfreq(N,1/24000);h=np.round(f/f0);ok=(h>=1)&(f<4000);bw=max(6,h.max()*0)+f*.004;on=ok&(np.abs(f-h*f0)<np.maximum(8,f*.006));v.append(10*np.log10(S[on].sum()/S[ok&~on].sum()))
    if v:R.append((min(v),np.mean(v),s,int(i),k,n/24000))
R.sort();a=np.array([r[1] for r in R]);print('median %.1f'%np.median(a))
for r in R[:22]:print('min %.1f mean %.1f s%d t%d key %.1f %.1fs'%r)
bad=sorted((r[2],r[3]) for r in R if r[1]<3.5 or r[0]<-3)
print(len(bad),'{'+', '.join('{%d, %d}'%b for b in bad)+'}')
T={}
for r in R:T.setdefault(r[2],[]).append((r[4],r[3],r[1]))
for s in sorted(T):print(s,' '.join('%.0f:%.0f%s'%(k,h,'x' if (s,i) in bad else '') for k,i,h in sorted(T[s])))
