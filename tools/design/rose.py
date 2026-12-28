"""the rose window: shapes of the tracery (shapely) and the coloured glass"""
import math,random,numpy as np,cv2
from shapely.geometry import Polygon,Point,LineString
from shapely.ops import unary_union
from shapely import affinity
from place import RG,RO
def arch(r0,r1,n,t,a=0.,cap=.62):
    """a window between two bars, with a pointed head outside"""
    P=[];s=math.sin(math.pi/n);hw=lambda r:max(.6,r*s-t/2);rs=r1-hw(r1)*cap*2.0;N=26
    side=[(r,hw(r)) for r in np.linspace(r0,rs,N)];w=hw(rs);side+=[(rs+(r1-rs)*u,w*(1-u**1.9)) for u in np.linspace(0,1,N)[1:]]
    p=Polygon([(r,v) for r,v in side]+[(r,-v) for r,v in side[::-1]]).buffer(0).buffer(-1.1).buffer(1.1);return affinity.rotate(p,math.degrees(a),origin=(0,0))
def windows():
    W=[]                                              # step 0..1 at which it lights up, shape, ring
    c=unary_union([Point(8.4*math.cos(i*math.pi/3),8.4*math.sin(i*math.pi/3)).buffer(6.2,quad_segs=24) for i in range(6)]+[Point(0,0).buffer(7)]).buffer(2.2,quad_segs=16).buffer(-3.0,quad_segs=16).buffer(.8,quad_segs=16);W.append((c,0))
    for i in range(12): W.append((arch(24.5,55,12,4.3,-math.pi/2+i*math.pi/6),1))
    for i in range(12): W.append((arch(60.5,103,12,3.6,-math.pi/2+i*math.pi/6,.60),2))
    out=unary_union([w for w,_ in W[13:]]).buffer(3.0)
    for i in range(12):
        a=-math.pi/2+(i+.5)*math.pi/6;p=Point(95.5*math.cos(a),95.5*math.sin(a)).buffer(9.,quad_segs=24).difference(out).intersection(Point(0,0).buffer(103.2)).buffer(-.7).buffer(.7)
        if not p.is_empty: W.append((max(p.geoms,key=lambda q:q.area) if p.geom_type=='MultiPolygon' else p,3))
    for i in range(12):
        a=-math.pi/2+(i+.5)*math.pi/6;W.append((Point(57.2*math.cos(a),57.2*math.sin(a)).buffer(2.6,quad_segs=24),4))
    return W
def level(ring,i,v):
    """how bright window i of a ring is at RISE v: the middle first, then ring by ring, one after the other"""
    lo,hi={0:(0,.10),1:(.08,.46),2:(.44,.96),3:(.50,1.),4:(.30,.6)}[ring];n={0:1,1:12,2:12,3:12,4:12}[ring];k=(v-lo)/(hi-lo)*(n+1.5)-i;return float(np.clip(k/1.6,0,1))
def glass(N=1800,v=.7,seed=4):
    r=np.random.default_rng(seed);col=np.zeros((N,N,3),np.float32);lit=np.zeros((N,N),np.float32);lead=np.ones((N,N),np.float32);sc=N/2/RG;px=lambda q:np.int32(np.array(q)*sc*16+N/2*16)
    amber=[(1.,.50,.08),(1.,.38,.04),(1.,.60,.14),(.92,.27,.025),(1.,.68,.24)];wine=[(.66,.035,.02),(.50,.015,.03),(.80,.09,.02)];blue=[(.02,.09,.50),(.015,.17,.48),(.07,.06,.42)]
    cnt={}
    for w,k in windows():
        i=cnt.get(k,0);cnt[k]=i+1;m=np.zeros((N,N),np.uint8);cv2.fillPoly(m,[px(w.buffer(1.6).exterior.coords)],255,cv2.LINE_AA,4);b=m>0
        c0=np.array(w.centroid.coords[0]);a=math.atan2(c0[1],c0[0]);rr=math.hypot(*c0);pts=[]
        # pieces of glass inside: cut across the window, and one along the middle
        x0,y0,x1,y1=[int(q) for q in (np.array(w.bounds)*sc+N/2)];ys,xs=np.mgrid[max(0,y0-8):min(N,y1+8),max(0,x0-8):min(N,x1+8)];X=(xs-N/2)/sc;Y=(ys-N/2)/sc;U=X*math.cos(a)+Y*math.sin(a);V=-X*math.sin(a)+Y*math.cos(a);mm=m[ys,xs]/255.
        if k in(1,2):
            cut=np.sort(r.uniform(w.bounds[0]*0+ (24 if k==1 else 63),(50 if k==1 else 96),3 if k==1 else 4))+0;cut=np.linspace(29 if k==1 else 69,47 if k==1 else 92,3 if k==1 else 4)+r.normal(0,.5,3 if k==1 else 4)
            q=np.searchsorted(cut,U.ravel()+.10*np.abs(V.ravel())*3).reshape(U.shape);side=(V>0).astype(int);idx=q*2+side;pal=amber if (i%2==0) else (amber[:3]+wine[:2]);D=np.min([abs(U+.30*abs(V)-e) for e in cut]+[abs(V)],0)
            C=np.zeros(U.shape+(3,),np.float32)
            for z in range(idx.max()+1):
                base=pal[r.integers(len(pal))] if z%2==0 else None
                if base is not None: cc=np.array(base)*r.uniform(.8,1.1)
                if k==2 and z//2==len(cut): cc=np.array(blue[r.integers(3)])*1.1
                C[idx==z]=cc*r.uniform(.92,1.06)
        else:
            cc=np.array({0:(1.,.74,.34),3:blue[i%3],4:wine[i%3]}[k]);C=np.ones(U.shape+(3,),np.float32)*cc;D=np.ones(U.shape)*9
            if k==0: D=np.abs(np.hypot(X,Y)-7.0)
        inn=cv2.GaussianBlur((D>.5).astype(np.float32)*(mm>.5),(0,0),16);inn=.62+.75*inn/(inn.max()+1e-6)
        n=cv2.GaussianBlur(r.normal(size=U.shape).astype(np.float32),(0,0),16);n/=n.std()+1e-6;C=C*(1+.07*n)[...,None];col[ys,xs]=np.where(mm[...,None]>0,C,col[ys,xs]);L=level(k,i,v);lit[ys,xs]=np.where(mm>0,L*inn*(1+.09*n),lit[ys,xs]);lead[ys,xs]=np.where(mm>0,np.clip((D-.42)/.35,0,1),lead[ys,xs])
    return np.clip(col,0,1.2),np.clip(lit,0,1.4),lead
if __name__=='__main__':
    import sys
    v=float(sys.argv[1]);c,l,d=glass(v=v);sv=lambda n,x:cv2.imwrite(n,np.clip(x*65535,0,65535).astype(np.uint16))
    sv('g_col.png',(c*(.06+.94*d[...,None])*.8)[::-1,:,::-1][::-1]);sv('g_lit.png',l*d*.7);cv2.imwrite('z.png',(np.clip(c*(.15+.85*l*d)[...,None],0,1)[:,:,::-1]*255).astype(np.uint8)[::2,::2])
