import numpy as np,subprocess,soundfile as sf,sys
from organ import score,render,bands,steady,C
SR=48000
def nave(x,g=1.,dk=1.,wk=1.,glue=1):
    n=(len(x)//32)*32;x[:n].astype('f4').tofile('/tmp/n_in.f32');r=subprocess.run(['./nave','/tmp/n_in.f32','/tmp/n_out.f32',str(g),str(dk),str(wk),str(glue)],capture_output=True,text=True).stdout.strip();return np.fromfile('/tmp/n_out.f32','f4').reshape(-1,2).astype(float),r
def carpet(x,depth=.42,quick=.28):
    """the bass lies under the choir like a carpet: always the same share, whatever the key"""
    from scipy.signal import butter,sosfiltfilt
    lo=sosfiltfilt(butter(3,150,fs=SR,output='sos'),x,axis=0);hi=x-lo;w=lambda n:np.hanning(n)/np.hanning(n).sum()
    from scipy.signal import fftconvolve
    env=lambda y,t:np.sqrt(np.maximum(fftconvolve((y**2).mean(1),w(int(t*SR)),'same'),1e-14))
    el=env(lo,quick);eh=env(hi,1.1);g=np.clip(20*np.log10(depth*eh/el),-14,12)*.9;g=np.where(eh<eh.max()*.004,np.minimum(g,0),g);g=fftconvolve(g,w(int(.16*SR)),'same');m=lo.mean(1,keepdims=True);return hi+(.85*m+.15*lo)*10**(g[:,None]/20)
def choirnave(d,e,g=1.,wet=1.):
    """straight and first walls: each singer his own; the late sound: the organ's church"""
    w,i=nave(d,g,0.,wet,0);n=min(len(w),len(d));return .46*g*(d[:n]+.55*e[:n])+w[:n],i
if __name__=='__main__':
    B=60/70.;BAR=4*B;T0=17.5;END=T0+9*BAR
    Q=np.load('/tmp/dry5.npz');pad=np.zeros((int(3*SR),2));dry=np.r_[Q['d'].astype(float),pad];ear=np.r_[Q['e'].astype(float),pad]
    score(.5,'/tmp/s.txt');org=render(1,'/tmp/s.txt',7).astype(float);oref=np.sqrt((org[int((.5+7*BAR)*SR):int((.5+8.5*BAR)*SR)]**2).mean())
    a,info=choirnave(dry,ear);cref=np.sqrt((a[int((T0+7*BAR)*SR):int((T0+8.5*BAR)*SR)]**2).mean());ch,info=choirnave(dry,ear,oref/cref);ch=carpet(ch);print(info)
    print(' '*12,C);e=lambda x,t0,p,q:x[int((t0+p*BAR)*SR):int((t0+q*BAR)*SR)]
    print('organ end   ',bands(e(org,.5,7.2,8.8)),'steady %.1f'%steady(e(org,.5,7.2,8.8),50,160));print('choir end   ',bands(e(ch,T0,7.2,8.8)),'steady %.1f'%steady(e(ch,T0,7.2,8.8),50,160));print('choir bar 6 ',bands(e(ch,T0,6.1,6.9)));print('choir start ',bands(e(ch,T0,.3,2)));
    for b_ in range(8): print('   bar',b_+1,bands(e(ch,T0,b_+.2,b_+.95))[:8],end=' ')
    print();print('single D2   ',bands(ch[int(5.6*SR):int(7.2*SR)]),'steady %.1f'%steady(ch[int(5.5*SR):int(7.3*SR)],50,160))
    # how loud each bar feels, choir against organ
    from scipy.signal import butter,sosfiltfilt,fftconvolve
    def feel(x):
        y=sosfiltfilt(butter(1,90,'high',fs=SR,output='sos'),x,axis=0);y=y+.58*sosfiltfilt(butter(1,1500,'high',fs=SR,output='sos'),y,axis=0);return lambda t0:np.array([10*np.log10((y[int((t0+(b+.12)*BAR)*SR):int((t0+(b+.97)*BAR)*SR)]**2).mean()) for b in range(9)])
    ORG=.80;o_=feel(org*ORG)(.5);c_=feel(ch)(T0);print('choir over organ, before',(c_-o_).round(1))
    want=np.interp(np.arange(9),[0,2,4,7,8],[.5,.8,1.5,3.,2.5])      # sits on the organ all the time and still grows
    gain=want-(c_-o_);tt=np.arange(len(ch))/SR;w=np.hanning(int(1.6*SR));w/=w.sum()
    G=np.interp(tt,np.r_[0,T0-1.2,T0+(np.arange(9)+.5)*BAR],np.r_[gain[0]-3.,gain[0]-3.,gain]);G=fftconvolve(np.pad(G,len(w),'edge'),w,'same')[len(w):-len(w)];ch=ch*10**(G[:,None]/20)
    print('choir over organ, now   ',(feel(ch)(T0)-o_).round(1));print('choir alone per bar',feel(ch)(T0).round(1))
    lead=T0-.5;second=END+3.2;n=int((second+9*BAR+4.6)*SR);o=np.zeros((n,2));m=min(n,len(ch));o[:int(END*SR)+int(3.*SR)]+=ch[:int(END*SR)+int(3.*SR)]*np.r_[np.ones(int(END*SR)+int(1.*SR)),np.cos(np.linspace(0,np.pi/2,int(3.*SR)-int(1.*SR)))][:,None]
    s=ch[int(T0*SR)-int(.4*SR):];s=s*np.r_[np.linspace(0,1,int(.35*SR))**2,np.ones(len(s)-int(.35*SR))][:,None];p=int((second-.4)*SR);q=min(len(s),n-p);o[p:p+q]+=s[:q];p=int((second-.5)*SR);q=min(len(org),n-p);t=np.arange(q)/SR;o[p:p+q]+=org[:q]*ORG
    from scipy.signal import butter,sosfiltfilt
    o=sosfiltfilt(butter(1,25,'high',fs=SR,output='sos'),o,axis=0)
    ref=abs(o).max();e_=np.sqrt(np.convolve((o**2).mean(1),np.ones(19200)/19200,'same'))/ref;g=np.minimum(1,(.10/np.maximum(e_,1e-4))**.35);g=np.convolve(np.pad(g,9600,'edge'),np.ones(19201)/19201,'valid');o=o/ref*g[:,None];o=o/abs(o).max()*10**(-1.5/20);k=int(2.5*SR);o[-k:]*=np.cos(np.linspace(0,np.pi/2,k))[:,None]**2
    sf.write(sys.argv[1],o,SR,subtype='PCM_24');print('len %.1f'%(len(o)/SR),'second time from %.1f'%second,'per 4 s',[int(round(20*np.log10(np.sqrt((o[i:i+4*SR]**2).mean())+1e-9))) for i in range(0,len(o)-SR,4*SR)]);print('both, end   ',bands(e(o,second,7.2,8.8)),'corr',np.corrcoef(o.T)[0,1].round(2))
