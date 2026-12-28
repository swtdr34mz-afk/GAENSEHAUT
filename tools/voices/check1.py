from choir import *;import time
from scan import load,pitch
def bands(x):
    S=abs(np.fft.rfft(x*np.hanning(len(x))))**2;f=np.fft.rfftfreq(len(x),1/SR);c=np.array([90,125,180,250,350,500,700,1000,1400,2000,2800,4000,5600]);b=np.array([10*np.log10(S[(f>=q/1.19)&(f<q*1.19)].sum()+1e-9) for q in c]);return b-10*np.log10(S.sum())
f=lambda v:(lambda t:np.full(len(np.atleast_1d(t)),float(v)))
for s,k,v,op in(('male8',48,'o',.6),('male8',42,'o',.6),('male10',52,'a',1.),('male3',57,'u',.2),('male1',53,'a',1.)):
    t0=time.time();y=person(s,[(.2,3.2,k,0)],4,f(op),f(.5),1)
    q=[o for o in BY[s] if o['vow']==v and abs(o['k']-k)<1 and o['tech'] in('straight','slow_forte','slow_piano','vibrato')]
    ref=np.mean([bands(load(('raw/')+o['p'])[o['a']:o['b']]) for o in q],0) if q else None
    b=bands(y[SR:3*SR]);m,c=pitch(y[SR:3*SR]);print(s,k,v,'%.1fs'%(time.time()-t0),'pitch %.2f sd %.2f clear %.2f'%(np.median(m),m.std(),np.median(c)),'max diff step',abs(np.diff(y)).max()/abs(y).max())
    print('  synth',b.round(0).astype(int));print('  real ',ref.round(0).astype(int) if ref is not None else None)
y=person('male8',[(.2,3.2,38,0)],4,f(.6),f(.6),2);print('D2',bands(y[SR:3*SR]).round(0).astype(int))
y=person('male4',[(.2,3.2,38,0)],4,f(.6),f(.6),2);print('D2 from C3',bands(y[SR:3*SR]).round(0).astype(int))
