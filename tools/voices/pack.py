"""All the plugin needs, out of the banks of make.sh: res/voices/men.ogg, women.ogg (level tones, 24 kHz) and voices.bin (pitch and strength of the same tones, mouths, real beginnings, note changes and short tones).
pack.py OUTDIR   (in the work folder of make.sh; read by dsp/voices.h: change both)"""
import sys,struct,pickle,numpy as np,soundfile as sf
from scipy.signal import resample_poly
from bank import SR,HF
from choir import SOFT,LOUD
from choir5 import BY,mouth
OUT=sys.argv[1];FS=24000;LONG=3.0;NV=3;rng=np.random.default_rng(11)
NAMES=['male%d'%i for i in range(1,12)]+['female%d'%i for i in range(1,10)];GRID=(np.arange(30,67,3),np.arange(54,85,3))
b=bytearray();w=lambda f,*v:b.extend(struct.pack('<'+f,*v))
i8=lambda x,s:np.clip(np.round(np.asarray(x)*s),-127,127).astype(np.int8).tobytes()
b+=b'GAEN';w('4i',1,len(NAMES),NV,len(HF));audio=([],[]);at=[1200,1200];secs=0
for s in NAMES:
    wom=s[0]=='f';CALM=[o for o in BY[s] if o['tech']!='belt' and len(o['z'])>.75*SR and o['clear']>.93];HARD=[o for o in CALM if o['tech'] in LOUD and o['vib']>.12];pick=[]
    for hard,R in((0,[o for o in CALM if o['vib']<.34] or CALM),(1,HARD)):
        if not R: continue
        ks=np.array([o['k'] for o in R])
        for k in np.arange(ks.min(),ks.max()+1.5,3.):      # one tone for every third key
            c=[abs(o['k']-k)*1.1-.9*min(o['dur'],3.)+(0 if hard else 3.5*max(0,o['vib']-.15))+(.6 if not hard and o['tech'] in LOUD else 0) for o in R];o=R[int(np.argmin(c))]
            if abs(o['k']-k)<2.6 and not any(o is q for q,_ in pick): pick.append((o,hard))
    w('3i',int(wom),len(pick),len(GRID[wom]));w('f',float(GRID[wom][0]))
    for o,hard in sorted(pick,key=lambda q:q[0]['k']):
        z=o['z'].astype(float)[:int(LONG*SR)];x=resample_poly(z,1,2);n=len(x);d=np.clip(o['dev'].astype(float)[:n//24+2],-1,1);d=np.convolve(np.pad(d,2,'edge'),np.ones(4)/4,'valid')[::4]   # 250 Hz
        w('f',float(o['k']));w('f',float(o['vib']));w('4i',hard,at[wom],n,len(d));b+=i8(d,127);audio[wom].append(np.r_[np.zeros(1200),x]);at[wom]+=n+1200;secs+=n/FS
    for v in range(NV):
        for k in GRID[wom]:
            for d in(0,1,2):
                for q in 'uoa': e=mouth(s,q,d,float(k),rng);b+=np.clip(np.round(-(e)*2.),0,255).astype(np.uint8).tobytes()
MOV=pickle.load(open('moves.pkl','rb'));GES=pickle.load(open('shorts.pkl','rb'))
for g in(0,1):
    T=[t for t in MOV[g][0] if abs(t[0])<7.6 and t[2].min()>-11];T=[T[i] for i in rng.permutation(len(T))[:700]];S=[MOV[g][1][i] for i in rng.permutation(len(MOV[g][1]))[:150]];w('2i',len(T),len(S))
    for t in T: w('2f',float(t[0]),float(t[3]));b+=i8(t[1],60);b+=i8(t[2],8)
    for p,l in S: b+=i8(p,30);b+=i8(l,3)
Q=[o for o in GES if o['rise']<=70];w('i',len(Q))
for o in Q: n=min(len(o['L']),len(o['P']));w('4i',int(o['w']),int(o['loud']),int(o['len6']),n);w('f',float(o['k']));b+=i8(o['L'][:n],2);b+=i8(o['P'][:n],40)
open(OUT+'/voices.bin','wb').write(b)
for g,f in enumerate(('men','women')):
    x=np.concatenate(audio[g]+[np.zeros(2400)]);m=abs(x).max();print(f,'%.0f s'%(len(x)/FS),'peak %.1f'%m);x=np.clip(x*.04,-.99,.99).astype('f4')      # the reader multiplies by 1/.04
    with sf.SoundFile(f'{OUT}/{f}.ogg','w',FS,1,format='OGG',subtype='VORBIS',compression_level=.45) as h:
        for i in range(0,len(x),FS): h.write(x[i:i+FS])
print('tones %.0f s'%secs,'bin %.0f kB'%(len(b)/1e3))
