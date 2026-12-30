"""how loud every key is felt, men alone and women alone, and what evens it out: even.py KEYS PCMDIR   (KEYS: keys.cpp built; writes the two tables of Choir::room)"""
import sys,os,re,subprocess,numpy as np
from scipy.signal import lfilter
SR=48000;GOAL=-23.;N=(1275+600)*128
def measure(wom,a,b):
    acc=0;R=(.5,.7,.95) if wom else (.35,.6,.9)
    for r in R:
        subprocess.run([sys.argv[1],sys.argv[2],'/tmp/keys.f32',str(int(wom)),str(a),str(b),str(r)],check=True);x=np.fromfile('/tmp/keys.f32','f4').reshape(-1,2).astype(float)
        y=lfilter([1,-2,1],[1,-1.99004745483398,.99007225036621],lfilter([1.53512485958697,-2.69169618940638,1.19839281085285],[1,-1.69065929318241,.73248077421585],x,axis=0),axis=0)
        acc=acc+np.array([10*np.log10(np.mean([(y[(2*i+j)*N+int(.8*SR):(2*i+j)*N+int(3.35*SR)]**2).mean() for j in(0,1)])) for i in range(b-a+1)])/len(R)
    return acc
p=os.path.dirname(os.path.abspath(__file__))+'/../../dsp/choir.h';s=open(p).read()
old=[np.array([float(q.strip('f ')) for q in m.split(',')]) for m in re.search(r'RM\[40\] = \{(.*?)\}, RW\[30\] = \{(.*?)\};',s).groups()];out=[]
for w,a,b,o in((0,30,69,old[0]),(1,55,84,old[1])):
    l=measure(w,a,b);n=len(l);o=np.pad(o,(0,max(0,n-len(o))));k=np.exp(-.5*(np.arange(-14,15)/6.)**2);k/=k.sum();target=np.full(n,GOAL)
    print('women' if w else 'men','spread %.1f dB, off %.1f'%(np.ptp(l),np.abs(l-target).max()),l.round(1));q=np.clip(o[:n]+(target-l),-9,9);out.append(np.pad(q,(0,(30 if w else 40)-n),'edge'))
f=lambda v:', '.join('%.1ff'%x for x in v);s=re.sub(r'RM\[40\] = \{.*?\}, RW\[30\] = \{.*?\};','RM[40] = {%s}, RW[30] = {%s};'%(f(out[0]),f(out[1])),s);open(p,'w').write(s)
