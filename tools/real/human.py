"""a choir of people: everybody has ONE voice. He holds a tone (an untouched recording), really goes over to the next (a recording in which the same person sings this very step), and holds that one. Wherever one recording takes over from the other both are on the same pitch and in phase: never two tones in one throat"""
import pickle,sys,os,numpy as np,soundfile as sf
from scipy.signal import fftconvolve,butter,sosfiltfilt,sosfilt
sys.path.insert(0,'/home/claude/work/v');from scan_notesf import load,pitch
import real
SR=48000;V='/home/claude/work/v/';CD='/tmp/movecache';os.makedirs(CD,exist_ok=True)
G=pickle.load(open('/home/claude/work/real/good3.pkl','rb'));MV=pickle.load(open('/home/claude/work/real/moves3.pkl','rb'))
MV=[t for t in MV if t['dip']>-9 and t['ms']<=170 and t['post']>.42 and t['pre']>.2]
LP=butter(2,[90,3500],'band',fs=SR,output='sos')
def smooth(m,n=41): w=np.hanning(n);w/=w.sum();return np.convolve(np.pad(m,n//2,'edge'),w,'valid')
_t={};_m={}
def held(r):
    k=(r['p'],r['a'])
    if k not in _t:
        x,m,lo,hi=real.tone(r);x=np.asarray(x,float);rms=np.sqrt((x[lo:hi]**2).mean());ms=smooth(m);big=100*np.std((m-ms)[max(10,lo//480-20):hi//480])+1e-6
        e=np.sqrt(np.convolve(x*x,np.ones(960)/960,'same'));on=np.where(e[:lo]>.06*rms)[0];first=e[:1500].mean()<.05*rms and len(on)>0
        _t[k]=dict(x=x/rms,m=m,ms=ms,lo=lo,hi=hi,big=big,first=first,on=int(on[0]) if len(on) else 0)
    return _t[k]
def move(t):
    k=(t['p'],t['j'])
    if k not in _m:
        f='%s/%s_%d.npz'%(CD,t['p'].split('/')[-1][:-4],t['j'])
        if os.path.exists(f): z=np.load(f);x,m=z['x'],z['m']
        else:
            y=load(V+t['p']);a,b=t['j']-24000,t['j']+int((t['post']+.02)*SR);y=np.pad(y,(24000,2400))[a+24000:b+24000];m,c=pitch(y,*((140,1150,2048) if t['wom'] else (70,700,4096)));np.savez(f,x=y.astype('f4'),m=m);x=y
        x=np.asarray(x,float);r0=np.sqrt((x[24000-9600:24000-2400]**2).mean());r1=np.sqrt((x[24000+4800:24000+16000]**2).mean());_m[k]=dict(x=x/np.sqrt(r0*r1),m=m,r0=r0/np.sqrt(r0*r1),r1=r1/np.sqrt(r0*r1))
    return _m[k]
def read(x,a):
    i=a.astype(int).clip(1,len(x)-3);f=(a-i).clip(0,1);y0,y1,y2,y3=x[i-1],x[i],x[i+1],x[i+2];return y1+.5*f*(y2-y0+f*(2*y0-5*y1+4*y2-y3+f*(3*(y1-y2)+y3-y0)))
def runH(h,key,p,n,vib):
    """a held recording from place p on, n samples at key (a number)"""
    line=h['ms']*.8+.2*np.median(h['m'][h['lo']//480:h['hi']//480])+max(0,1-vib/h['big'])*(h['m']-h['ms']);P=np.zeros(n//64+2);L=h['hi']-h['lo'];X=1920
    for i in range(len(P)):
        P[i]=p;q=p
        while q>=h['hi']: q-=L
        p+=64*2**((key-line[min(len(line)-1,int(q/480))])/12)
    a=np.interp(np.arange(n),np.arange(len(P))*64,P);k=np.floor((a-h['lo'])/L).clip(0);q=a-k*L;o=read(h['x'],q);g=((q-(h['hi']-X))/X).clip(0,1)*(a>h['lo']);z=read(h['x'],np.maximum(q-L,1));g=g*g*(3-2*g);return o*(1-g)+z*g,P
def runM(t,mv,A,B,p,n,vib=28):
    """the real step: from place p on; its own pitch line, only moved to where it is needed"""
    s0,s1=A-t['k0'],B-t['k1'];P=np.zeros(n//64+2);m=mv['m'];tame=max(0,1-vib/max(1,t.get('vibc',20)))*(m-smooth(m,35))
    for i in range(len(P)): P[i]=p;w=np.clip((p-24000+1920)/3840,0,1);w=w*w*(3-2*w);c=min(len(m)-1,int(p/480));z=np.clip((p-24000-3600)/4800,0,1);p+=64*2**((s0+(s1-s0)*w-tame[c]*z)/12)
    return read(mv['x'],np.interp(np.arange(n),np.arange(len(P))*64,P)),P
def join(out,i,new,X):
    """new takes over at i: where it fits best to what is sung there (pitch and phase), for X samples both are the same voice"""
    a=out[i:i+X];R=len(new)-X
    fa=sosfiltfilt(LP,np.pad(a,(200,200)))[200:-200];fb=sosfiltfilt(LP,new[:min(len(new),X+R)]);cc=fftconvolve(fb,fa[::-1],'valid');en=np.sqrt(np.convolve(fb*fb,np.ones(X),'valid').clip(1e-9)*(fa@fa+1e-9));q=cc/en;return int(q.argmax()),float(q.max())
def best(c,f,n=1):
    c=sorted(c,key=f,reverse=True);return c[:n]
def person(N,s,wom,double,rng,T,vib=28,late=.022,loud=.8,own=0.,stat=None,stepdb=.35,mid=None):
    """one singer s sings the line N: (start, end, key) ... returns his one voice"""
    out=np.zeros(int(T*SR)+SR);side=1 if double else -1;mid=mid if mid is not None else np.median([k for _,_,k in N])
    pool=[r for r in G if r['s']==s and r['wom']==wom and r['vow'] in 'ao'];mine=[t for t in MV if t['s']==s and t['wom']==wom]
    def fl(r): return {'forte':1,'vibrato':.9,'vibrado':.9,'slow_forte':.85,'messa':.6,'straight':.35,'slow_piano':.3,'pp':.1}.get(r['tech'],.3)
    def pickH(k,first=False,n=1,want=None):
        c=[r for r in pool if abs(r['k']-k)<=3.2]
        def f(r): d=r['k']-k;return -abs(fl(r)-loud)-.13*abs(d)+.10*side*np.sign(d)*min(abs(d),1.5)+min(r['vibc'],30)/50-max(0,r['vibc']-45)/80+min(r['dur'],3)*.22+(.2 if r['vow']=='a' else 0)+(1.2 if first and held(r)['first'] else 0)-max(0,r['hiss']+38)*.06-(0 if want is None else abs(min(r['vibc'],45)-min(want,45))/40)+rng.uniform(0,.35)
        return best(c,f,n)
    def pickM(A,B,n=1):
        iv=B-A;c=[t for t in mine if np.sign(t['iv'])==np.sign(iv)]
        def f(t): return -.55*abs(t['iv']-iv)-.14*abs((A+B-t['k0']-t['k1'])/2)-.5*abs(fl(t)-loud)+.06*side*np.sign(t['k0']-A)+min(t['post'],1.)*.3-max(0,t['hiss']+38)*.05-max(0,t['vibc']-50)/80-max(0,t.get('snap',0)-16)*.05+(.15 if t['vow']=='a' else 0)+rng.uniform(0,.25)
        return best(c,f,n)
    end=0;last=None
    def gain(k): return 10**((stepdb*(k-mid))/20)
    for i,(a,b,k) in enumerate(N):
        bound=last is not None and a<=N[i-1][1]+.09;ends=i==len(N)-1 or N[i+1][0]>b+.09;kk=k+own+rng.normal()*.05;u=np.clip(rng.normal(late,late*.8),-.01,.08)
        stop=(b+.35 if ends else N[i+1][0]+.30);X=1680
        if bound and k==last: kk=lastk;t=None      # the same tone: he simply goes on
        elif bound:
            at=int((a+u+.035)*SR);A,B=lastk,kk     # at: where the pitch is half way
            i0=at-int(.075*SR);back=int(.055*SR);got=(-1,)
            for t in pickM(last,k,12):
                mv=move(t);rate=2**((A-t['k0'])/12);p0=24000-(.075*SR+back)*rate;y,_=runM(t,mv,A,B,p0,X+2*back,vib);l,q=join(out,i0,y,X)
                if q>got[0]: got=(q,t,mv,p0,l)
            q,t,mv,p0,l=got;n=int(min((t['post']-.03)/2**((B-t['k1'])/12)+.075,stop-i0/SR)*SR)+back;y,_=runM(t,mv,A,B,p0,n,vib);y=y[l:];lv=np.sqrt((out[i0:i0+X]**2).mean())/np.sqrt((y[:X]**2).mean()+1e-12);g1=gain(k)/mv['r1'];w=np.clip((np.arange(len(y))-2400)/4800,0,1);y=y*(lv*(1-w)+g1*w);f=np.minimum(1,np.arange(len(y))/X);f=f*f*(3-2*f)
            e=min(len(out),i0+len(y));out[i0:e]=out[i0:e]*(1-f[:e-i0])*(np.arange(e-i0)<X)+y[:e-i0]*f[:e-i0];out[e:]=0;end=e
            if stat is not None: stat.append(('step',q,t['iv']-(k-last)))
        else:
            r=pickH(k,True)[0];h=held(r);i0=int((a+u*1.5)*SR);p0=max(1,h['on']-1500) if h['first'] else h['lo'];y,_=runH(h,kk,p0,int(stop*SR)-i0,vib);f=np.minimum(1,np.arange(len(y))/(600 if h['first'] else 7000));y=y*f*gain(k);out[i0:i0+len(y)]=y[:len(out)-i0];out[i0+len(y):]=0;end=i0+len(y)
        # the recording of the step is over before the tone is: a held one of the same person takes over, in phase
        need=int(stop*SR)
        if end<need:
            i0=end-X-960;got=(-1,)
            for r in pickH(k,False,12,t['vibc'] if bound and t else None):
                h=held(r);p=rng.uniform(h['lo'],max(h['lo']+1,h['hi']-9600));y,_=runH(h,kk,p,X+13000,vib);l,q=join(out,i0,y,X)
                if q>got[0]: got=(q,h,p,l)
            q,h,p,l=got;y,_=runH(h,kk,p,need-i0+14400,vib);y=y[l:l+need-i0];lv=np.sqrt((out[i0:i0+X]**2).mean())/np.sqrt((y[:X]**2).mean()+1e-12);w=np.clip(np.arange(len(y))/14400,0,1);y=y*(lv*(1-w)+gain(k)*w);f=np.minimum(1,np.arange(len(y))/X);f=f*f*(3-2*f);e=i0+len(y);out[i0:e]=out[i0:e]*(1-f)*(np.arange(e-i0)<X)+y*f;end=e
            if stat is not None: stat.append(('hold',q,0))
        if ends: j=int((b+rng.uniform(0,.06))*SR);n=int(rng.uniform(.16,.30)*SR);f=np.cos(np.linspace(0,np.pi/2,n))**1.5;out[j:j+n]*=f;out[j+n:]=0
        last,lastk=k,kk
    return out
