from choir import *
import re
src=open('/tmp/his.py').read()
exec(src.split("\nif __name__")[0].split('def his')[0])
REF=[(39.57,57),(39.9,59),(40.1,60),(40.38,62),(40.65,64),(41.01,62),(41.21,60),(41.43,59),(41.9,57),(43.1,69),(43.48,67),(43.75,65),(43.92,64),(44.26,62),(44.5,64),(44.75,65),(45.03,67),(45.3,69)]
out=np.zeros((int(62*SR),2));marks=[]
def put(y,t,name,wet,t60,lev=-20.):
    w=verb(y,t60)[:len(y)];z=y+wet*w;a=np.sort((z**2).sum(1)[::480]);z*=10**(lev/20)/np.sqrt(a[int(len(a)*.5):].mean());i=int(t*SR);n=min(len(z),len(out)-i);out[i:i+n]+=z[:n];marks.append((t,name))
F=[(.2,1.49,69),(1.45,2.86,76),(2.82,4.2,72),(4.16,5.46,74),(5.42,6.76,71),(6.72,8.0,72),(7.96,9.35,69)]
put(melody(F,1),0,'women: the first melody',.55,2.4)
Wo=[(.25,1.44,55),(1.4,2.69,62),(2.65,3.98,58),(3.94,5.19,60),(5.15,6.4,57),(6.36,7.69,58),(7.65,8.9,55)]
put(melody(Wo,0),11.5,'men: the second melody',.55,2.4)
Q=[];r=REF[9:]
for i,(t,k) in enumerate(r): Q.append((.2+t-43.1,(.2+r[i+1][0]-43.1+.04) if i+1<len(r) else .2+3.3,k))
Q2=[(a+4.1,b+4.1,k+5) for a,b,k in Q]
put(melody(Q+Q2,1,cross=.11,late=.02),23,'women: fast and bound',.5,2.2)
T=32.5;tune=[(.3,1.95,69),(1.9,2.75,72),(2.7,3.55,71),(3.5,5.1,69),(5.05,5.95,67),(5.9,6.75,69),(6.7,8.35,72),(8.3,9.95,76),(9.9,10.75,74),(10.7,11.55,72),(11.5,13.1,71),(13.05,14.75,72),(14.7,16.35,69),(16.3,17.95,68),(17.9,21.5,69)]
ch=[(.25,3.5,45),(3.45,6.75,41),(6.7,9.95,48),(9.9,13.1,43),(13.05,16.35,41),(16.3,17.95,40),(17.9,21.5,45)]
P3={45:(52,57,60),41:(53,57,60),48:(52,55,64),43:(50,55,62),40:(52,56,59)}
men=sorted({r['s'] for r in G if r['wom']==0});rng=np.random.default_rng(4)
mix=1.15*melody(tune,1,seed=5)
for v in range(4):
    L=[(a,b,k if v==0 else P3[k][v-1]) for a,b,k in ch];wom=int(v==3);who=None if wom else [men[(v*4+i)%len(men)] for i in range(6)]
    y=melody(L,wom,per=1 if wom else 1,loud=.55,seed=20+v,late=.06,cross=.3,only=who);n=max(len(mix),len(y));m2=np.zeros((n,2));m2[:len(mix)]+=mix;m2[:len(y)]+=(.62,.5,.5,.42)[v]*y;mix=m2
put(mix,T,'together: chords below, melody above',.8,3.4,-18.5)
out=out[:int((T+26)*SR)];out[-2*SR:]*=np.linspace(1,0,2*SR)[:,None];pk=np.abs(out).max();print('peak %.2f'%pk,marks);out*=min(1,.9/pk);sf.write('/tmp/real_demo.wav',out,SR,subtype='FLOAT')
