import numpy as np,sys,soundfile as sf
from scipy.signal import butter,sosfilt
from scan import SR
def master(d,w,wet=.95,out='chor.wav',peak=-1.5,trim=None):
    m=d+wet*w;m=sosfilt(butter(2,32,'high',fs=SR,output='sos'),m,axis=0)
    lo=sosfilt(butter(2,110,fs=SR,output='sos'),m,axis=0);mid=lo.mean(1,keepdims=True);m=m-lo+.75*mid+.25*lo      # the bottom stands in the middle
    lo=sosfilt(butter(1,260,fs=SR,output='sos'),m,axis=0);m=m+.30*lo-.0*sosfilt(butter(1,(620,1250),'band',fs=SR,output='sos'),m,axis=0)
    m/=abs(m).max();e=np.sqrt(np.convolve((m**2).mean(1),np.ones(9600)/9600,'same'));g=np.minimum(1,(.10/np.maximum(e,1e-4))**.45);g=np.convolve(np.pad(g,4800,'edge'),np.ones(9601)/9601,'valid');m*=g[:,None]
    m=m/abs(m).max()*10**(peak/20);n=int(2.5*SR);m[-n:]*=np.cos(np.linspace(0,np.pi/2,n))[:,None]**2;sf.write(out,m,SR,subtype='PCM_24');return m
def report(m,png):
    import matplotlib;matplotlib.use('Agg');import matplotlib.pyplot as plt
    x=m.mean(1);f=np.fft.rfftfreq(len(x),1/SR);S=abs(np.fft.rfft(x))**2;c=np.array([45,63,90,125,180,250,350,500,700,1000,1400,2000,2800,4000,5600,8000]);b=np.array([10*np.log10(S[(f>=q/1.19)&(f<q*1.19)].sum()+1e-9) for q in c]);print('band',dict(zip(c.tolist(),(b-10*np.log10(S.sum())).round(0).astype(int).tolist())))
    print('per 2 s dB',[int(round(20*np.log10(np.sqrt((m[i:i+2*SR]**2).mean())+1e-9))) for i in range(0,len(m)-SR,2*SR)]);print('stereo corr %.2f'%np.corrcoef(m.T)[0,1])
    fig,a=plt.subplots(2,1,figsize=(19,11));a[0].specgram(x,NFFT=8192,Fs=SR,noverlap=6500,cmap='magma',vmin=-150,vmax=-45);a[0].set_ylim(30,1400);a[0].set_yscale('linear');a[1].specgram(x,NFFT=2048,Fs=SR,noverlap=1500,cmap='magma',vmin=-150,vmax=-50);a[1].set_ylim(0,9000);plt.tight_layout();plt.savefig(png,dpi=62)
if __name__=='__main__':
    q=np.load(sys.argv[1]);m=master(q['d'].astype(float),q['w'].astype(float),wet=.8,out=sys.argv[2]);report(m,sys.argv[2][:-4]+'.png')
