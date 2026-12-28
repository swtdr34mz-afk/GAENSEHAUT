"""lays the three pictures (no rays, some sun, full light) exactly on top of each other: choir0.png choir1.png choir2.png"""
import cv2,numpy as np,sys
P=sys.argv[1:4];I=[cv2.imread(p) for p in P];H,W=I[2].shape[:2];I=[i if i.shape[:2]==(H,W) else cv2.resize(i,(W,H),interpolation=cv2.INTER_CUBIC) for i in I]
def hp(i):
    g=cv2.cvtColor(i,cv2.COLOR_BGR2GRAY).astype(np.float32);x=cv2.GaussianBlur(g,(0,0),.9)-cv2.GaussianBlur(g,(0,0),8);x/=np.sqrt(cv2.GaussianBlur(x*x,(0,0),14))+3;return (np.clip(x*45+128,0,255)).astype(np.uint8)
yy,xx=np.mgrid[0:H,0:W].astype(np.float32);R=hp(I[2]);dis=cv2.DISOpticalFlow_create(cv2.DISOPTICAL_FLOW_PRESET_MEDIUM)
for k in(0,1):
    f=dis.calc(R,hp(I[k]),None);f=np.stack([cv2.medianBlur(np.clip(f[...,c],-3,3).astype(np.float32),5) for c in(0,1)],-1);f=cv2.GaussianBlur(f,(0,0),9);o=cv2.remap(I[k],xx+f[...,0],yy+f[...,1],cv2.INTER_CUBIC,borderMode=cv2.BORDER_REPLICATE)
    a,b=[hp(I[2]).astype(float)-128,hp(o).astype(float)-128];b0=hp(I[k]).astype(float)-128;c=lambda u,v:(u*v).mean()/np.sqrt((u*u).mean()*(v*v).mean());print(P[k][-14:],'shift median %.2f max %.2f px'%(np.median(np.hypot(*f.transpose(2,0,1))),np.hypot(*f.transpose(2,0,1)).max()),'likeness before %.3f after %.3f, faces %.3f'%(c(a,b0),c(a,b),c(a[160:560],b[160:560])));cv2.imwrite(f'choir{k}.png',o)
cv2.imwrite('choir2.png',I[2])
