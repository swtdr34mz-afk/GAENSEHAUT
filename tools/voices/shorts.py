"""How real singers sing a short tone: beginning, body and let-go, taken from the quickly sung takes (fast_forte, fast_piano)"""
import pickle,numpy as np,scan
from multiprocessing import Pool
SR=48000;HOP=480
def work(a):
    p,N=a;w='female' in p;x=scan.load(p);m,c=(scan.pitch(x,140,1150,2048) if w else scan.pitch(x));e=20*np.log10(np.sqrt(np.convolve(x*x,np.hanning(961)/480,'same'))[::HOP]+1e-7);O=[]
    for r in N:
        i=int(r['a']//HOP);pk=int(r['pk']//HOP);E=e[i:int(r['b']//HOP)+1];q=E-r['e'];s=int(np.argmax(q>-26)) if (q[:max(1,pk-i)]<-26).any() else 0;s=len(q[:pk-i])-1-int(np.argmax(q[:pk-i][::-1]<-26)) if (q[:max(1,pk-i)]<-26).any() else 0
        q=q[s:];j0=i+s;aft=np.where(q[pk-j0:]<-24)[0] if pk>j0 else [];l=(pk-j0+aft[0]) if len(aft) else len(q)
        if l<7 or l>60: continue
        q=q[:l+1];P=m[j0:j0+l+1]-r['k'];ok=c[j0:j0+l+1]>.5
        if ok.sum()<4: continue
        P=np.interp(np.arange(l+1),np.where(ok)[0],P[ok])
        if abs(P).max()>2.5: P=np.clip(P,-2.5,2.5)
        on=np.where(q>-6)[0];O.append(dict(L=q.astype(np.float32),P=P.astype(np.float32),len6=(on[-1]-on[0]+1)*10,rise=int(on[0])*10,s=p.split('/')[2],w=w,loud='forte' in p,k=r['k']))
    return O
if __name__=='__main__':
    by={}
    for r in pickle.load(open('quick.pkl','rb')):
        if r['depth0']>17 and r['depth1']>17 and r['c']>.6 and r['kd']<.6 and r['e']>r['top']-14: by.setdefault(r['p'],[]).append(r)
    with Pool(2) as P: O=[o for q in P.map(work,by.items(),4) for o in q]
    pickle.dump(O,open('shorts.pkl','wb'))
    for w in(0,1):
        q=[o for o in O if o['w']==w];print('women' if w else 'men',len(q),'len6',np.percentile([o['len6'] for o in q],[10,50,90]),'rise',np.percentile([o['rise'] for o in q],[10,50,90]),'start pitch',np.median([o['P'][0] for o in q]).round(2),'whole',np.percentile([len(o['L'])*10 for o in q],[10,50,90]))
