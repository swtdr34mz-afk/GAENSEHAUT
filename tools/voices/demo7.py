from short import *;import soundfile as sf,sys,time
from multiprocessing import Pool
B=60/84.;BAR=4*B;T0=17.2;BARS=10;END=T0+(BARS+1.2)*BAR;T=END+4.5
low=['male8','male4','male10','male1','male5','male6'];ten=['male11','male2','male7','male3','male6','male1'];wom=['female%d'%i for i in range(1,10)]
J=[]                                                      # kind, singer, notes, open, dyn, size, pan, far, gain, seed
def group(kind,names,notes,o,d,size,width,far,gain,seed,start=None):
    for i,s in enumerate(names):
        r=np.random.default_rng(seed*10+i);nn=[q for q in notes if start is None or q[0]>=T0+start[i%len(start)]*BAR-.02]
        if nn: J.append((kind,s,nn,o,d,size+.075*r.normal(),width*((i+.5)/len(names)*2-1)*(1 if seed%2 else -1),float(np.clip(far+.25*r.normal(),0,1)),gain*10**(r.normal()*1.2/20),seed*100+i))
one=lambda ks,t0,st,ln=230:[(t0+i*1.5*B,ln,k,s) for i,(k,s) in enumerate(zip(ks,st))]
op=lambda t:.66
# part 1: single short tones, men and then women; after that a few bound ones
group('s',low*2,one([50,45,38],.4,[.45,.55,.62]),op,None,-.055,.70,.35,1.75,3)
group('s',(ten+low[3:])*1,one([53,57,62],.4+4.5*B,[.45,.58,.72]),op,None,-.02,.8,.45,1.25,4)
group('s',wom,one([69,74,77],.4+9*B,[.45,.58,.70],235),op,None,-.03,.8,.6,.62,5)
x=.4+13.8*B;L=[(50,1.),(53,.8),(52,.8),(50,1.),(45,2.0)];PB=[]
for i,(k,d) in enumerate(L): PB.append((x,x+d,k,int(i>0)));x+=d
group('l',low*2,PB,lambda t:.6+0*np.atleast_1d(t),lambda t:np.interp(np.atleast_1d(t),[0,10,12,16],[.5,.5,.62,.45]),-.055,.70,.35,1.3,6)
# part 2: RITUAL. short men in 3-3-2, more of them every two bars, long women above
PAT=[[(0,1.),(3,.8),(6,.88)],[(0,1.),(3,.8),(6,.88),(7,.7)]];FILL=[(0,1.),(2,.8),(3,.75),(4,.9),(6,.9),(7,.95)]
CH=[0,0,0,0,0,1,2,3,0,0]                                  # Dm Bb Gm A
grow=lambda b:float(np.interp(b,[0,2,4,7,9],[.58,.64,.71,.82,.88]))
def rit(v,ln=230):
    o=[]
    for b in range(BARS-1):
        pat=FILL if b in(3,7) else PAT[b%2]
        for e,s in pat: o.append((T0+(b+e/8)*BAR,ln*(1.25 if e==0 else 1.),v[CH[b]],grow(b+e/8)*(.82+.18*s)))
    return o
opm=lambda t:float(np.interp((t-T0)/BAR,[0,4,8],[.50,.66,.80]))
V=dict(root=[38,46,43,45],sub=[38,34,31,33],l2=[45,50,50,52],l3=[53,53,55,57],l4=[57,58,58,61],l5=[62,62,62,64])
group('s',low+['male8','male4','male10'],rit(V['root']),opm,None,-.06,.35,.30,1.45,7)
group('s',['male8']*2,rit(V['sub']),opm,None,-.09,.15,.35,1.5,8,start=[5,5])
group('s',low+['male5'],rit(V['l2']),opm,None,-.04,.6,.4,.95,9,start=[2,2,2,3,3,4,4])
group('s',['male1','male6','male5','male11','male2','male3','male7'],rit(V['l3']),opm,None,-.02,.75,.45,.85,11,start=[2,2,3,3,4,4,4])
group('s',ten+['male3'],rit(V['l4']),opm,None,-.01,.85,.5,.72,13,start=[4])
group('s',ten,rit(V['l5']),opm,None,0.,.9,.55,.62,15,start=[4,4,5,5,6,6])
# the last chord, long
fin=T0+(BARS-1)*BAR;dl=lambda t:np.interp((np.atleast_1d(t)-fin)/BAR,[0,.5,1.4,2.2],[.80,.90,.72,.5]);ol=lambda t:.72+0*np.atleast_1d(t)
for names,k,sz,wd,fr,gn,sd in((low+['male8','male10'],38,-.06,.35,.3,1.45,21),(low,45,-.04,.6,.4,.95,22),(['male1','male6','male5','male11','male2','male3'],53,-.02,.75,.45,.75,23),(ten,57,-.01,.85,.5,.62,24),(ten,62,0.,.9,.55,.5,25)): group('l',names,[(fin,fin+1.9*BAR,k,0)],ol,dl,sz,wd,fr,gn,sd)
def bars(b0,s):
    o=[];a=T0+b0*BAR
    for k,d in s: o.append((a,a+d*B-(0),k,int(bool(o))));a+=d*B
    return o
br=lambda o,at:[(a,b-(.30 if i+1 in at else 0),k,0 if i in at else c) for i,(a,b,k,c) in enumerate(o)]
MEL=br(bars(4,[(69,3),(72,1),(74,3),(72,1),(70,2),(69,1),(67,1),(69,3),(73,1),(74,11.6)]),[4]);ALT=br(bars(4,[(65,4),(65,4),(62,4),(64,4),(65,11.6)]),[2]);ALT2=br(bars(4,[(62,4),(62,4),(58,4),(61,4),(62,11.6)]),[2])
dw=lambda t:np.interp((np.atleast_1d(t)-T0)/BAR,[4,5,6,8,9,11],[.42,.58,.62,.85,.9,.5]);ow=lambda t:np.interp((np.atleast_1d(t)-T0)/BAR,[4,8,10],[.42,.60,.62])
group('l',wom,MEL,ow,dw,-.03,.7,.62,.62,31);group('l',wom[::-1][:7],ALT,ow,dw,-.04,.95,.68,.48,32);group('l',wom[2:9],ALT2,ow,dw,-.04,.95,.7,.42,33)
from scipy.signal import sosfiltfilt
LINES={}
for i,j in enumerate(J):
    m=np.mean([q[2] for q in j[2]])
    if m<49.5: LINES.setdefault(j[-1]//100,[]).append(i)
GROUND={v[0]:len(v) for k,v in LINES.items() if k not in(8,9,22)};LOWS={i for v in LINES.values() for i in v};XO=butter(4,150,'high',fs=SR,output='sos')
def share(i,y):
    if i not in LOWS: return y
    hi=sosfiltfilt(XO,y);return hi+(y-hi)*np.sqrt(GROUND[i])*1.55 if i in GROUND else hi
def job(i):
    k,s,nn,o,d,size,pan,far,g,seed=J[i];f=-9. if s[0]=='f' else -7.
    return i,(shortline(s,nn,T,o,seed,size=size*.55,form=f,ground=i in GROUND) if k=='s' else person(s,nn,T,o,d,seed,size=size*.55,form=f,cents=13.,press=.4,ground=i in GROUND)).astype(np.float32)
if __name__=='__main__':
    t0=time.time();S=Gallery(T);W=Gallery(T)
    with Pool(2) as P:
        for i,y in P.imap_unordered(job,range(len(J))): (W if J[i][-1]//100 in(31,32,33) else S).put(share(i,y.astype(float)),0. if i in GROUND else J[i][6],J[i][7],J[i][8])
    print({k:len(v) for k,v in LINES.items()},len(J),'singers',round(time.time()-t0),'s');np.savez('/tmp/dry7.npz',d=S.dry.astype(np.float32),e=S.first().astype(np.float32),wd=W.dry.astype(np.float32),we=W.first().astype(np.float32))
