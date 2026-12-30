"""how loud every key is felt, men alone and women alone, and what evens it out: even.py KEYS PCMDIR   (KEYS: keys.cpp built; writes the tables of Choir::room and Choir::both)"""
import sys,os,re,subprocess,numpy as np
from scipy.signal import lfilter
SR=48000;GOAL=-23.;N=(1275+600)*128
def measure(wom,a,b):
    acc=0;R=(.5,.7,.95) if wom else (.35,.6,.9)
    for r in R:
        subprocess.run([sys.argv[1],sys.argv[2],'/tmp/keys.f32',str(wom),str(a),str(b),str(r)],check=True);x=np.fromfile('/tmp/keys.f32','f4').reshape(-1,2).astype(float)
        y=lfilter([1,-2,1],[1,-1.99004745483398,.99007225036621],lfilter([1.53512485958697,-2.69169618940638,1.19839281085285],[1,-1.69065929318241,.73248077421585],x,axis=0),axis=0)
        acc=acc+np.array([10*np.log10(np.mean([(y[(2*i+j)*N+int(.8*SR):(2*i+j)*N+int(3.35*SR)]**2).mean() for j in(0,1)])) for i in range(b-a+1)])/len(R)
    return acc
p=os.path.dirname(os.path.abspath(__file__))+'/../../dsp/choir.h';s=open(p).read()
for who,name,a,b,size in((0,'RM',30,72,43),(1,'RW',55,84,30),(2,'RB',55,84,31)):
    if len(sys.argv)>3 and name not in sys.argv[3:]: continue
    old=np.array([float(q.strip('f ')) for q in re.search(name+r'\[%d\] = \{(.*?)\};?'%size,s).group(1).split(',')]);l=measure(who,a,b);n=len(l);print(name,'spread %.1f dB, off %.1f'%(np.ptp(l),np.abs(l-GOAL).max()),l.round(1));q=np.pad(np.clip(old[:n]+GOAL-l,-9,9),(0,size-n),'edge');s=re.sub(name+r'\[%d\] = \{.*?\}'%size,name+'[%d] = {%s}'%(size,', '.join('%.1ff'%x for x in q)),s)
open(p,'w').write(s)
