"""the best held tones and the best steps of every singer, for the plugin: res/voices/{men,women}.ogg and voices.bin   (24 kHz; pack2.py OUTDIR)"""
from human import *
import struct
from scipy.signal import resample_poly
OUT=sys.argv[1] if len(sys.argv)>1 else '/home/claude/gaensehaut/res/voices';FS=24000
def fl(r): return {'forte':1,'vibrato':.9,'vibrado':.9,'slow_forte':.85,'messa':.6,'straight':.35,'slow_piano':.3,'pp':.1}.get(r['tech'],.3)
SING=[(0,s) for s in sorted({r['s'] for r in G if not r['wom']})]+[(1,s) for s in sorted({r['s'] for r in G if r['wom']})]
pick=[]
for wom,s in SING:
    R=[r for r in G if r['s']==s and r['wom']==wom and r['vow'] in 'ao'];anch=range(60,80,2) if wom else range(44,68,2);got=set()
    for loud in(.25,.9):
        for a in anch:
            def f(r): return -abs(fl(r)-loud)*1.1-.22*abs(r['k']-a)-max(0,r['hiss']+40)*.07-max(0,r['vibc']-45)/60-max(0,12-r['vibc'])/40*loud+min(r['dur'],2.2)*.35+(.2 if (r['vow']=='a')==(loud>.5) else 0)+(.25 if held(r)['first'] else 0)
            C=sorted([r for r in R if abs(r['k']-a)<=2.2],key=f,reverse=True)[:2 if loud>.5 else 1]
            for r in C: got.add((r['p'],r['a']))
    H=[r for r in R if (r['p'],r['a']) in got]
    M=[t for t in MV if t['s']==s and t['wom']==wom];gm=set()
    for iv in(-5,-4,-3,-2,-1,1,2,3,4,5):
        for a in((62,66,70,74) if wom else (47,51,55,59,63)):
            def g(t): return -abs(fl(t)-.75)*.5-.5*abs(t['iv']-iv)-.13*abs((t['k0']+t['k1'])/2-a)-max(0,t['hiss']+40)*.06-max(0,t['vibc']-45)/70-max(0,t.get('snap',0)-15)*.06+min(t['post'],.9)*.5+(.1 if t['vow']=='a' else 0)
            C=sorted([t for t in M if abs(t['iv']-iv)<=.6 and abs((t['k0']+t['k1'])/2-a)<=3.2],key=g,reverse=True)[:1]
            for t in C: gm.add((t['p'],t['j']))
    pick.append((wom,s,H,[t for t in M if (t['p'],t['j']) in gm]))
print('held',sum(len(p[2]) for p in pick),'steps',sum(len(p[3]) for p in pick))
from scipy.ndimage import gaussian_filter1d
HP=butter(1,60,'high',fs=FS,output='sos');HS=butter(1,1500,'high',fs=FS,output='sos')
def even(y,r0,r1,lo,hi,step,how=.75):
    """a singer swells and sinks slowly while he records a scale: taken back by three quarters, as he is heard (so no tone stands out). The short dip of a step and the way a tone begins stay"""
    z=sosfiltfilt(HP,y);z=z+.58*sosfiltfilt(HS,z);e=np.sqrt(gaussian_filter1d(z*z,.085*FS)+1e-12);i=np.arange(len(y));t=r0+(r1-r0)*np.clip((i-lo+960)/1920,0,1);g=(e/t)**-how
    if step: g=np.clip(g,.5,2); g[:max(0,lo-2400)]=g[max(0,lo-2400)]
    else: g/=np.median(g[lo:hi]);g*=1/np.sqrt((z[lo:hi]**2).mean());g=np.clip(g,g[lo:hi].mean()*.6,g[lo:hi].mean()*1.7);g[:lo]=g[lo]
    g[hi:]=g[hi-1];g=g/t if step else g;g=gaussian_filter1d(g,.015*FS);return y*g
pcm={0:[],1:[]};at={0:0,1:0};blob=b'';nr=0
for si,(wom,s,H,M) in enumerate(pick):
    for r,step in [(r,0) for r in H]+[(t,1) for t in M]:
        if step:
            mv=move(r);a,b=24000-int(.16*SR),min(len(mv['x']),24000+int(1.05*SR));x=mv['x'][a:b];m=mv['m'];c=24000-a;k0,k1=r['k0'],r['k1'];r0,r1=mv['r0'],mv['r1'];lo,hi=c//2,len(x)//2-240;on=0
        else:
            h=held(r);a=max(0,h['on']-1200) if h['first'] else max(0,h['lo']-7200);b=min(len(h['x']),h['hi']+480);x=h['x'][a:b];m=h['m'];k0=k1=float(np.median(h['m'][h['lo']//480:h['hi']//480]));r0=r1=1.;lo,hi=(h['lo']-a)//2,(h['hi']-a)//2;on=1 if h['first'] else 0
        x=sosfiltfilt(butter(2,130 if wom else 62,'high',fs=SR,output='sos'),x);y=resample_poly(np.pad(x,(0,960)),1,2)[:len(x)//2];nf=len(y)//240+2;c=np.interp((a+np.arange(nf)*480)/480,np.arange(len(m)),m)-k0;y=even(y,r0,r1,lo,hi,step);r0=r1=1.;pk=np.abs(y).max();sc=.9/pk
        w=wom;blob+=struct.pack('<BBBBffffffiiiii',si,step,on,int(round(100*fl(r)))|(128 if r['vow']=='o' else 0),k0,k1,r0*sc,r1*sc,min(99.,r['vibc']),sc,at[w],len(y),lo,hi,nf)+np.clip(np.round(c*1000/4),-32000,32000).astype('<i2').tobytes();nr+=1      # pitch in 4 thousandths of a semitone
        pcm[w]+=[y*sc,np.zeros(64)];at[w]+=len(y)+64
os.makedirs(OUT,exist_ok=True);open(OUT+'/voices.bin','wb').write(b'GHV2'+struct.pack('<ii',len(pick),nr)+bytes([p[0] for p in pick])+blob)
for w,n in((0,'men'),(1,'women')):
    x=np.concatenate(pcm[w]).astype('f4');sf.write('/tmp/%s.wav'%n,x,FS);os.system('oggenc -Q -q 7 -o %s/%s.ogg /tmp/%s.wav || ffmpeg -y -loglevel error -i /tmp/%s.wav -c:a libvorbis -q:a 7 %s/%s.ogg'%(OUT,n,n,n,OUT,n));print(n,'%.0f s'%(len(x)/FS),os.path.getsize('%s/%s.ogg'%(OUT,n))//1000,'kB')
print('table',os.path.getsize(OUT+'/voices.bin')//1000,'kB',nr,'pieces')
