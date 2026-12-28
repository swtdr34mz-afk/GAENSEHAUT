from choir5 import *;import soundfile as sf,sys,time
from multiprocessing import Pool
B=60/70.;BAR=4*B;T0=17.5;END=T0+9*BAR;T=END+4.5
# part 1: single tones, then bound ones
P1=[(.4,2.0,50,0),(2.8,4.4,45,0),(5.2,7.4,38,0)]
x=8.3;L=[(50,1.),(53,.8),(52,.8),(50,1.),(48,.8),(45,.8),(50,2.4)]
for i,(k,d) in enumerate(L): P1.append((x,x+d,k,int(i>0)));x+=d
op1=lambda t:.60+.0*np.atleast_1d(t);dy1=lambda t:np.interp(np.atleast_1d(t),[0,8,11,14,17],[.42,.45,.62,.55,.40])
# part 2: the melody of one hand, everything else follows
def line(bars,first=0):
    o=[]
    for b,s in enumerate(bars):
        a=T0+(first+b)*BAR
        for k,d in s: o.append([a,a+d*B,k]);a+=d*B
    return o
def bound(o,breath):
    r=[]
    for i,(a,b,k) in enumerate(o):
        br=any(abs(a-T0-q*BAR)<.01 for q in breath);r.append((a,b-(.0 if not any(abs(b-T0-q*BAR)<.01 for q in breath) else .32),k,int(i>0 and not br)))
    m=[]                                                  # the same tone again in one breath: just hold it
    for q in r:
        if m and q[3] and m[-1][2]==q[2]: m[-1]=(m[-1][0],q[1],q[2],m[-1][3])
        else: m.append(q)
    return m
MEL=line([[(50,2),(52,1),(53,1)],[(53,3),(50,1)],[(57,2),(55,1),(53,1)],[(55,3),(52,1)],[(57,2),(58,1),(60,1)],[(62,3),(58,1)],[(57,1),(61,1),(64,2)],[(62,8)]])
W=lambda ks,f=0:line([[(k,4)] for k in ks[:-1]]+[[(ks[-1],8)]],f)
ROOT=W([38,38,41,40,38,43,45,38]);LOWA=W([45,46,45,43,45,46,45,45]);MID=W([50,50,48,48,50,50,52,50]);TEN=W([53,53,53,55,53,55,57,57]);TOP=W([57,58,61,62],4)
OKT=W([38-0,31+0,33,26+12],4);OKT=W([38,43-0,33,38],4)
WMEL=[(a,b,k+12) for a,b,k in MEL if a>=T0+4*BAR-.01];ALT=W([65,67,69-0,65],4);ALT2=W([62,62,64,69],4)
rise=lambda t:np.interp((np.atleast_1d(t)-T0)/BAR,[0,1.5,3.5,4.5,6,7,8,9.2],[.06,.14,.34,.48,.74,1.,.92,.55])
opn=lambda t:np.clip(.06+.58*rise(t)**.8,0,1)
dyn=lambda t:np.clip(.38+.46*rise(t),0,1)
opw=lambda t:np.clip(.15+.42*rise(t),0,1);dyw=lambda t:np.clip(.10+.72*rise(t),0,1)
low=['male8','male4','male10','male1','male5','male6'];ten=['male11','male2','male7','male3','male6','male1'];wom=['female%d'%i for i in range(1,10)]
J=[]                                                      # singer, notes, open, dyn, size, pan, far, gain, late
def group(names,notes,o,d,size,width,far,gain,seed,centre=0.,src=None,start=None,vib=(26,5.4),own=True):
    m=len(names)
    for i,s in enumerate(names):
        r=np.random.default_rng(seed+i);nn=notes
        if start is not None: b0=T0+start[i%len(start)]*BAR;nn=[q for q in notes if q[0]>=b0-.02];nn=[tuple(nn[0][:3])+(0,)]+nn[1:] if nn else nn
        if not nn: continue
        if own:
            z=[];last=nn[0][0]
            for w,q in enumerate(nn):
                if w and q[3] and q[0]-last>r.uniform(5.5,9.5): z[-1]=(z[-1][0],z[-1][1]-r.uniform(.25,.45),*z[-1][2:]);q=(q[0]+r.uniform(0,.12),q[1],q[2],0);last=q[0]
                z.append(q)
            nn=z
        J.append((s,nn,o,d,seed*100+i,size+.075*r.normal(),centre+width*((i+.5)/m*2-1)*(1 if seed%2 else -1),float(np.clip(far+.25*r.normal(),0,1)),gain*10**(r.normal()*1.2/20),src,vib))
if 1:
    group(low*2,P1,op1,dy1,-.055,.70,.35,1.75,3);group(['male8']*2,P1,op1,dy1,-.09,.2,.4,1.5,2)
    br=[]
    group(['male1','male6','male5','male10','male11','male2','male7','male3','male4','male1'],bound(MEL,[4]),opn,dyn,-.02,.42,.12,1.12,5,start=[0,0,0,0,1,2,2,3,4,4])
    group(low+['male8','male4','male10','male8'],bound(ROOT,br),opn,dyn,-.06,.32,.30,1.45,7,start=[0,0,0,0,1,1,2,2,4,4])
    group(['male8']*3,bound(OKT,[]),opn,dyn,-.09,.18,.35,1.7,9)
    group(low+['male5'],bound(LOWA,br),opn,dyn,-.04,.60,.45,.70,11,start=[0,0,1,1,2,3,4])
    group(['male1','male6','male5','male11','male2','male3','male7'],bound(MID,br),opn,dyn,-.02,.72,.5,.66,13,start=[0,1,1,2,2,3,4])
    group(ten+['male3'],bound(TEN,br),opn,dyn,-.01,.85,.5,.62,15,start=[1,2,2,3,3,4,4])
    group(ten,bound(TOP,[]),opn,dyn,0.,.9,.55,.50,17)
    group(wom,bound(WMEL,[]),opw,dyw,-.03,.7,.62,.40,19,start=[4,4,4,4,5,5,5,6,6],vib=(24,5.7))
    group(wom[::-1][:7],bound(ALT,[]),opw,dyw,-.04,.95,.68,.36,21,vib=(22,5.6));group(wom[2:9],bound(ALT2,[]),opw,dyw,-.04,.95,.7,.34,23,vib=(22,5.6))
# one man of every low line carries the ground below 150 Hz, the others sing above it: many of them down there would beat against each other
from scipy.signal import sosfiltfilt
LINES={};
for i,j in enumerate(J):
    m=np.mean([q[2] for q in j[1]])
    if m<49.5: LINES.setdefault('one' if j[1][0][0]<10 else 'okt' if m<37.6 and j[0]=='male8' and j[5]<-.06 and j[1][0][0]>T0+3*BAR else round(j[1][-1][2]),[]).append(i)
GROUND={v[0]:len(v) for k,v in LINES.items() if k!='okt'}
LOWS={i for v in LINES.values() for i in v};XO=butter(4,150,'high',fs=SR,output='sos')
def share(i,y):
    if i not in LOWS: return y
    hi=sosfiltfilt(XO,y);return hi+(y-hi)*np.sqrt(GROUND[i])*1.55 if i in GROUND else hi
def job(i): j=J[i];return i,person(j[0],j[1],T,j[2],j[3],j[4],size=j[5]*.55,form=(-9. if j[0][0]=='f' else -7.),cents=13.,press=.5,ground=i in GROUND).astype(np.float32)
if __name__=='__main__':
    t0=time.time();S=Gallery(T);G={}
    with Pool(2) as P:
        for i,y in P.imap_unordered(job,range(len(J))): S.put(share(i,y.astype(float)),0. if i in GROUND else J[i][6],J[i][7],J[i][8])
    print({k:len(v) for k,v in LINES.items()},len(J),'singers',round(time.time()-t0),'s');np.savez('/tmp/dry5.npz',d=S.dry.astype(np.float32),e=S.first().astype(np.float32))
