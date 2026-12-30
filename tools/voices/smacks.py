"""lips and tongues in the recordings: short noises that stand alone. smacks.py PCMDIR TONES   (TONES: a line "singer tone key at n" for every tone of voices.bin); what it prints under abs goes into Tank::mend"""
import numpy as np
from scipy.signal import butter,sosfiltfilt
SR=24000
import sys
P=[np.fromfile(sys.argv[1]+'/men.s16','i2').astype(float),np.fromfile(sys.argv[1]+'/women.s16','i2').astype(float)]
D={}
for lo,hi in((1500,3500),(3000,6000),(5000,10500)):
  for l in open(sys.argv[2]):
    s,i,k,at,n=l.split();s=int(s);k=float(k);at=int(at);n=int(n);x=P[s>=11][at:at+n]
    y=np.abs(sosfiltfilt(butter(4,[lo,hi],'band',fs=SR,output='sos'),x));h=24;pk=y[:n//h*h].reshape(-1,h).max(1);full=np.sqrt((x**2).mean())
    for j in range(12,len(pk)-12):
        nb=np.r_[pk[max(0,j-70):max(0,j-6)],pk[j+7:j+71]]
        if not len(nb):continue
        q=20*np.log10(pk[j]/(np.sort(nb)[int(len(nb)*.97)]+1))
        if q>6 and 20*np.log10(pk[j]/full)>-20:
            key=(s,int(i))
            c=D.setdefault(key,[]);g=[z for z in c if abs(z[0]-j*h)<500]
            if g: g[0][1]=max(g[0][1],q);g[0][2]=max(g[0][2],20*np.log10(pk[j]/full))
            else: c.append([j*h+12,q,20*np.log10(pk[j]/full),round(k),n,s>=11,at])
o=sorted([(v[1],key,v) for key,c in D.items() for v in c],reverse=True)
print(len(o))
for q,key,v in o[:40]:print('+%.0f dB peak %.0f  s%d t%d key %d at %d/%d abs %d %s'%(q,v[2],*key,v[3],v[0],v[4],v[6]+v[0],'w' if v[5] else 'm'))
