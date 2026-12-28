"""an engine render against an accepted example: cmp.py REF.wav OUT.f32 6|7   (felt loudness, colour, steadiness of the ground, left/right)"""
import sys,numpy as np,soundfile as sf
from scipy.signal import butter,sosfiltfilt
SR=48000;C=np.array([63,90,125,180,250,350,500,700,1000,1400,2000,2800,4000,5600,8000,11000])
r,_=sf.read(sys.argv[1]);o=np.fromfile(sys.argv[2],'f4').reshape(-1,2).astype(float);six=sys.argv[3]=='6';B=60/(70. if six else 84.);BAR=4*B;T0=17.5 if six else 17.2;NB=8 if six else 10
def bands(x):
    w=8192;h=np.hanning(w);S=sum(abs(np.fft.rfft(x[i:i+w,c]*h))**2 for c in(0,1) for i in range(0,len(x)-w,w//2));f=np.fft.rfftfreq(w,1/SR);b=np.array([10*np.log10(S[(f>=c/1.19)&(f<c*1.19)].sum()+1e-12) for c in C]);return (b-10*np.log10(S.sum()+1e-12)).round(0).astype(int)
def feel(x):
    y=sosfiltfilt(butter(1,90,'high',fs=SR,output='sos'),x,axis=0);y=y+.58*sosfiltfilt(butter(1,1500,'high',fs=SR,output='sos'),y,axis=0);return 10*np.log10((y**2).mean()+1e-12)
def steady(x):
    y=sosfiltfilt(butter(3,(50,160),'band',fs=SR,output='sos'),x.mean(1));e=np.sqrt(np.convolve(y*y,np.ones(4800)/4800,'same'))[4800:-4800:2400];return (20*np.log10(e+1e-9)).std()
W=[('single 1',(.6,2.0)),('single 2',(3.0,4.4)),('single 3',(5.6,7.4)),('bound',(8.5,16.))] if six else [('men 1',(.4,1.3)),('men 3',(2.5,3.6)),('women 1',(6.8,8.)),('bound',(10.3,15.5))]
W+=[('bar %d'%(b+1),(T0+(b+.08)*BAR,T0+(b+.96)*BAR)) for b in range(NB)]
print(' '*14,C)
for n,(a,b) in W:
    x,y=[z[int(a*SR):int(b*SR)] for z in(r,o)];print('%-9s ref '%n,bands(x),'%6.1f'%feel(x),'st %.1f'%steady(x),'lr %5.1f co %.2f'%(10*np.log10((x[:,0]**2).sum()/(x[:,1]**2).sum()),np.corrcoef(x.T)[0,1]));print('%-9s new '%'',bands(y),'%6.1f'%feel(y),'st %.1f'%steady(y),'lr %5.1f co %.2f'%(10*np.log10((y[:,0]**2).sum()/(y[:,1]**2).sum()+1e-9),np.corrcoef(y.T)[0,1]))
print('peak',abs(o).max(),'crest',20*np.log10(abs(o).max()/np.sqrt((o**2).mean())))
