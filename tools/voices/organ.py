import numpy as np,subprocess
C=np.array([63,90,125,180,250,350,500,700,1000,1400,2000,2800,4000,5600,8000,11000])
B=60/70.;BAR=4*B
def score(T0,path,vel=.7):
    CH=[(38,57,62,65),(38,58,62,65),(41,57,60,65),(40,55,60,64),(38,57,62,65),(43,58,62,67),(45,57,61,64),(38,57,62,65)]
    with open(path,'w') as f:
        for i,c in enumerate(CH):
            for k in c: f.write('%f %f %d %f\n'%(T0+i*BAR,(BAR*(2 if i==7 else 1))-.03,k,vel))
def render(sound,sc,tail=6):
    print(subprocess.run(['/tmp/hzrender',str(sound),sc,'/tmp/o.f32',str(tail)],capture_output=True,text=True).stdout.strip());return np.fromfile('/tmp/o.f32','f4').reshape(-1,2)
def bands(x):
    s=x.mean(1);S=abs(np.fft.rfft(s*np.hanning(len(s))))**2;f=np.fft.rfftfreq(len(s),1/48000);b=np.array([10*np.log10(S[(f>=c/1.19)&(f<c*1.19)].sum()+1e-12) for c in C]);return (b-10*np.log10(S.sum())).round(0).astype(int)
def steady(x,lo,hi):
    from scipy.signal import butter,sosfiltfilt
    y=sosfiltfilt(butter(3,(lo,hi),'band',fs=48000,output='sos'),x.mean(1));e=np.sqrt(np.convolve(y*y,np.ones(4800)/4800,'same'))[4800:-4800:2400];return (20*np.log10(e+1e-9)).std()
if __name__=='__main__':
    import soundfile as sf
    score(.2,'/tmp/s.txt');print(' '*10,C)
    for i,n in((1,'BREATH'),(0,'WARM')):
        x=render(i,'/tmp/s.txt');print(n,'chords 1-4',bands(x[48000:13*48000]));print(n,'last Dm   ',bands(x[int(25*48000):int(30*48000)]),'peak',abs(x).max().round(2),'bass steady %.1f dB'%steady(x[int(25*48000):int(30*48000)],50,160),'corr<150 / all')
        from scipy.signal import butter,sosfiltfilt
        for lo,hi in((40,150),(150,600),(600,3000)): z=sosfiltfilt(butter(3,(lo,hi),'band',fs=48000,output='sos'),x[48000:28*48000],axis=0);print('   corr',lo,hi,np.corrcoef(z.T)[0,1].round(2))
    y,_=sf.read('chor4.wav');print('choir 4 end ',bands(y[42*48000:48*48000]),'bass steady %.1f dB'%steady(y[42*48000:48*48000],50,160));y,_=sf.read('chor4.wav');print('choir 4 mid ',bands(y[18*48000:31*48000]))
