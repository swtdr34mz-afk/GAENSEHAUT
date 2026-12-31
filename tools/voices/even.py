"""how loud every key is felt, men alone and women alone, and what evens it out: even.py PCMDIR   (builds keys.cpp; writes the tables of Choir::room and Choir::both for the straight sound, and dsp/walls.h for the church; about 6 minutes)"""
import sys,os,re,subprocess,numpy as np
from scipy.signal import lfilter
SR=48000;GOAL=-23.;N=(1275+600)*128;H=os.path.dirname(os.path.abspath(__file__));KEYS='/tmp/ga_keys'
from concurrent.futures import ThreadPoolExecutor
def build(): subprocess.run(['g++','-O3','-ffast-math','-fno-finite-math-only','-std=c++17','-w',H+'/keys.cpp','-o',KEYS],check=True)
def one(who,a,b,rise,nave,size):
    f='/tmp/keys_%d_%.2f_%.2f_%.2f.f32'%(who,rise,nave,size);subprocess.run([KEYS,sys.argv[1],f,str(who),str(a),str(b),str(rise),str(nave),str(size)],check=True);x=np.fromfile(f,'f4').reshape(-1,2).astype(float);os.remove(f)
    y=lfilter([1,-2,1],[1,-1.99004745483398,.99007225036621],lfilter([1.53512485958697,-2.69169618940638,1.19839281085285],[1,-1.69065929318241,.73248077421585],x,axis=0),axis=0)
    return np.array([10*np.log10(np.mean([(y[(2*i+j)*N+int(.8*SR):(2*i+j)*N+int(3.35*SR)]**2).mean() for j in(0,1)])) for i in range(b-a+1)])
def many(jobs):
    with ThreadPoolExecutor(os.cpu_count()) as p: return list(p.map(lambda j:one(*j),jobs))
def neutral(): put({})
def put(T):
    f=lambda v:', '.join('%.3gf'%x if '.' in '%.3g'%x or 'e' in '%.3g'%x else '%.3g.f'%x for x in v);s='/* SPDX-License-Identifier: MPL-2.0\n * written by tools/voices/even.py: how many dB the church adds to a key or takes from it, against the others. [SIZE .35 .72 1][RISE .2 .7][key]; M: men from 30, W: women from 55, B: what is left when they sing a melody together */\n#pragma once\nnamespace gh { namespace wet\n{\n'
    for who,name,n in((0,'M',43),(1,'W',30),(2,'B',30)): s+='static const float %s[3][2][%d] = {%s};\n'%(name,n,', '.join('{%s}'%', '.join('{%s}'%f(T.get((who,z,r),np.zeros(n))) for r in(0,1)) for z in(0,1,2)))
    s+='} }\n';open(H+'/../../dsp/walls.h','w').write(s)
p=H+'/../../dsp/choir.h';R={0:(.35,.6,.9),1:(.5,.7,.95),2:(.35,.6,.9)}
ONLY='both' in sys.argv
if not ONLY: neutral()
for who,name,a,b,size in((0,'RM',30,72,43),(1,'RW',55,84,30),(2,'RB',55,84,31),(2,'RB',55,84,31)):      # the straight sound
    if 'wet' in sys.argv or (ONLY and who<2): continue
    build();s=open(p).read();old=np.array([float(q.strip('f ')) for q in re.search(name+r'\[%d\] = \{(.*?)\};?'%size,s).group(1).split(',')]);l=np.mean(many([(who,a,b,r,0,.72) for r in R[who]]),0);n=len(l);print(name,'spread %.1f dB, off %.1f'%(np.ptp(l),np.abs(l-GOAL).max()),flush=True);q=np.pad(np.clip(old[:n]+GOAL-l,-9,9),(0,size-n),'edge');open(p,'w').write(re.sub(name+r'\[%d\] = \{.*?\}'%size,name+'[%d] = {%s}'%(size,', '.join('%.1ff'%x for x in q)),s))
T={}
if ONLY:
    for who,name,n in((0,'M',43),(1,'W',30)):
        v=np.array([float(x.strip('{} f')) for x in re.search(r' %s\[3\]\[2\]\[%d\] = (.*?);'%(name,n),open(H+'/../../dsp/walls.h').read()).group(1).split(',')]).reshape(3,2,n)
        for z in range(3):
            for r in(0,1): T[(who,z,r)]=v[z,r]
put(T);build()
for who,a,b in((0,30,72),(1,55,84),(2,55,84),(2,55,84)):
    if ONLY and who<2: continue
    if who==2: put(T);build()
    J=[(who,a,b,r,.0,.72) for r in(.2,.7)]+[(who,a,b,r,.6,z) for z in(.35,.72,1) for r in(.2,.7)];L=many(J)
    for i,j in enumerate(J[2:]): r=i%2;d=L[2+i]-L[r];k=np.arange(len(d));d=d-np.polyval(np.polyfit(k,d,2),k);T[(who,i//2,r)]=T.get((who,i//2,r),0)+d;print('MWB'[who],'size %.2f rise %.1f: the church shifts the keys by %.1f dB (sd), most %.1f'%(j[5],j[3],d.std(),np.abs(d).max()),flush=True)
put(T);build()
