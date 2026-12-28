"""cuts the singers out of the picture (each his own mask), so that every one can have his own light"""
import cv2,numpy as np
W,H=1500,844;pic=cv2.resize(cv2.imread('../../res/design/choir2.png'),(W,H),interpolation=cv2.INTER_AREA)
E=lambda x,y,a,b:cv2.ellipse2Poly((x,y),(a,b),0,0,360,8)
# back to front: name, list of shapes
S=[('m5',[E(1200,335,34,38),[(1150,385),(1180,368),(1225,368),(1262,392),(1262,430),(1150,410)]]),('m2',[E(576,352,34,38),[(528,410),(555,388),(600,388),(618,400),(600,440),(545,446)]]),('m3',[E(936,350,30,38),[(902,398),(920,382),(955,382),(975,396),(970,430),(925,425)]]),
('m0',[E(40,440,30,32),[(0,470),(25,462),(65,464),(82,480),(40,500),(0,520)]]),('m6',[E(1440,420,38,38),[(1398,462),(1425,450),(1480,455),(1500,470),(1500,520),(1470,500),(1410,480)]]),('m1',[E(276,372,48,50),[(190,440),(230,420),(290,410),(330,428),(335,450),(230,470),(205,480)]]),
('w0',[E(138,415,52,62),[(75,490),(95,470),(165,465),(205,490),(240,600),(0,600),(0,560),(10,480)]]),('w2',[E(1325,392,62,72),[(1255,440),(1385,455),(1430,470),(1500,490),(1500,600),(1240,600),(1228,520)]]),
('w1',[E(425,335,58,92),[(370,300),(500,300),(545,420),(545,500),(500,600),(250,600),(300,540),(225,460),(230,440),(345,430)]]),('m4',[E(1056,295,76,72),[(985,380),(1040,370),(1110,370),(1160,395),(1250,405),(1240,600),(1000,600),(950,470),(965,395)]]),
('w3',[E(755,215,62,72),[(660,170),(845,170),(880,350),(880,370),(925,400),(960,440),(1000,560),(1000,600),(495,600),(520,530),(560,430),(590,385),(640,350)]])]
m=np.full((H,W),cv2.GC_BGD,np.uint8);lab=np.full((H,W),-1,np.int32)
for i,(n,sh) in enumerate(S):
    a=np.zeros((H,W),np.uint8)
    for p in sh: cv2.fillPoly(a,[np.int32(p)],255)
    big=cv2.dilate(a,np.ones((25,25)));sm=cv2.erode(a,np.ones((19,19)));m[(big>0)&(m==cv2.GC_BGD)]=cv2.GC_PR_BGD;m[(a>0)&(m!=cv2.GC_FGD)]=cv2.GC_PR_FGD;m[sm>0]=cv2.GC_FGD;lab[big>0]=np.where(lab[big>0]<0,i,lab[big>0]);lab[a>0]=i
m[600:]=cv2.GC_FGD;lab[600:]=np.maximum(lab[599:600],0)
b=np.zeros((1,65));f=np.zeros((1,65));cv2.grabCut(pic,m,None,b,f,6,cv2.GC_INIT_WITH_MASK);fg=((m==1)|(m==3)).astype(np.uint8);fg=cv2.morphologyEx(cv2.morphologyEx(fg,cv2.MORPH_OPEN,np.ones((3,3))),cv2.MORPH_CLOSE,np.ones((7,7)))
g=cv2.ximgproc.guidedFilter(pic,fg.astype(np.float32),6,40) if hasattr(cv2,'ximgproc') else cv2.GaussianBlur(fg.astype(np.float32),(0,0),1.6)
M=np.stack([cv2.GaussianBlur(((lab==i)).astype(np.float32),(0,0),5) for i in range(len(S))]);M/=M.sum(0)+1e-6;M*=np.clip(g,0,1);np.savez_compressed('who.npz',m=(M*255).astype(np.uint8),names=[n for n,_ in S])
r=np.random.default_rng(2);c=r.uniform(80,255,(len(S),3));o=pic*.45+.55*sum(M[i][...,None]*c[i] for i in range(len(S)));cv2.imwrite('z.png',o.astype(np.uint8)[:620])
