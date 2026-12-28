"""How real people begin a tone and go from one to the next: pitch and strength, taken from the slow scales"""
import pickle,sys,numpy as np
from multiprocessing import Pool
import scan,importlib
SR=48000;HOP=480
def work(a):
    d,p,N,wom=a;x=scan.load(d+p);m,c=(scan.pitch(x,140,1150,2048) if wom else scan.pitch(x));e=20*np.log10(np.sqrt(np.convolve(x*x,np.hanning(1441)/720,'same'))[::HOP][:len(m)]+1e-7);T=[];S=[]
    N=sorted(N,key=lambda q:q['a'])
    for q,r in zip(N,N[1:]):
        g=(r['a']-q['b'])/SR;iv=r['k']-q['k']
        if not(-.02<g<.30 and .7<abs(iv)<7.6 and q['dur']>.35 and r['dur']>.45): continue
        i0,i1=q['b']//HOP-30,r['a']//HOP+45
        if i0<0 or i1>len(m): continue
        y=(m[i0:i1]-q['k'])/iv;ok=c[i0:i1]>.55
        if ok.mean()<.93 or y.min()<-.9 or y.max()>1.9: continue
        y=np.interp(np.arange(len(y)),np.where(ok)[0],y[ok]);y=np.convolve(np.pad(y,2,'edge'),[.1,.25,.3,.25,.1],'valid');z=np.where((y[:-1]<.5)&(y[1:]>=.5))[0]
        if len(z)!=1: continue
        j=i0+z[0]
        if j-35<0 or j+55>len(m): continue
        C=(m[j-35:j+55]-q['k'])/iv;okk=c[j-35:j+55]>.5;C=np.interp(np.arange(90),np.where(okk)[0],C[okk]);L=e[j-35:j+55];L=L-np.interp(np.arange(90),[0,89],[np.median(L[:12]),np.median(L[-20:])])
        if L.min()<-16: continue
        T.append((iv,C.astype(np.float32),np.clip(L,-14,3).astype(np.float32),r['dur']))
    if N and N[0]['dur']>.7:
        q=N[0];j=q['a']//HOP;thr=np.median(e[j:j+60])-22;b=j
        while b>0 and e[b]>thr and j-b<40: b-=1
        if b>5 and b+90<len(m) and e[max(0,b-8)]<thr:
            P=np.where(c[b:b+90]>.6,m[b:b+90]-q['k'],np.nan);P=np.interp(np.arange(90),np.where(~np.isnan(P))[0],P[~np.isnan(P)]) if (~np.isnan(P)).sum()>40 else None
            if P is not None and abs(P).max()<4: L=e[b:b+90]-np.median(e[j+25:j+70]);S.append((P.astype(np.float32),np.clip(L,-40,3).astype(np.float32)))
    return T,S
if __name__=='__main__':
    O={}
    for w,f,d in((0,'notes.pkl','raw/'),(1,'notesf.pkl','rawf/')):
        by={}
        for r in pickle.load(open(f,'rb')):
            if r['tech'] in('slow_forte','slow_piano','straight','vibrato','vibrado'): by.setdefault(r['p'],[]).append(r)
        with Pool(2) as P: R=P.map(work,[(d,p,N,w) for p,N in by.items()],8)
        O[w]=([t for r in R for t in r[0]],[s for r in R for s in r[1]]);T=O[w][0];print('women' if w else 'men',len(T),'changes',len(O[w][1]),'beginnings; up',sum(t[0]>0 for t in T))
        Cm=np.median([t[1] for t in T],0);w9=[np.argmax(t[1]>.9)-np.argmax(t[1]>.1) for t in T];print(' duration 10-90 %',np.percentile(w9,[10,50,90])*10,'ms; dip',np.percentile([t[2][20:50].min() for t in T],[10,50,90]).round(1));print(' beginning: pitch',np.median([s[0][:40:5] for s in O[w][1]],0).round(2),'level',np.median([s[1][::8] for s in O[w][1]],0).round(0))
    pickle.dump(O,open('moves.pkl','wb'))
