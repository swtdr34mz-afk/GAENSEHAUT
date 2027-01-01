"""where in the untouched recordings somebody really goes from one tone to the next without letting go"""
import pickle,sys,os,numpy as np,collections
sys.path.insert(0,'/home/claude/work/v')
from scan_notesf import load,pitch
from multiprocessing import Pool
SR=48000;V='/home/claude/work/v/'
def work(a):
    d,p,N,wom=a;x=load(V+d+p);m,c=pitch(x,*((140,1150,2048) if wom else (70,700,4096)));e=20*np.log10(np.sqrt(np.convolve(x*x,np.hanning(1441)/720,'same'))[::480][:len(m)]+1e-7);T=[];N=sorted(N,key=lambda q:q['a'])
    for q,r in zip(N,N[1:]):
        iv=r['k']-q['k'];g=(r['a']-q['b'])/SR
        if not(-.05<g<.35 and .6<abs(iv)<13 and q['dur']>.2 and r['dur']>.4): continue
        i0,i1=max(0,q['b']//480-25),min(len(m),r['a']//480+35);y=(m[i0:i1]-q['k'])/iv;ok=c[i0:i1]>.5
        if ok.mean()<.85 or y.min()<-1.2/abs(iv)-.3 or y.max()>1.3+1.2/abs(iv): continue
        y=np.interp(np.arange(len(y)),np.where(ok)[0],y[ok]);z=np.where((y[:-1]<.5)&(y[1:]>=.5))[0]
        if not len(z): continue
        j=i0+z[len(z)//2]
        if j-25<0 or j+45>len(m): continue
        L=e[j-25:j+45];dip=L[10:45].min()-min(np.median(L[:10]),np.median(L[-15:]));C=(m[j-25:j+45]-q['k'])/iv;lo=np.where(C[:25]<.15)[0];hi=np.where(C[25:]>.85)[0]
        if not len(lo) or not len(hi): continue
        w=(hi[0]+25-lo[-1])*10
        T.append(dict(s=q['s'],wom=wom,p=d+p,j=j*480,k0=q['k'],k1=r['k'],iv=iv,pre=min(q['dur'],(j*480-q['a'])/SR),post=(r['b']-j*480)/SR,dip=float(dip),ms=w,clear=float(c[j-5:j+6].min()),vow=q['vow'],tech=q['tech'],ctx=q['ctx']))
    return T
if __name__=='__main__':
    O=[]
    for w,f,d in((0,'notes.pkl','raw/'),(1,'notesf.pkl','rawf/')):
        by={}
        for r in pickle.load(open(V+f,'rb')):
            if r['ctx'] in('scales','arpeggios') and r['vow'] in 'ao': by.setdefault(r['p'],[]).append(r)
        with Pool(2) as P: O+=[t for R in P.map(work,[(d,p,N,w) for p,N in by.items()],6) for t in R]
    pickle.dump(O,open('moves2.pkl','wb'))
    for w in(1,0):
        T=[t for t in O if t['wom']==w];print('women' if w else 'men',len(T),'how long ms',np.percentile([t['ms'] for t in T],[10,50,90]),'dip',np.percentile([t['dip'] for t in T],[10,50,90]).round(1))
        good=[t for t in T if t['dip']>-9 and t['ms']<=170 and t['post']>.45];print(' good',len(good),sorted(collections.Counter(int(round(t['iv'])) for t in good).items()))
        print(' singers by interval',{i:len({t['s'] for t in good if round(t['iv'])==i}) for i in(-5,-4,-3,-2,-1,1,2,3,4,5)})
        print(' by tech',collections.Counter(t['tech'] for t in good))
