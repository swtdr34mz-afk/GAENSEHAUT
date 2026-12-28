"""The tones are perfectly level in pitch, so what repeats from period to period is voice and what does not is hiss: above 3 kHz keep mostly what repeats"""
import pickle,sys,numpy as np
from scipy.signal import butter,sosfiltfilt
SR=48000;HP=butter(3,3000,'high',fs=SR,output='sos')
def clean(z,k):
    z=z.astype(float);P=SR/(440*2**((k-69)/12));hi=sosfiltfilt(HP,z);n=len(z);m=int(4*P)+8;x=np.pad(hi,m,'reflect');F=np.fft.rfft(x);w=2*np.pi*np.fft.rfftfreq(len(x))*P
    return (z-hi+np.fft.irfft(F*(.5+.5*np.cos(w))**2,len(x))[m:m+n]).astype(np.float32)
if __name__=='__main__':
    for f in('bank','bankf','bankbm','bankbf'):
        O=pickle.load(open(f+'.pkl','rb'))
        for o in O: o['z']=clean(o['z'],o['k'])
        pickle.dump(O,open(f+'_c.pkl','wb'));print(f,len(O))
