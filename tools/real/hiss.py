"""how clean is a recording: what lies between the partials (moves and held ones), against the partials; and how wide its vibrato is"""
from human import *
G=pickle.load(open('/home/claude/work/real/good2.pkl','rb'))
from multiprocessing import Pool
def between(x,m):
    """frame by frame (43 ms), the partials follow the vibrato"""
    N=2048 if np.median(m)>57 else 4096;f=np.fft.rfftfreq(N*2,1/SR);o=[]
    for i in range(0,len(x)-N,N):
        k=np.median(m[i//480:(i+N)//480+1]);w=np.ptp(m[i//480:(i+N)//480+1])
        if w>1.3: continue
        f0=440*2**((k-69)/12);F=np.abs(np.fft.rfft(x[i:i+N]*np.blackman(N),N*2))**2;h=np.arange(1,9);p=sum(F[(f>f0*(q-.1))&(f<f0*(q+.1))].sum() for q in h);z=sum(F[(f>f0*(q+.4))&(f<f0*(q+.6))].sum() for q in h);o.append(10*np.log10(z/p+1e-9))
    return float(np.median(o)) if o else -24.
def g(r): h=held(r);return between(h['x'][h['lo']:h['hi']],h['m'][h['lo']//480:])
def v(t):
    mv=move(t);a=24000+6000;m=mv['m'][a//480:];return between(mv['x'][a:],m),float(100*np.std((m-smooth(m))[5:-8])) if len(m)>30 else 20.
if __name__=='__main__':
    with Pool(2) as P: A=P.map(g,G,16);B=P.map(v,MV,16)
    for r,q in zip(G,A): r['hiss']=q
    for t,q in zip(MV,B): t['hiss'],t['vibc']=q
    print('held',np.percentile(A,[5,25,50,75,95]).round(0),'moves',np.percentile([b[0] for b in B],[5,25,50,75,95]).round(0),'vib of moves',np.percentile([b[1] for b in B],[5,25,50,75,95]).round(0))
    pickle.dump(G,open('good3.pkl','wb'));pickle.dump(MV,open('moves3.pkl','wb'))
