from human import *
CH=np.load('/tmp/church.npy');WOM=sorted({r['s'] for r in G if r['wom']});MEN=sorted({r['s'] for r in G if not r['wom']})
# a click or a yodel in the step itself: not that one
for t in MV:
    if 'snap' not in t:
        mv=move(t);y=np.abs(sosfiltfilt(butter(4,5000,'high',fs=SR,output='sos'),mv['x'][24000-9600:24000+9600]));q=y[:len(y)//96*96].reshape(-1,96).max(1);t['snap']=float(20*np.log10(q[60:140].max()/(np.median(q)+1e-6)))
pickle.dump(MV,open('moves3.pkl','wb'))
def eq(x,f0,g,q=None,hi=True):
    """one wide bell or shelf"""
    A=10**(g/40);w=2*np.pi*f0/SR;c,si=np.cos(w),np.sin(w)
    if q: al=si/(2*q);b=[1+al*A,-2*c,1-al*A];a=[1+al/A,-2*c,1-al/A]
    else:
        al=si/2*np.sqrt(2);r=2*np.sqrt(A)*al;z=1 if hi else -1;b=[A*((A+1)+z*(A-1)*c+r),-2*z*A*((A-1)+z*(A+1)*c),A*((A+1)+z*(A-1)*c-r)];a=[(A+1)-z*(A-1)*c+r,2*z*((A-1)-z*(A+1)*c),(A+1)-z*(A-1)*c-r]
    return sosfilt(np.array([[*(np.array(b)/a[0]),*(np.array(a)/a[0])]]),x,axis=0)
def can(s,wom,N):
    """does this person have real tones for the whole line?"""
    K=[r['k'] for r in G if r['s']==s and r['wom']==wom and r['hiss']<-28];return all(any(abs(q-k)<=3.1 for q in K) for _,_,k in N)
def choir(N,wom,n=None,rng=None,T=None,who=None,seat0=0,verbose=True,curve=None,**kw):
    who=[s for s in (who or (WOM if wom else MEN)) if can(s,wom,N)];n=n or 2*len(who);rng=rng or np.random.default_rng(1);T=T or N[-1][1]+1;out=np.zeros((int(T*SR)+CH.shape[2]+SR,2));st=[];base=0 if wom else 18
    for i in range(n):
        s=who[i%len(who)];y=person(N,s,wom,i>=len(who),rng,T,own=rng.normal()*.045,stat=st,**kw)*10**(rng.normal()*1./20);y=y if curve is None else y*10**(np.interp(np.arange(len(y))/SR,*curve)/20);c=CH[base+(i+seat0)%(18 if wom else 22)]
        for m in(0,1): z=fftconvolve(y,c[m]);out[:len(z),m]+=z[:len(out)]
    if verbose:
        print(' ',n,'people, different:',len(who))
        for k in('step','hold'): q=[v[1] for v in st if v[0]==k];print(' ',k,len(q),'fits',np.percentile(q,[2,10,50]).round(2) if q else '')
    out=eq(eq(out,3100,3.5,1.1),300,-2.5,hi=False) if wom else eq(eq(out,2800,4,1.),270,-5,hi=False)
    return eq(out,60,-12,hi=False)/np.sqrt(n)
F=[(.2,1.49,69),(1.45,2.86,76),(2.82,4.2,72),(4.16,5.46,74),(5.42,6.76,71),(6.72,8.0,72),(7.96,9.35,69)]
Wo=[(.25,1.44,55),(1.4,2.69,62),(2.65,3.98,58),(3.94,5.19,60),(5.15,6.4,57),(6.36,7.69,58),(7.65,8.9,55)]
if __name__=='__main__':
    for N,w,f in((F,1,'f'),(Wo,0,'m')):
        y=choir(N,w);y*=.1/np.sqrt((y[SR:8*SR]**2).mean());sf.write('/tmp/real_%s.wav'%f,y[:int(13*SR)],SR,subtype='FLOAT')
