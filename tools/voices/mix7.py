from church import *
from scipy.signal import butter,sosfiltfilt
import sys
B=60/84.;BAR=4*B;T0=17.2;Q=np.load('/tmp/dry7.npz');pad=np.zeros((int(3*SR),2));WG=float(sys.argv[2]) if len(sys.argv)>2 else 1.;d=np.r_[Q['d']+WG*Q['wd'].astype(float),pad];e=np.r_[Q['e']+WG*Q['we'].astype(float),pad]
a,_=choirnave(d,e);ref=np.sqrt((a[int((T0+7*BAR)*SR):int((T0+10*BAR)*SR)]**2).mean());o,i=choirnave(d,e,.045/ref,.76);print(i);o=carpet(o,quick=1.0);o=sosfiltfilt(butter(1,25,'high',fs=SR,output='sos'),o,axis=0)

from scipy.signal import fftconvolve
Lb=np.array([10*np.log10((o[int((T0+(b+.05)*BAR)*SR):int((T0+(b+.95)*BAR)*SR)]**2).mean()) for b in range(10)]);want=np.interp(np.arange(10),[0,2,4,8,9],[-7.5,-6.6,-4.,-1.6,0.]);G=want-(Lb-Lb[-1]);G=np.interp(np.arange(len(o))/SR,np.r_[0,T0-.6,T0+(np.arange(10)+.5)*BAR],np.r_[min(G[0],4.),min(G[0],4.),np.clip(G,-4,6)]);w=np.hanning(int(1.6*SR));w/=w.sum();G=fftconvolve(np.pad(G,len(w),'edge'),w,'same')[len(w):-len(w)];o=o*10**(G[:,None]/20)
r=abs(o).max();E=np.sqrt(np.convolve((o**2).mean(1),np.ones(2*SR+1)/(2*SR+1),'same'))/r;g=np.minimum(1,(.10/np.maximum(E,1e-4))**.2);g=np.convolve(np.pad(g,SR//2,'edge'),np.ones(2*(SR//2)+1)/(2*(SR//2)+1),'valid');o=o/r*g[:,None];o=o/abs(o).max()*10**(-1.5/20);k=int(2.5*SR);o[-k:]*=np.cos(np.linspace(0,np.pi/2,k))[:,None]**2;sf.write(sys.argv[1],o,SR,subtype='PCM_24')
print('len %.1f'%(len(o)/SR),'per 4 s',[int(round(20*np.log10(np.sqrt((o[i:i+4*SR]**2).mean())+1e-9))) for i in range(0,len(o)-SR,4*SR)]);print(' '*12,C)
for n,x in(('men single',(.4,4.4)),('women single',(7.,10.)),('ritual 1-2',(T0,T0+2*BAR)),('ritual 7-8',(T0+6*BAR,T0+8*BAR)),('last chord',(T0+9.2*BAR,T0+10.6*BAR))): z=o[int(x[0]*SR):int(x[1]*SR)];print('%-12s'%n,bands(z),'L-R %.1f'%(10*np.log10((z[:,0]**2).sum()/(z[:,1]**2).sum())))

def feel(x):
    y=sosfiltfilt(butter(1,90,'high',fs=SR,output='sos'),x,axis=0);return y+.58*sosfiltfilt(butter(1,1500,'high',fs=SR,output='sos'),y,axis=0)
wo=feel(WG*Q['wd'].astype(float));me=feel(Q['d'].astype(float));L=lambda x,b:10*np.log10((x[int((T0+(b+.05)*BAR)*SR):int((T0+(b+.95)*BAR)*SR)]**2).mean()+1e-12)
print('women over men per bar',[round(L(wo,b)-L(me,b),1) for b in range(4,10)]);print('ritual per bar',[round(L(o,b),1) for b in range(10)])
h=sosfiltfilt(butter(4,5000,'high',fs=SR,output='sos'),o.sum(1));q=abs(h[:len(h)//96*96]).reshape(-1,96).max(1);md=np.array([np.median(q[max(0,i-25):i+25]) for i in range(0,len(q),5)]);print('worst burst above 5 kHz %.1fx'%(q[::5]/np.maximum(md,q.max()*.05)).max(),'at %.2f s'%(np.argmax(q[::5]/np.maximum(md,q.max()*.05))*5*96/SR))

z=np.argsort(-(q[::5]/np.maximum(md,q.max()*.05)))[:12]*5*96/SR;print('bursts at beats',sorted(((z-T0)/BAR*8).round(1)))
