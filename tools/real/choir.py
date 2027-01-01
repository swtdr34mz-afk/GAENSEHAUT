from real import *
G=pickle.load(open('/home/claude/work/real/good2.pkl','rb'))
def info(r):
    x,m,lo,hi=tone(r);s=m[lo//480:hi//480];w=np.hanning(41);w/=w.sum();q=m-np.convolve(np.pad(m,20,'edge'),w,'valid');return float(np.std(q[max(10,lo//480-20):hi//480])*100),float(np.sqrt((x[lo:hi]**2).mean()))
for r in G:
    if True: r['vibc'],r['rms']=info(r)
PAN={}
def cast(key,wom,per=2,loud=1.,vow='ao',rng=None,lim=2.6,only=None):
    """who sings this key: every singer, `per` recordings each, the ones that fit best"""
    out=[]
    for s in sorted({r['s'] for r in G if r['wom']==wom}):
        if only and s not in only: continue
        C=[r for r in G if r['s']==s and r['wom']==wom and abs(r['k']-key)<=lim and r['vow'] in vow]
        def score(r):
            f={'forte':1,'vibrato':.9,'vibrado':.9,'slow_forte':.9,'messa':.6,'straight':.3,'slow_piano':.3,'pp':.1}.get(r['tech'],.3)
            return -abs(f-loud)*1.2-.16*abs(r['k']-key)+min(r['vibc'],28)/60*loud-max(0,r['vibc']-45)/90+(.25 if r['vow']=='a' else 0)+min(r['dur'],2)*.1
        C.sort(key=score,reverse=True);out+=C[:per]
    return out
def verb(y,t60=2.4,pre=.018,seed=3,dark=3200):
    rng=np.random.default_rng(seed);n=int(t60*1.3*SR);t=np.arange(n)/SR;h=rng.normal(size=(n,2));o=np.zeros((n,2))
    for lo,hi,f in((60,300,1.05),(300,900,1.),(900,2500,.8),(2500,5500,.55),(5500,12000,.3)):
        o+=sosfiltfilt(butter(2,[lo,hi],'band',fs=SR,output='sos'),h,axis=0)*np.exp(-6.9*t/(t60*f))[:,None]*(.5 if lo>=5500 else 1)
    o*=np.minimum(1,t/.03)[:,None];o/=np.sqrt((o**2).sum(0));o=np.vstack([np.zeros((int(pre*SR),2)),o]);return np.stack([fftconvolve(y[:,c],o[:,c]) for c in(0,1)],1)
def place(v,p,d,rng):
    """a place in the church: side, distance, a few first walls of its own"""
    y=np.zeros((len(v)+3000,2));g=(np.cos((p+1)*np.pi/4),np.sin((p+1)*np.pi/4))
    for c in(0,1): k=int((.0006*max(0,p if c==0 else -p)+d/343)*SR);y[k:k+len(v),c]+=v*g[c]
    for _ in range(5):
        k=int(rng.uniform(.008,.045)*SR);a=rng.uniform(.12,.28)
        for c in(0,1): kk=k+int(rng.uniform(0,.004)*SR);y[kk:kk+len(v),c]+=a*v*rng.choice((-1,1))
    return y
def melody(N,wom,per=2,loud=1.,seed=1,tail=3.,late=.03,cross=.16,slip=1.2,det=.05,wide=.6,vib=30,**kw):
    """N: (start, end, key); bound where the next begins before this one ends"""
    rng=np.random.default_rng(seed);T=N[-1][1]+tail;out=np.zeros((int(T*SR)+6000,2));seats={}
    for i,(a,b,k) in enumerate(N):
        bound=i>0 and a<=N[i-1][1]+.08;ends=i==len(N)-1 or N[i+1][0]>b+.08;C=cast(k,wom,per,loud,**kw)
        for j,r in enumerate(C):
            s=(r['s'],sum(1 for q in C[:j] if q['s']==r['s']))
            if s not in seats: seats[s]=(rng.uniform(-wide,wide),rng.uniform(0,2.5),rng.normal()*det)
            p,d,own=seats[s];t=tone(r);l=rng.uniform(0,late*(1 if bound else 1.6));st=a+l;en=b+rng.uniform(0,.05);rel=.28 if ends else cross*rng.uniform(.8,1.3);att=(cross*.5*rng.uniform(.7,1.3)) if bound else rng.uniform(.09,.2);n=int((en-st+rel)*SR)
            key=np.full(n//64+2,float(k))
            if bound: pk=N[i-1][2];iv=np.clip(pk-k,-slip,slip)*rng.uniform(.5,1);tt=np.arange(len(key))*64/SR;key=key+iv*np.exp(-(tt/.04)**1.5)
            else: tt=np.arange(len(key))*64/SR;key=key-rng.uniform(.1,.6)*np.exp(-tt/.05)
            v=sing(t,key,n,det=own+rng.normal()*.04,vib=vib,start=rng.uniform(t[2],t[3]-2000));tt=np.arange(n)/SR
            e=np.minimum(1,tt/att);e=np.sin(e*np.pi/2);q=((tt-(en-st))/rel).clip(0,1);e=e*np.cos(q*np.pi/2) if not ends else e*np.exp(-q*3)*(1-q)
            v=v*e*.05/r['rms']*10**(rng.normal()*1.2/20);y=place(v,p,d,rng);o=int(st*SR);y=y[:len(out)-o];out[o:o+len(y)]+=y
    return out/np.sqrt(len(C))
if __name__=='__main__':
    F=[(.2,1.49,69),(1.45,2.86,76),(2.82,4.2,72),(4.16,5.46,74),(5.42,6.76,71),(6.72,8.0,72),(7.96,9.35,69)]
    y=melody(F,1);w=verb(y)[:len(y)];z=y+.55*w;z*=.2/np.sqrt((z**2).mean())/2;sf.write('/tmp/real_f.wav',z,SR,subtype='FLOAT');print('women',np.abs(z).max())
    Wo=[(.25,1.44,55),(1.4,2.69,62),(2.65,3.98,58),(3.94,5.19,60),(5.15,6.4,57),(6.36,7.69,58),(7.65,8.9,55)]
    y=melody(Wo,0,vib=32);w=verb(y)[:len(y)];z=y+.55*w;z*=.2/np.sqrt((z**2).mean())/2;sf.write('/tmp/real_m.wav',z,SR,subtype='FLOAT');print('men',np.abs(z).max())
