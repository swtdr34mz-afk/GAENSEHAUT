import glob,numpy as np,scan,pickle
from multiprocessing import Pool
SR=48000;H=240
def work(p):
    x=scan.load(p);w='female' in p;e=20*np.log10(np.sqrt(np.convolve(x*x,np.hanning(961)/480,'same'))[::H]+1e-6);n=len(e);top=np.percentile(e,95);m,c=(scan.pitch(x,140,1150,2048) if w else scan.pitch(x))
    i=0;N=[]                       # a tone = a hill between two valleys at least 8 dB deep on both sides
    pk=None;lo=e[0];li=0;state=0;hi=-99;hi_i=0
    V=[];P=[]
    for i in range(n):
        if state==0:
            if e[i]<lo: lo=e[i];li=i
            if e[i]>lo+8 and e[i]>top-22: state=1;hi=e[i];hi_i=i;V.append((li,lo))
        else:
            if e[i]>hi: hi=e[i];hi_i=i
            if e[i]<hi-8: P.append((hi_i,hi));state=0;lo=e[i];li=i
    if state==0: V.append((li,lo))
    R=[]
    for q in range(min(len(P),len(V)-1)):
        (a,ea),(h,eh),(b,eb)=V[q],P[q],V[q+1];s=e[a:b+1];r1=a+np.argmax(s>eh-20) if ea<eh-20 else a;r2=a+np.argmax(s>eh-3);o=np.where(s>eh-6)[0];k0=r2*H//480;kk=m[k0:max(k0+3,(a+o[-1])*H//480)];cc=c[k0:max(k0+3,(a+o[-1])*H//480)]
        R.append(dict(p=p,a=a*H,b=b*H,pk=h*H,depth0=eh-ea,depth1=eh-eb,rise=(r2-r1)*5,len6=(o[-1]-o[0])*5,k=float(np.median(kk)) if len(kk) else 0,kd=float(np.std(kk)) if len(kk) else 9,c=float(np.median(cc)) if len(cc) else 0,e=eh,top=top))
    return R
if __name__=='__main__':
    F=sorted(glob.glob('rawq/FULL/**/*.wav',recursive=True))
    with Pool(2) as P: R=[r for q in P.map(work,F,8) for r in q]
    pickle.dump(R,open('quick.pkl','wb'));print(len(F),len(R))
    for w in('/male','/female'):
        for t in('fast_forte','fast_piano'):
            q=[r for r in R if w in r['p'] and t in r['p']];g=[r for r in q if r['depth0']>14 and r['depth1']>14 and r['c']>.6 and r['kd']<.5]
            f=lambda k,z:np.percentile([r[k] for r in z],[10,50,90]).round(0) if z else None
            print(w,t,len(q),'good',len(g),'rise',f('rise',g),'len6',f('len6',g),'depth',f('depth1',q),'keys',f('k',g));by={}
            for r in g: s=r['p'].split('/')[2];by.setdefault(s,[]).append(r)
            print('   ',{s:(len(v),int(np.median([r['len6'] for r in v]))) for s,v in sorted(by.items())})
