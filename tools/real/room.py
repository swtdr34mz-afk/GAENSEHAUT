"""a church that is calculated: 30 x 16 x 14 m, stone and wood, every singer at his own place on three steps, two microphones in front"""
import numpy as np,pyroomacoustics as pra,pickle,sys,time
SR=48000
def church(places,far=6.5,seed=2):
    ab=dict(coeffs=[.105,.105,.105,.115,.13,.15,.2],center_freqs=[125,250,500,1000,2000,4000,8000]);fl=dict(coeffs=[.08,.12,.2,.3,.36,.4,.42],center_freqs=[125,250,500,1000,2000,4000,8000]);M=pra.Material(energy_absorption=ab,scattering=.25);F=pra.Material(energy_absorption=fl,scattering=.35)
    L=[30,16.3,13.7];mats=dict(east=M,west=M,north=M,south=M,ceiling=M,floor=F);H=[]
    from pyroomacoustics.directivities import CardioidFamily,DirectionVector
    for i in range(0,len(places),6):
        r=pra.ShoeBox(L,fs=SR,materials=mats,max_order=4,ray_tracing=True,air_absorption=True);r.set_ray_tracing(n_rays=14000,receiver_radius=.5,energy_thres=1e-7)
        mx,my,mz=5.5+far,8.15,3.1;cm=[CardioidFamily(orientation=DirectionVector(azimuth=180-s*50,colatitude=95,degrees=True),p=.6) for s in(1,-1)]
        r.add_microphone_array(pra.MicrophoneArray(np.array([[mx,mx],[my+.12,my-.12],[mz,mz]]),SR))
        for x,y,z in places[i:i+6]: r.add_source([x,y,z])
        r.compute_rir();H+=[[r.rir[m][s] for m in(0,1)] for s in range(len(places[i:i+6]))]
    n=int(3.4*SR);o=np.zeros((len(H),2,n),'f4')
    for a,h in enumerate(H):
        for m in(0,1): q=h[m][:n];o[a,m,:len(q)]=q
    return o
def seats(n,rng,wide=4.2): 
    P=[]
    for i in range(n): row=i%3;P.append((4.6-row*.95+rng.normal()*.12,8.15+wide*(-1+2*((i//3)+.5)/np.ceil(n/3))+rng.normal()*.2,1.62+row*.42+rng.normal()*.05))
    return P
if __name__=='__main__':
    rng=np.random.default_rng(3);t=time.time();P=seats(18,rng)+seats(22,rng,4.8);H=church(P);print('%.0f s'%(time.time()-t),H.shape);d=np.abs(H[:,0]).argmax(1);print('direct after ms',(d[:6]/48).round(1))
    for a,b in((125,250),(500,1000),(2000,4000)):
        from scipy.signal import butter,sosfilt
        h=sosfilt(butter(3,(a,b),'band',fs=SR,output='sos'),H[3,0]);e=np.cumsum(h[::-1]**2)[::-1];e=10*np.log10(e/e[0]+1e-12);i=np.argmax(e<-5);j=np.argmax(e<-30);print(a,'T60 %.1f s'%((j-i)/SR*60/25))
    e=(H[3,0]**2);k=d[3]+int(.01*SR);print('direct against room %.1f dB'%(10*np.log10(e[:k].sum()/e[k:].sum())));np.save('/tmp/church.npy',H)
