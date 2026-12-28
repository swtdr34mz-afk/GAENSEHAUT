"""The choir, second way: every singer keeps his own recorded life (vibrato, unrest), begins and binds like real singers did"""
import pickle,numpy as np,numba as nb
from scipy.signal import fftconvolve,butter,sosfilt
from bank import SR,HF,TAB,minphase,curve
from choir import BY,SOFT,LOUD,smo,slow,shift,hall as _h
MOV=pickle.load(open('moves.pkl','rb'))
@nb.njit(cache=True,fastmath=True)
def excite(x,dev,P,k0,K,g,T,rnd,xf,a0):
    """read the level tone and give it its own wobble back; at the end go on somewhere else in the same tone, in step"""
    n=len(K);N=len(x);M=len(dev);o=np.zeros(n);pos=a0;alt=-1.;u=0.;c=0;last=N-14.
    def rd(p):
        k=int(p);f=(p-k)*512;j=int(f);w=f-j;s=0.
        if k<12 or k>=N-13: return 0.
        for t in range(24): s+=x[k+t-11]*((1-w)*T[j,t]+w*T[min(j+1,512),t])
        return s
    def dv(p):
        q=p/48.;i=int(q);f=q-i
        if i<0: return dev[0]
        if i>=M-1: return dev[M-1]
        return dev[i]*(1-f)+dev[i+1]*f
    r=1.
    for i in range(n):
        if alt<0 and pos>last-xf*1.35-4:
            span=max(1.,last-14-2.4*xf);m=round((14+rnd[c%len(rnd)]*span*.45-pos)/P);c+=1;q=pos+m*P
            while q<14: q+=P
            alt=q;u=0.
        if alt>=0:
            u+=1./xf;w=u*u*(3-2*u);d=(1-w)*dv(pos)+w*dv(alt);r=2**((K[i]+g*d-k0)/12);b=1-w;s=(b*rd(pos)+w*rd(alt))/np.sqrt(b*b+w*w+2*.6*b*w);alt+=r;pos+=r
            if u>=1: pos=alt;alt=-1.
        else: r=2**((K[i]+g*dv(pos)-k0)/12);s=rd(pos);pos+=r
        o[i]=s
    return o
def mouth(s,v,d,k,rng):
    """the mouth of one or two real tones, not an average of all"""
    q=[o for o in BY[s] if o['vow']==v and o['dur']>.6] or [o for o in BY[s] if o['vow']==v]
    w=np.array([np.exp(-abs(o['k']-k)/1.8)*(1. if (o['tech'] in SOFT)==(d==0) and (o['tech'] in LOUD)==(d==1) else .10)*rng.random()**2 for o in q]);w[w<np.sort(w)[-min(3,len(w))]]=0;w/=w.sum()
    return (w[:,None]*np.array([o['n'] for o in q])).sum(0)
X=np.log2(HF)
AIR=np.interp(X,np.log2([3400,4600,6000,8500,12000]),[0,4,7,2,1])
def filters(s,k,size,rng,form):
    F=[];wom=s.startswith('f')
    for d in(0,1):
        E={v:mouth(s,v,d,k,rng) for v in 'uoa'};hum=E['u']-np.interp(X,np.log2([200,450,900,2000,5000]),[0,6,13,16,18])
        A=.5*(E['o']+E['a']);L=[hum,E['u'],.5*(E['u']+E['o']),E['o'],.65*E['o']+.35*E['a'],A]
        for e in L: e=shift(e,size)+AIR*(1. if d else .0)+(form if d else form-7.)*np.exp(-((X-np.log2(2800))/.26)**2)-3.*np.exp(-((X-np.log2(1950))/.22)**2)-3.*np.exp(-((X-np.log2(1150))/.40)**2)-(0 if wom else 1.5)*np.exp(-((X-np.log2(720))/.25)**2);e=e if d else e-np.interp(X,np.log2([520,800,3000,4200]),[0,4.5,5.5,10]);e=e-10*np.log10((10**(e/10)).sum());F.append(minphase(curve(np.maximum(e,-85))))
    return F
def move(wom,iv,d,rng):
    T=MOV[wom][0];c=[abs(t[0]-iv)*(1 if t[0]*iv>0 else 9)+abs(np.log2(t[3]/max(d,.3)))*.7+1.5*rng.random() for t in T];return T[int(np.argmin(c))]
def person(s,notes,T,open_,dyn,seed,size=0.,late=.024,cents=10.,form=1.,bloom=4.,vib=.68,binding=1.):
    rng=np.random.default_rng(seed);n=int(T*SR);t=np.arange(n)/SR;y=np.zeros(n);wom=int(s.startswith('f'))
    me=rng.normal()*late;own=rng.normal()*cents/100;N=[]
    for a,b,k,bd in notes: N.append(dict(a=max(.02,a+me+abs(rng.normal())*late*(.5 if bd else 1.)),b=b,k=k,bd=bd))
    for i,q in enumerate(N): q['b']=N[i+1]['a'] if i+1<len(N) and N[i+1]['bd'] else q['b']+rng.normal()*.05+.02
    wander=.05*slow(rng,n,.9,1.);i=0
    R=[o for o in BY[s] if len(o['z'])>.75*SR and o['clear']>.93]
    while i<len(N):
        j=i+1
        while j<len(N) and N[j]['bd']: j+=1
        G=N[i:j];a,b=G[0]['a'],G[-1]['b'];i0=int(max(0,a-.05)*SR);i1=min(n,int((b+.5)*SR));tt=t[i0:i1];K=np.full(len(tt),float(G[0]['k']));A=np.zeros(len(tt))     # A in dB
        B=MOV[wom][1][rng.integers(len(MOV[wom][1]))];fr=(tt-a)/.01;ed=np.clip(1-(fr-45)/30,0,1);K+=np.interp(fr,np.arange(90),B[0],left=B[0][0])*.8*ed
        on=np.interp(fr*1.25,np.arange(90),B[1],left=-60);on=on*np.clip(1-(fr-60)/30,0,1);A+=np.where(fr<0,-60,on)
        for m,q in enumerate(G):
            d=q['b']-q['a'];u=np.clip((tt-q['a'])/max(d,.4),0,1);bl=bloom*(1. if not q['bd'] else .30)*min(1.3,.5+d/2);A-=bl*np.exp(-np.clip(tt-q['a'],0,99)/(.30+.25*rng.random()))*(tt>=q['a'])*(1 if not q['bd'] else np.clip((tt-q['a'])/.1,0,1))
            if m:
                iv=q['k']-G[m-1]['k'];M=move(wom,iv,d,rng);f=(tt-q['a'])/.01+35;w=smo((f-14)/9)*(1-smo((f-56)/14));h=np.where(f<35,0.,1.);C=np.interp(f,np.arange(90),M[1],left=0,right=1);sm=smo((f-24)/22);K+=iv*(w*C*binding+(1-w*binding)*np.where((f>14)&(f<70),sm,h));A+=np.interp(f,np.arange(90),M[2],left=0,right=0)*w*.9
        K-=.3*smo((tt-b)/.3);K+=own+wander[i0:i1];A+=slow(rng,len(tt),.45,.8);amp=10**(A/20)*(1-smo((tt-b+.04)/(.20+.12*rng.random())))
        out=np.zeros(len(tt));cur=None;edges=[]
        for m,q in enumerate(G):
            if cur is None or abs(q['k']-cur['k'])>3.1:
                c=[abs(o['k']-q['k'])*(1. if o['k']>=q['k'] else 1.35)+rng.random()*2.2-.6*min(o['dur'],2.2)+(3.5*max(0,o['vib']-.22)*max(1,abs(o['k']-q['k'])/3)) for o in R];cur=R[int(np.argmin(c))];edges.append((q['a'],cur))
        for m,(ea,o) in enumerate(edges):
            s0=0 if m==0 else max(0,int((ea-.02)*SR)-i0);s1=len(tt) if m+1==len(edges) else min(len(tt),int((edges[m+1][0]+.08)*SR)-i0)
            if s1-s0<500: continue
            z=excite(o['z'].astype(float),np.clip(o['dev'],-1,1).astype(float),SR/(440*2**((o['k']-69)/12)),float(o['k']),K[s0:s1],vib,TAB,rng.random(64),float(int(.13*SR)),14+rng.random()*len(o['z'])*.25)
            g=np.ones(len(z));f=int(.10*SR)
            if m: g[:f]*=np.sin(np.linspace(0,np.pi/2,f))[:len(g)]
            if m+1<len(edges): g[-f:]*=np.cos(np.linspace(0,np.pi/2,f))
            out[s0:s1]+=z*g
        F=filters(s,np.mean([q['k'] for q in G]),size,rng,form);op=np.clip(open_(tt)+.05*slow(rng,len(tt),1.,1.),0,1)*5;dy=np.clip(dyn(tt)+.05*slow(rng,len(tt),.8,1.),0,1);dy_=dy*np.clip(1+np.clip(A,-12,0)/14,0,1)
        z=np.zeros(len(tt));x=out*amp
        for e in range(2):
            wd=dy_**1.8 if e else 1-dy_**1.8
            for m in range(6):
                w=np.clip(1-abs(op-m),0,1)*wd
                if w.max()>1e-3: z+=w*fftconvolve(x,F[e*6+m])[:len(x)]
        z*=10**((dy-1)*11/20);y[i0:i1]+=z;i=j
    return y
def hall(t60,seed,pre=.018,rise=.05,com=.12):
    r=np.random.default_rng(seed);rc=np.random.default_rng(777+seed);n=int((t60*1.2+.3)*SR);o=np.zeros((n,2));t=np.arange(n)/SR
    for f0,f1,d,g in((0,160,.95,.8),(160,500,1.08,1.),(500,1400,1.,1.),(1400,3000,.86,.95),(3000,6000,.66,.85),(6000,15000,.42,.7)):
        cm=rc.normal(size=n)
        for c in range(2):
            x=np.sqrt(com)*cm+np.sqrt(1-com)*r.normal(size=n)
            if f0: x=sosfilt(butter(2,f0,'high',fs=SR,output='sos'),x)
            x=sosfilt(butter(2,f1,fs=SR,output='sos'),x);o[:,c]+=g*x*10**(-3*t/(t60*d))
    o*=np.clip((t-pre)/rise,0,1)[:,None]**1.1;e=np.zeros((n,2))
    for i in range(26):
        q=.008+.07*r.random()**1.1;s=r.choice((-1,1));a=(.011/(q+.004))**.7;p=r.random()
        for c in range(2): e[int((q+.0009*r.random())*SR),c]+=s*a*(p if c else 1-p)**.5
    e=sosfilt(butter(1,6500,fs=SR,output='sos'),e,axis=0);return o/np.sqrt((o**2).sum()/2)+.55*e/np.sqrt((e**2).sum()/2)
class Stage:
    def __init__(s,T,t60=2.6): s.n=int(T*SR);s.dry=np.zeros((s.n,2));s.send=[np.zeros(s.n) for _ in range(4)];s.H=[hall(t60,21+i) for i in range(4)]
    def put(s,y,pan,far,gain=1.):
        y=y[:s.n]*gain;l,r=np.cos((pan+1)*np.pi/4),np.sin((pan+1)*np.pi/4);it=int(abs(pan)*.00022*SR);dl=int((.001+.012*far)*SR);air=sosfilt(butter(1,15000-6000*far,fs=SR,output='sos'),y)
        for c,g in((0,l),(1,r)): k=dl+(it if (pan>0)==(c==0) else 0);s.dry[k:,c]+=air[:s.n-k]*g*(1-.4*far)*1.3
        p=(pan+1)*1.5;i=min(2,int(p));u=p-i;s.send[i]+=y*(1-u);s.send[i+1]+=y*u
    def mix(s,wet):
        w=np.zeros((s.n,2));hp=butter(1,80,'high',fs=SR,output='sos');W=wet(np.arange(s.n)/SR)
        for q,h in zip(s.send,s.H):
            x=sosfilt(hp,q)*W
            for c in range(2): w[:,c]+=fftconvolve(x,h[:,c])[:s.n]
        return s.dry,w
