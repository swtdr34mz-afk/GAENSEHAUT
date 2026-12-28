"""Many single people. Each one has a voice (level residual of real recordings), a mouth (measured) and habits."""
import pickle,numpy as np,numba as nb
from scipy.signal import fftconvolve,butter,sosfilt,sosfiltfilt
from bank import SR,HF,TAB,minphase,curve
TY=dict(male1='bar',male2='ten',male3='ten',male4='bass',male5='bar',male6='bar',male7='ten',male8='bass',male9='ct',male10='bass',male11='ten')
SOFT=('pp','slow_piano');LOUD=('forte','slow_forte')
O=pickle.load(open('bank.pkl','rb'))+pickle.load(open('bankf.pkl','rb'));BY={}
for o in O:
    p=10**(o['e']/10);o['n']=o['e']-10*np.log10(p.sum());BY.setdefault(o['s'],[]).append(o)
def smo(u): u=np.clip(u,0,1);return u*u*(3-2*u)
def slow(rng,n,every,sd):
    m=int(n/SR/every)+6;p=rng.normal(size=m)*sd;t=np.arange(n)/SR/every+1;i=t.astype(int);u=t-i;a,b,c,d=p[i-1],p[i],p[i+1],p[i+2]
    return b+.5*u*(c-a+u*(2*a-5*b+4*c-d+u*(3*(b-c)+d-a)))
def mouth(s,v,d,k,width=5.):
    q=[o for o in BY[s] if o['vow']==v];w=np.array([np.exp(-abs(o['k']-k)/width)*(1. if (o['tech'] in SOFT)==(d==0) and (o['tech'] in LOUD)==(d==1) else .12)*min(1.5,o['dur']) for o in q])
    e=(w[:,None]*np.array([o['n'] for o in q])).sum(0)/w.sum();return e
def shift(e,octs): return np.interp(np.log2(HF)-octs,np.log2(HF),e)
@nb.njit(cache=True,fastmath=True)
def excite(x,P,rate,T,rnd,seg,xf,a0):
    """run through the recording at the wanted speed; after a while go on at another place of the same tone, in step"""
    n=len(rate);N=len(x);o=np.zeros(n);pos=a0;alt=-1.;u=0.;left=seg;c=0;last=N-14.;
    def rd(p):
        k=int(p);f=(p-k)*512;j=int(f);w=f-j;s=0.
        if k<12 or k>=N-13: return 0.
        for t in range(24): s+=x[k+t-11]*((1-w)*T[j,t]+w*T[min(j+1,512),t])
        return s
    for i in range(n):
        r=rate[i]
        if alt<0 and (left<=0 or pos>last-xf*r-4):
            span=max(1.,(last-14-2.2*xf*r));q=14+rnd[c%len(rnd)]*span*.75;c+=1
            m=round((q-pos)/P);q=pos+m*P
            if q<14: q+=P*np.ceil((14-q)/P)
            alt=q;u=0.;left=seg*(.6+.8*rnd[c%len(rnd)]);c+=1
        s=rd(pos)
        if alt>=0:
            u+=1./xf;w=u*u*(3-2*u);b=1-w;s=(b*s+w*rd(alt))/np.sqrt(b*b+w*w+2*.55*b*w);alt+=r
            if u>=1: pos=alt-r;alt=-1.
        o[i]=s;pos+=r;left-=1
    return o
NODES=('m','u','uo','o','oa','a')
def filters(s,k,size):
    F=[]
    for d in(0,1):
        E={v:mouth(s,v,d,k) for v in 'uoa'};hum=E['u']-np.interp(np.log2(HF),np.log2([200,450,900,2000,5000]),[0,7,17,25,30])
        L=[hum,E['u'],.5*(E['u']+E['o']),E['o'],.5*(E['o']+E['a']),E['a']]
        for e in L:
            e=shift(e,size);e=e-np.interp(np.log2(HF),np.log2([1700,2300,3300,5000,9000]),[0,6.5,7.5,7,11]);e=e-10*np.log10((10**(e/10)).sum());F.append(minphase(curve(np.maximum(e,-85))))
    return F
def person(s,notes,T,open_,dyn,seed,size=0.,vib=(26,5.4),late=.030,cents=7.,src=None,swell=1.):
    """notes: (start,end,key,bound). open_: 0 hum .. 1 ah, dyn 0..1 as functions of time"""
    rng=np.random.default_rng(seed);n=int(T*SR);t=np.arange(n)/SR;y=np.zeros(n);src=src or s
    me=rng.normal()*late;own=rng.normal()*cents/100;R=[o for o in BY[src] if len(o['z'])>.55*SR and o['clear']>.93];N=[]
    for a,b,k,bd in notes:
        d=b-a;N.append(dict(a=max(.02,a+me+abs(rng.normal())*late*(.4 if bd else .9)),b=b,k=k,bd=bd))
    for i,q in enumerate(N): q['b']=N[i+1]['a'] if i+1<len(N) and N[i+1]['bd'] else q['b']+rng.normal()*.045+.02
    vr=vib[1]*(1+.05*rng.normal())*(1+.05*slow(rng,n,.7,1.));vp=2*np.pi*np.cumsum(vr)/SR+rng.random()*6.28;depth=vib[0]*np.exp(.35*rng.normal())/100
    wander=.055*slow(rng,n,.55,1.)+.022*slow(rng,n,.12,1.)
    i=0
    while i<len(N):                                      # one breath: all bound tones
        j=i+1
        while j<len(N) and N[j]['bd']: j+=1
        G=N[i:j];a,b=G[0]['a'],G[-1]['b'];i0=int(a*SR);i1=min(n,int((b+.45)*SR));tt=t[i0:i1];K=np.full(len(tt),float(G[0]['k']));A=np.ones(len(tt));V=np.zeros(len(tt))
        for m,q in enumerate(G):
            d=q['b']-q['a']
            if m:
                p=G[m-1]['k'];iv=q['k']-p;w=(.10+.016*abs(iv))*(.75+.6*rng.random())*np.clip(d/.7,.5,1.2);u=smo((tt-(q['a']-.5*w))/w);K+=iv*u
                K+=np.sign(iv)*.10*rng.random()*np.exp(-((tt-q['a']-.6*w)/.06)**2);A*=1-(.10+.16*rng.random())*np.exp(-((tt-q['a'])/(.5*w+.02))**2)
            V=np.maximum(V,smo((tt-q['a']-(.28+.25*rng.random()))/(.35+.3*rng.random()))*np.where(tt<q['b']+.05,1,0)*min(1,d/1.1))
            A*=1+swell*.10*np.sin(np.pi*np.clip((tt-q['a'])/max(d,.3),0,1))
        sc=(.25+.55*rng.random());K-=sc*np.exp(-np.clip(tt-a,0,9)/(.045+.05*rng.random()));K-=.25*smo((tt-b)/.25)
        K+=own+wander[i0:i1]+depth*(.55+.6*dyn(tt))*V*np.sin(vp[i0:i1])
        A*=smo((tt-a)/((.13+.10*rng.random())*(1.6-.8*dyn(tt[:1])[0])))*(1-smo((tt-b+.03)/(.16+.10*rng.random())));A*=10**(slow(rng,len(tt),.35,.9)/20)
        # voice: change the recording when the pitch goes far
        out=np.zeros(len(tt));cur=None;edges=[];
        for m,q in enumerate(G):
            if cur is None or abs(q['k']-cur['k'])>3.6:
                c=[abs(o['k']-q['k'])*(1. if o['k']>=q['k'] else 1.25)+rng.random()*1.6-.5*min(o['dur'],2.5)-(.8 if o['tech'] in('straight','pp','forte') else 0) for o in R];cur=R[int(np.argmin(c))];edges.append((q['a'],cur))
        for m,(ea,o) in enumerate(edges):
            s0=0 if m==0 else max(0,int((ea-.05)*SR)-i0);s1=len(tt) if m+1==len(edges) else min(len(tt),int((edges[m+1][0]+.05)*SR)-i0)
            if s1-s0<500: continue
            P=SR/(440*2**((o['k']-69)/12));x=o['z'].astype(float);dv=o['dev'];jit=0
            rate=2**((K[s0:s1]-o['k'])/12)
            if o['vib']<.4: g=np.interp(np.arange(s1-s0)%max(1,2*(len(dv)*48)-96),np.r_[np.arange(len(dv))*48,(2*len(dv)-1-np.arange(len(dv)))*48],np.r_[dv,dv[::-1]]);rate*=2**(.45*np.clip(g,-.6,.6)/12)
            z=excite(x,P,rate,TAB,rng.random(64),.7*SR,float(int(.11*SR)),14+rng.random()*len(x)*.35)
            g=np.ones(len(z));f=int(.10*SR)
            if m: g[:f]*=np.sin(np.linspace(0,np.pi/2,f))[:len(g)]
            if m+1<len(edges): g[-f:]*=np.cos(np.linspace(0,np.pi/2,f))
            out[s0:s1]+=z*g
        # mouth
        kk=np.mean([q['k'] for q in G]);F=filters(s,kk,size);op=np.clip(open_(tt)+.05*slow(rng,len(tt),.8,1.),0,1)*5;dy=np.clip(dyn(tt)+.05*slow(rng,len(tt),.6,1.),0,1);dy_=dy*(.55+.45*smo((tt-a)/.30))
        z=np.zeros(len(tt));x=out*A
        for e in range(2):
            wd=dy_ if e else 1-dy_
            for m in range(6):
                w=np.clip(1-abs(op-m),0,1)*wd
                if w.max()>1e-3: z+=w*fftconvolve(x,F[e*6+m])[:len(x)]
        z*=10**((dy-1)*11/20);y[i0:i1]+=z;i=j
    return y
def hall(t60=3.4,seed=5,pre=.028,rise=.09):
    r=np.random.default_rng(seed);n=int((t60*1.2+.3)*SR);o=np.zeros((n,2));t=np.arange(n)/SR
    for c in range(2):
        for f0,f1,d,g in((0,160,.95,.8),(160,500,1.08,1.),(500,1400,1.,1.),(1400,3000,.78,.85),(3000,6000,.52,.6),(6000,14000,.30,.35)):
            x=r.normal(size=n)
            if f0: x=sosfilt(butter(2,f0,'high',fs=SR,output='sos'),x)
            x=sosfilt(butter(2,f1,fs=SR,output='sos'),x);o[:,c]+=g*x*10**(-3*t/(t60*d))
        o[:,c]*=np.clip((t-pre)/rise,0,1)**1.2
        e=np.zeros(n)
        for i in range(22): q=.011+.085*r.random()**1.1;e[int(q*SR)]+=r.choice((-1,1))*(.013/(q+.004))**.7
        o[:,c]/=np.sqrt((o[:,c]**2).sum());e=sosfilt(butter(1,4200,fs=SR,output='sos'),e);o[:,c]+=.45*e/np.sqrt((e**2).sum())
    return o
class Stage:
    """where they stand; every place has its own way through the room"""
    def __init__(s,T,t60=3.4): s.n=int(T*SR);s.dry=np.zeros((s.n,2));s.send=[np.zeros(s.n) for _ in range(4)];s.H=[hall(t60,11+i) for i in range(4)]
    def put(s,y,pan,far,rng,gain=1.):
        y=y[:s.n]*gain;l,r=np.cos((pan+1)*np.pi/4),np.sin((pan+1)*np.pi/4);it=int(abs(pan)*.00042*SR);dl=int((.002+.011*far)*SR)
        air=sosfilt(butter(1,9000-5200*far,fs=SR,output='sos'),y)
        for c,g in((0,l),(1,r)):
            k=dl+(it if (pan>0)==(c==0) else 0);s.dry[k:,c]+=air[:s.n-k]*g*(1-.45*far)*1.3
        p=(pan+1)*1.5;i=min(2,int(p));u=p-i;s.send[i]+=y*(1-u);s.send[i+1]+=y*u
    def mix(s,wet):
        w=np.zeros((s.n,2));hp=butter(1,95,'high',fs=SR,output='sos');W=wet(np.arange(s.n)/SR)
        for q,h in zip(s.send,s.H):
            x=sosfilt(hp,q)*W
            for c in range(2): w[:,c]+=fftconvolve(x,h[:,c])[:s.n]
        return s.dry,w
