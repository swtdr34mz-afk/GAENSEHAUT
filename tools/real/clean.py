"""which cuts are what they seem: no wrong octave, no second tone, no noise, no wobble"""
from choir import *
G=pickle.load(open('/home/claude/work/real/good.pkl','rb'))
for r in G: r['vibc'],r['rms']=info(r)
def check(r):
    x,m,lo,hi=tone(r);s=x[lo:hi];k=np.median(m[lo//480:hi//480]);f0=440*2**((k-69)/12);N=1<<17;F=np.abs(np.fft.rfft(s*np.hanning(len(s)),N))**2;f=np.fft.rfftfreq(N,1/SR)
    def band(h): c=f0*h;j=(f>c*.965)&(f<c*1.035);return F[j].sum()
    on=sum(band(h) for h in range(1,7));off=sum(band(h-.5) for h in range(1,7));w=np.hanning(41);w/=w.sum();ms=np.convolve(np.pad(m,20,'edge'),w,'valid')[lo//480:hi//480]
    hp=F[(f>9000)].sum()/F.sum();return dict(off=10*np.log10(off/on+1e-9),sway=float(ms.std()*100),air=10*np.log10(hp+1e-12),real=float(k))
L=[]
for r in G: r.update(check(r));L.append(r)
a=np.array([[r['off'],r['sway'],r['vibc'],r['air']] for r in L]);print(np.percentile(a,[5,25,50,75,90,97],axis=0).round(1).tolist())
good=[r for r in L if r['off']<-14 and r['sway']<28 and abs(r['real']-r['k'])<.8 and r['vibc']<78]
print(len(L),len(good),[sum(1 for r in good if r['wom']==w) for w in(0,1)]);pickle.dump(good,open('good2.pkl','wb'))
