from choir3 import *;import pickle
from scan import load
from scipy.signal import hilbert,sosfiltfilt
def rough(x,f0):
    b=sosfiltfilt(butter(3,(700,3200),'band',fs=SR,output='sos'),x);e=abs(hilbert(b));e=sosfiltfilt(butter(4,min(100,.62*f0),fs=SR,output='sos'),e);e=e/np.maximum(sosfiltfilt(butter(2,8,fs=SR,output='sos'),e),1e-6);return np.std(sosfiltfilt(butter(2,20,'high',fs=SR,output='sos'),e)[2400:-2400])
def noise(x,f0):   # what changes from one period to the next, 1-4 kHz
    b=sosfiltfilt(butter(3,(1000,4000),'band',fs=SR,output='sos'),x);N=int(.09*SR);r=[]
    for i in range(2400,len(b)-3*N,N):
        P=int(SR/f0);a=b[i:i+N];r.append(max((a*b[i+k:i+k+N]).sum()/np.sqrt((a*a).sum()*(b[i+k:i+k+N]**2).sum()+1e-12) for k in range(int(P*.94),int(P*1.06)+1)))
    return np.median(r)
for f,d in(('notes.pkl','raw/'),('notesbm.pkl','rawb/m/')):
    R=pickle.load(open(f,'rb'))
    for t in('slow_forte','forte','belt'):
        q=[r for r in R if r['tech']==t and 57<=r['k']<=65 and r['dur']>.7 and r['vow'] in 'oa'][::3][:40]
        if not q: continue
        v=[(rough(x,440*2**((r['k']-69)/12)),noise(x,440*2**((r['k']-69)/12))) for r in q for x in [load(d+r['p'])[r['a']+4800:r['b']-2400]]];v=np.array(v);print('real',t,'rough',np.percentile(v[:,0],[20,50,80,95]).round(3),'likeness',np.percentile(v[:,1],[20,50,80]).round(2))
c=lambda z:(lambda t:np.full(len(np.atleast_1d(t)),float(z)))
v=[]
for i,s in enumerate(('male11','male2','male7','male3','male6','male1')*2):
    y=person(s,[(.2,2.6,60+i%5,0)],3.5,c(.7),c(.96),i,press=1.,cents=13);f=440*2**((60+i%5-69)/12);x=y[int(.9*SR):int(2.3*SR)];v.append((rough(x,f),noise(x,f)))
v=np.array(v);print('mine rough',np.sort(v[:,0]).round(3),'likeness',np.sort(v[:,1]).round(2))
