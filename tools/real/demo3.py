from choir3 import *
REF=[(43.1,69),(43.48,67),(43.75,65),(43.92,64),(44.26,62),(44.5,64),(44.75,65),(45.03,67),(45.3,69)]
out=np.zeros((int(90*SR),2));marks=[]
def put(z,t,name,lev=-20.):
    a=np.sort((z**2).sum(1)[::480]);a=a[a>a.max()*1e-4];z=z*10**(lev/20)/np.sqrt(a[int(len(a)*.5):].mean());i=int(t*SR);n=min(len(z),len(out)-i);out[i:i+n]+=z[:n];marks.append((t,name))
put(choir(F,1,n=1,who=[WOM[2]]),0,'one woman alone',-23);put(choir(F,1),12,'women');put(choir(Wo,0),24.5,'men')
Q=[(.2+t-43.1,(.2+REF[i+1][0]-43.1+.04) if i+1<len(REF) else 3.9,k) for i,(t,k) in enumerate(REF)];Q2=[(a+4.3,b+4.3,k+5) for a,b,k in Q]
put(choir(Q+Q2,1,late=.016),37,'women, fast')
T=48;B=[0,3.2,6.4,9.6,12.8,16,19.2,25]
def line(K): return [(.3+B[i],.3+B[i+1]+(.04 if i<6 else 0),k) for i,k in enumerate(K)]
mel=[(0,69),(1.6,72),(3.2,74),(4.8,69),(6.4,71),(8.0,74),(9.6,76),(11.2,72),(12.8,72),(14.4,69),(16,71),(17.6,68),(19.2,69)];mel=[(.3+a,.3+(mel[i+1][0]+.04 if i+1<len(mel) else 25),k) for i,(a,k) in enumerate(mel)]
cv=([0,2,9.5,12,19,21,25.3],[-7,-5,0,1,-4,-5,-9]);L=26.5;rng=np.random.default_rng(8)
mix=choir(mel,1,rng=rng,T=L,curve=cv)*1.0
for K,w,who,n,g in(([45,50,47,48,45,47,45],0,None,8,.95),([52,53,55,55,52,56,52],0,MEN[::-1],7,.62),([57,57,59,60,57,59,57],0,MEN[3:]+MEN[:3],6,.55),([60,62,62,64,60,64,60],1,WOM[::-1],6,.5)):
    y=choir(line(K),w,n=n,rng=rng,T=L,who=who,seat0=5,curve=cv,late=.045,loud=.6);m=max(len(mix),len(y));z=np.zeros((m,2));z[:len(mix)]+=mix;z[:len(y)]+=g*y;mix=z
put(mix,T,'all together',-18)
out=out[:int((T+29)*SR)];out[-int(1.5*SR):]*=np.linspace(1,0,int(1.5*SR))[:,None];print('peak %.2f'%np.abs(out).max(),marks);out*=min(1,.9/np.abs(out).max());sf.write('/tmp/real_demo.wav',out,SR,subtype='FLOAT')
