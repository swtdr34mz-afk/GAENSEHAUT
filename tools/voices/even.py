"""how loud every key is felt, men alone and women alone, and what evens it out: even.py LIVE PCMDIR   (writes the two tables of Choir::even)"""
import sys,subprocess,re,numpy as np
from scipy.signal import butter,sosfiltfilt
SR=48000;T=5.
def measure(wom,keys):
    acc=np.zeros(len(keys))
    for r in(.35,.6,.9) if not wom else (.5,.7,.95):
        e=['0 set follow 0','0 set asiplay 0','0 set rise %.2f'%r,'0 set legato 0','0 set nave .35','0 set '+('men 0' if wom else 'women 0')]
        for i,k in enumerate(keys): e+=['%.2f on %d .7'%(1+i*T,k),'%.2f off %d'%(1+i*T+3.4,k)]
        open('/tmp/ev.txt','w').write('\n'.join(e));subprocess.run([sys.argv[1],sys.argv[2],'/tmp/ev.txt','/tmp/ev.f32',str(2+len(keys)*T)],check=True,stdout=subprocess.DEVNULL);x=np.fromfile('/tmp/ev.f32','f4').reshape(-1,2).astype(float)
        y=sosfiltfilt(butter(1,70,'high',fs=SR,output='sos'),x,axis=0);y=y+.58*sosfiltfilt(butter(1,1500,'high',fs=SR,output='sos'),y,axis=0);acc+=np.array([10*np.log10((y[int((1+i*T+.8)*SR):int((1+i*T+3.4)*SR)]**2).mean()) for i in range(len(keys))])/3
    return acc
import os;p=os.path.dirname(os.path.abspath(__file__))+'/../../dsp/choir.h';s=open(p).read();old=[np.array([float(q.strip('f ')) for q in m.split(',')]) for m in re.search(r'M\[38\] = \{(.*?)\}, W\[30\] = \{(.*?)\};',s).groups()];old=[np.pad(o,(0,n-len(o))) for o,n in zip(old,(38,30))]
out=[]
for w,keys,o in((0,range(30,68),old[0]),(1,range(55,85),old[1])):
    l=measure(w,list(keys));k=np.exp(-.5*(np.arange(-14,15)/6.)**2);k/=k.sum();smooth=np.convolve(np.pad(l,14,'edge'),k,'valid');target=.5*smooth+.5*l.mean();print('women' if w else 'men','spread %.1f dB, off %.1f'%(np.ptp(l),np.abs(l-target).max()),l.round(1));out.append(np.clip(o+.85*(target-l),-6,6))
f=lambda a:', '.join('%.1ff'%v for v in a);s=re.sub(r'M\[38\] = \{.*?\}, W\[30\] = \{.*?\};','M[38] = {%s}, W[30] = {%s};'%(f(out[0]),f(out[1])),s);open(p,'w').write(s)
