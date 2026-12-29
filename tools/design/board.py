"""the control board in 3D: cover of the choir book, gilt edge, knobs with amber stones, the rose window. 1 unit = 100 px"""
import bpy,bmesh,math,random,sys,os
from mathutils import Vector
from place import *
from rose import windows
from shapely.geometry import Point,box as sbox,Polygon
from shapely.ops import unary_union
OUT,SCALE,SPP=sys.argv[-3],float(sys.argv[-2]),int(sys.argv[-1])
bpy.ops.wm.read_factory_settings(use_empty=True);sc=bpy.context.scene;R=sc.render;R.engine='CYCLES';sc.cycles.device='CPU';sc.cycles.samples=SPP;sc.cycles.use_denoising=True;sc.cycles.use_adaptive_sampling=True;sc.cycles.adaptive_threshold=.02;sc.cycles.max_bounces=5;sc.cycles.caustics_reflective=False;sc.cycles.caustics_refractive=False
R.film_transparent=True;R.resolution_x=int(W*SCALE);R.resolution_y=int((H-Y0)*SCALE);R.image_settings.file_format='PNG';R.image_settings.color_mode='RGBA';R.image_settings.color_depth='16';sc.view_settings.view_transform='AgX';sc.view_settings.look='AgX - Medium High Contrast'
P=lambda x,y,z=0:Vector(((x-W/2)/100,((Y0+H)/2-y)/100,z))
cam=bpy.data.cameras.new('c');cam.type='ORTHO';cam.ortho_scale=W/100;co=bpy.data.objects.new('c',cam);co.location=(0,0,10);sc.collection.objects.link(co);sc.camera=co
def img(f,cs='Non-Color'):
    i=bpy.data.images.load(os.path.abspath(f));i.colorspace_settings.name=cs;return i
class N:
    def __init__(s,name):
        s.m=bpy.data.materials.new(name);s.m.use_nodes=True;s.t=s.m.node_tree;s.b=s.t.nodes['Principled BSDF'];s.L=s.t.links.new
    def n(s,k,**a):
        q=s.t.nodes.new(k)
        for u,v in a.items():
            if hasattr(q,u) and u not in('Scale',): setattr(q,u,v)
        return q
    def math(s,op,a,b=None,clamp=False):
        q=s.n('ShaderNodeMath');q.operation=op;q.use_clamp=clamp
        for i,v in enumerate((a,b)):
            if v is None: continue
            if isinstance(v,(int,float)): q.inputs[i].default_value=v
            else: s.L(v,q.inputs[i])
        return q.outputs[0]
    def noise(s,scale,detail=5,vec=None,rough=.55):
        q=s.n('ShaderNodeTexNoise');q.inputs['Scale'].default_value=scale;q.inputs['Detail'].default_value=detail;q.inputs['Roughness'].default_value=rough
        if vec: s.L(vec,q.inputs['Vector'])
        return q.outputs[0]
    def rng(s,v,a,b,c=0.,d=1.):
        q=s.n('ShaderNodeMapRange');s.L(v,q.inputs[0])
        for i,x in enumerate((a,b,c,d)): q.inputs[i+1].default_value=x
        return q.outputs[0]
    def mix(s,f,a,b):
        q=s.n('ShaderNodeMix');q.data_type='RGBA'
        for i,v in ((0,f),(6,a),(7,b)):
            if isinstance(v,(int,float)): q.inputs[i].default_value=v
            elif isinstance(v,tuple): q.inputs[i].default_value=(*v,1)
            else: s.L(v,q.inputs[i])
        return q.outputs[2]
    def bump(s,h,strength,dist,prev=None):
        q=s.n('ShaderNodeBump');q.inputs['Strength'].default_value=strength;q.inputs['Distance'].default_value=dist;s.L(h,q.inputs['Height'])
        if prev: s.L(prev,q.inputs['Normal'])
        return q.outputs[0]
    def tex(s,f,cs='Non-Color',x0=-W/200,y0=-(H-Y0)/200,w=W/100,h=(H-Y0)/100,alpha=False):
        g=s.n('ShaderNodeNewGeometry');mp=s.n('ShaderNodeMapping');mp.inputs['Location'].default_value=(-x0/w,-y0/h,0);mp.inputs['Scale'].default_value=(1/w,1/h,1);s.L(g.outputs['Position'],mp.inputs[0]);q=s.n('ShaderNodeTexImage');q.image=img(f,cs);q.interpolation='Cubic';q.extension='CLIP';s.L(mp.outputs[0],q.inputs[0]);return q.outputs[0]
    def pos(s): return s.n('ShaderNodeNewGeometry').outputs['Position']
def gold(name,rough=.24,col=(.93,.63,.27),dirt=.5,scale=9):
    a=N(name);p=a.pos();ao=a.n('ShaderNodeAmbientOcclusion');ao.inputs['Distance'].default_value=.10;d=a.rng(ao.outputs['AO'],.25,.85);n=a.noise(scale,6,p);d=a.math('ADD',d,a.math('MULTIPLY',a.math('SUBTRACT',n,.5),.7),True)
    a.L(a.mix(d,tuple(c*(1-dirt)*k for c,k in zip(col,(.55,.42,.35))),col),a.b.inputs['Base Color']);a.b.inputs['Metallic'].default_value=1;a.L(a.math('ADD',a.rng(a.noise(scale*2.3,7,p),.3,.75,rough-.07,rough+.14),a.rng(d,0,1,.22,0)),a.b.inputs['Roughness'])
    a.L(a.bump(a.noise(26,6,p,.7),.10,.02,a.bump(a.noise(160,2,p),.05,.004)),a.b.inputs['Normal']);return a.m
GOLD=gold('gold');OLD=gold('old',.32,(.76,.49,.20),.65);BRI=gold('bright',.16,(1.,.74,.38),.4)
def leather():
    a=N('leather');b=a.b;p=a.pos();g=a.tex('gold.png');t=a.tex('text.png');em=a.tex('emb.png')
    v=a.n('ShaderNodeTexVoronoi');v.feature='DISTANCE_TO_EDGE';v.inputs['Scale'].default_value=17;wv=a.n('ShaderNodeVectorMath');wv.operation='ADD';nn=a.n('ShaderNodeTexNoise');nn.inputs['Scale'].default_value=7;a.L(p,nn.inputs[0]);sc_=a.n('ShaderNodeVectorMath');sc_.operation='SCALE';a.L(nn.outputs[1],sc_.inputs[0]);sc_.inputs['Scale'].default_value=.10;a.L(p,wv.inputs[0]);a.L(sc_.outputs[0],wv.inputs[1]);a.L(wv.outputs[0],v.inputs['Vector'])
    cell=a.rng(v.outputs[0],0,.16);big=a.noise(2.1,7,p,.62);mid=a.noise(11,6,p,.6)
    base=a.mix(a.rng(big,.35,.68),(.020,.0085,.0045),(.066,.027,.012));base=a.mix(a.math('MULTIPLY',a.rng(cell,.6,0),.55),base,(.008,.004,.002));rub=a.rng(a.noise(1.1,8,p,.7),.60,.80);base=a.mix(a.math('MULTIPLY',rub,.45),base,(.15,.068,.030))
    # foil: rubbed off in places, the letters less
    fl=a.math('MULTIPLY',a.rng(a.noise(24,8,p,.72),.36,.46),a.rng(a.noise(3.4,6,p,.65),.26,.40,.55,1));keep=a.math('MAXIMUM',fl,a.math('MULTIPLY',t,.90));m=a.math('MULTIPLY',a.math('MULTIPLY',g,1),keep,True)
    foil=a.mix(a.noise(5,5,p),(.93,.62,.27),(1.,.78,.44));a.L(a.mix(m,base,foil),b.inputs['Base Color']);a.L(m,b.inputs['Metallic'])
    a.L(a.mix(m,a.rng(mid,.3,.7,.40,.60),a.rng(mid,.3,.7,.24,.42)),b.inputs['Roughness'])
    e=a.mix(m,(0,0,0),(1.,.60,.26));a.L(e,b.inputs['Emission Color']);es=a.math('ADD',.10,a.math('MULTIPLY',t,.20));a.L(es,b.inputs['Emission Strength'])
    wr=a.noise(6,4,p,.5);h1=a.bump(wr,.22,.05);h2=a.bump(cell,.42,.012,h1);h3=a.bump(em,.9,.03,h2);a.L(h3,b.inputs['Normal']);b.inputs['Specular IOR Level'].default_value=.42;return a.m
def link(me,m,loc=(0,0,0),rot=(0,0,0),smooth=True):
    o=bpy.data.objects.new('o',me);sc.collection.objects.link(o);o.location=loc;o.rotation_euler=rot
    if m and not me.materials: me.materials.append(m)
    if smooth:
        for p in me.polygons: p.use_smooth=True
    return o
def lathe(prof,m,n=96,flute=None,lid=True):
    """prof: radius px, height px, flute depth px"""
    bm=bmesh.new();Q=[]
    for q in prof:
        r,z=q[0],q[1];f=q[2] if len(q)>2 else 0;Q.append([bm.verts.new(((r-f*(flute(i/n) if flute else 0))/100*math.cos(2*math.pi*i/n),(r-f*(flute(i/n) if flute else 0))/100*math.sin(2*math.pi*i/n),z/100)) for i in range(n)])
    for a,b in zip(Q,Q[1:]):
        for i in range(n): bm.faces.new((a[i],a[(i+1)%n],b[(i+1)%n],b[i]))
    if lid: bm.faces.new(Q[-1])
    me=bpy.data.meshes.new('l');bm.normal_update();bmesh.ops.recalc_face_normals(bm,faces=bm.faces);bm.to_mesh(me);bm.free();me.materials.append(m);return me
def ball(r,m,seg=20):
    bm=bmesh.new();bmesh.ops.create_uvsphere(bm,u_segments=seg,v_segments=seg//2,radius=r/100);me=bpy.data.meshes.new('b');bm.to_mesh(me);bm.free();me.materials.append(m);return me
def shape(poly,m,z0,z1,bev=1.2,pos=(0,0),seg=4,flip=True):
    """a flat shape with holes, made solid, edges rounded: walls ring by ring, the lid by earcut"""
    import numpy as np,mapbox_earcut as ec
    V=[];Fc=[];v0=P(*pos) if pos!=(0,0) else Vector((0,0,0))
    for g in (poly.geoms if poly.geom_type=='MultiPolygon' else [poly]):
        lid=[];ends=[];ids=[]
        for ri,ring in enumerate([g.exterior,*g.interiors]):
            p=np.array(ring.coords)[:-1];keep=np.hypot(*(p-np.roll(p,1,0)).T)>.05;p=p[keep]
            ar=.5*np.sum(p[:,0]*np.roll(p[:,1],-1)-np.roll(p[:,0],-1)*p[:,1])
            if (ar>0)!=(ri==0): p=p[::-1]                       # outside turns left, holes right: the solid lies on the left
            d=np.roll(p,-1,0)-np.roll(p,1,0);d/=np.hypot(*d.T)[:,None]+1e-9;n=np.c_[-d[:,1],d[:,0]];base=len(V);k=len(p);lv=[(0,z0),(0,z1-bev)]+[(bev*(1-math.cos(t)),z1-bev+bev*math.sin(t)) for t in np.linspace(0,math.pi/2,seg+1)[1:]]
            for o_,z in lv:
                q=p+n*o_;V+=[(x/100+v0.x,(-y if flip else y)/100+v0.y,z/100) for x,y in q]
            for l in range(len(lv)-1):
                for i in range(k): j=(i+1)%k;Fc.append((base+l*k+i,base+l*k+j,base+(l+1)*k+j,base+(l+1)*k+i))
            lid.append(q);ends.append(sum(len(u) for u in lid));ids+=list(range(base+(len(lv)-1)*k,base+len(lv)*k))
        t=ec.triangulate_float64(np.vstack(lid),np.array(ends,np.uint32)).reshape(-1,3);Fc+=[tuple(ids[i] for i in f) for f in t]
    me=bpy.data.meshes.new('s');me.from_pydata(V,[],Fc);bm=bmesh.new();bm.from_mesh(me);bmesh.ops.recalc_face_normals(bm,faces=bm.faces);bm.to_mesh(me);bm.free();me.materials.append(m)
    for p in me.polygons: p.use_smooth=len(p.vertices)==4
    try: me.set_sharp_from_angle(angle=math.radians(50))
    except Exception: pass
    o=bpy.data.objects.new('s',me);sc.collection.objects.link(o);return o
def world(poly): return Polygon([(x-W/2,y-(Y0+H)/2) for x,y in poly.exterior.coords],[[(x-W/2,y-(Y0+H)/2) for x,y in i.coords] for i in poly.interiors])
rx,ry=ROSE
top=606;cover=unary_union([sbox(-60,top,W+60,H+60),Point(rx,ry).buffer(RO+24,quad_segs=64)]);cover=cover.buffer(26,quad_segs=24).buffer(-52,quad_segs=24).buffer(26,quad_segs=24)
cover=cover.intersection(sbox(-60,0,W+60,H+60));hole=Point(rx,ry).buffer(RG+4,quad_segs=64);wells=[sbox(a+6,y-14+6,b-6,y+14-6).buffer(6) for a,b,y in BOX]
body=cover.difference(unary_union([hole]+wells));LE=leather();shape(world(body),LE,-22,0,3.4,seg=6)
# gilt edge of the pages behind the cover
pg=N('pages');p=pg.pos();sx=pg.n('ShaderNodeSeparateXYZ');pg.L(p,sx.inputs[0]);ln=pg.n('ShaderNodeTexNoise');mp=pg.n('ShaderNodeMapping');mp.inputs['Scale'].default_value=(.35,210,1);pg.L(p,mp.inputs[0]);pg.L(mp.outputs[0],ln.inputs[0]);ln.inputs['Detail'].default_value=4;ln.inputs['Scale'].default_value=1.;hh=pg.rng(ln.outputs[0],.30,.70);pg.L(pg.mix(hh,(.34,.18,.06),(1.,.74,.38)),pg.b.inputs['Base Color']);pg.b.inputs['Metallic'].default_value=.75;pg.b.inputs['Emission Color'].default_value=(1,.62,.28,1);pg.b.inputs['Emission Strength'].default_value=.05;pg.b.inputs['Roughness'].default_value=.34;pg.L(pg.bump(hh,.8,.02),pg.b.inputs['Normal'])
from shapely import affinity
shape(world(sbox(-50,595.5,W+50,640)),pg.m,-60,-24,2.);shape(world(Point(rx,ry).buffer(RO+34.5,quad_segs=96)),pg.m,-60,-26,2.)
# raised cord along the cover's edge
def cord(line,m,r,z,pitch=7.,amp=.35):
    pts=[line.interpolate(d) for d in [i*.9 for i in range(int(line.length/.9))]]
    for k in range(2):
        cu=bpy.data.curves.new('k','CURVE');cu.dimensions='3D';cu.bevel_depth=r*.66/100;cu.bevel_resolution=3;sp=cu.splines.new('POLY');sp.points.add(len(pts)-1)
        for i,(q,pt) in enumerate(zip(sp.points,pts)):
            n0=pts[max(0,i-1)];n1=pts[min(len(pts)-1,i+1)];dx,dy=n1.x-n0.x,n1.y-n0.y;L_=math.hypot(dx,dy) or 1;a=2*math.pi*(i*.9/pitch+k/2);o=r*.55*math.cos(a);v=P(pt.x-dy/L_*o,pt.y+dx/L_*o,(z+r*.55*math.sin(a))/100);q.co=(*v,1)
        cu.materials.append(m);sc.collection.objects.link(bpy.data.objects.new('k',cu))
from shapely.geometry import LineString
up=cover.buffer(-7,quad_segs=32).exterior;up=up.intersection(sbox(-20,0,W+20,H-100));up=max(up.geoms,key=lambda g:g.length) if hasattr(up,'geoms') else up;cord(up,GOLD,2.6,.6)
# displays
dk=N('glass');dk.b.inputs['Base Color'].default_value=(.012,.007,.004,1);dk.b.inputs['Roughness'].default_value=.09;dk.b.inputs['Coat Weight'].default_value=.6;dk.L(dk.bump(dk.noise(3,3,dk.pos()),.05,.05),dk.b.inputs['Normal'])
for (a,b,y),w_ in zip(BOX,wells):
    shape(world(sbox(a+2,y-12,b-2,y+12).buffer(4)),dk.m,-12,-7,1.);fr=sbox(a+4,y-15+4,b-4,y+15-4).buffer(6,quad_segs=16);shape(world(fr.buffer(.5).difference(fr.buffer(-3.6,quad_segs=16))),GOLD,-6,3.6,1.5);cord(LineString(fr.buffer(3.2,quad_segs=16).exterior.coords),OLD,1.15,.6,4.4)
# knobs
rnd=random.Random(3)
def stone(name,v):
    a=N(name);p=a.pos();n=a.noise(4.5,5,p,.6);c=a.mix(a.rng(n,.35,.65),(.055,.008,.002),(.24,.055,.008));a.L(c,a.b.inputs['Base Color']);a.b.inputs['Roughness'].default_value=.06;a.b.inputs['Coat Weight'].default_value=1;a.b.inputs['Coat Roughness'].default_value=.03
    a.L(a.mix(a.rng(n,.35,.65),(.85,.13,.012),(1.,.36,.045)),a.b.inputs['Emission Color']);lw=a.n('ShaderNodeLayerWeight');lw.inputs[0].default_value=.35;a.L(a.math('MULTIPLY',a.rng(lw.outputs[1],0,.9,1.,.10),(.05+.62*v**1.5)),a.b.inputs['Emission Strength']);return a.m
pe=N('pearl');pe.b.inputs['Base Color'].default_value=(.86,.78,.66,1);pe.b.inputs['Roughness'].default_value=.18;pe.b.inputs['Coat Weight'].default_value=1;pe.b.inputs['Subsurface Weight'].default_value=.25;pe.b.inputs['Subsurface Radius'].default_value=(.03,.02,.015);pe.b.inputs['Emission Color'].default_value=(1,.86,.66,1);pe.b.inputs['Emission Strength'].default_value=.10
def knobs(value=None):
    """all ten, at their own places or all at one value; gives back what was made"""
    rnd=random.Random(3);before=set(sc.collection.objects)
    for x,(nm,v0) in zip(KX,KNOBS):
        v=v0 if value is None else value;turn=(135+270*v)/360
        k=KR/34;ph=rnd.random();lob=lambda u,ph=ph,turn=turn:.5-.5*math.cos(2*math.pi*(u-turn)*28+ph);prof=[(34,0),(34,3),(32.6,4.6),(30.5,5.2),(30.2,6.2),(31.6,8,1.6),(32.2,11,2.3),(32.0,17,2.3),(31.0,20.4,1.7),(29.2,22.4,.5),(27.6,23),(26.4,22.6),(25.6,20.6),(24.4,19.4),(20.5,18.8),(18.4,19.6),(17.4,21.4),(16.4,22.2),(15.4,21.6),(15.0,18),(1,17)]
        o=link(lathe([(a*k,b*k,*(q*k for q in r)) for a,b,*r in prof],GOLD if rnd.random()<.6 else OLD,224,lob),None,P(x,KY));s=bpy.data.meshes.new_from_object
        c=ball(16.2*k,stone('st'+nm,v),40);q=link(c,None,P(x,KY,.175*k));q.scale=(1,1,.58)
        a=math.radians(135+270*v);link(ball(4.1*k,pe.m),None,P(x+22.6*k*math.cos(a),KY+22.6*k*math.sin(a),.225*k))
        for i in range(20):                                        # small beads in the groove
            t=a+2*math.pi*(i+1)/21
            link(ball(1.35*k,OLD,10),None,P(x+22.6*k*math.cos(t),KY+22.6*k*math.sin(t),.196*k))
    return [o for o in sc.collection.objects if o not in before]
MODE=os.environ.get("MODE","").split();MADE=knobs(0. if MODE else None)      # MODE: see job.sh
# the rose
gl=N('rose');x0,y0=(rx-RG-W/2)/100,((Y0+H)/2-ry-RG)/100;T=dict(x0=x0,y0=y0,w=2*RG/100,h=2*RG/100);co_=gl.tex('g_col.png','sRGB',**T);li=gl.tex('g_lit.png',**T);gl.L(gl.mix(.72,co_,(.004,.004,.006)),gl.b.inputs['Base Color']);gl.b.inputs['Roughness'].default_value=.10;gl.L(co_,gl.b.inputs['Emission Color']);gl.L(gl.math('ADD',gl.math('MULTIPLY',li,1.9),.018),gl.b.inputs['Emission Strength']);gl.L(gl.bump(gl.noise(9,4,gl.pos()),.35,.05),gl.b.inputs['Normal'])
me=bpy.data.meshes.new('g');me.from_pydata([P(rx+(RG+3)*math.cos(t*math.pi/48),ry-(RG+3)*math.sin(t*math.pi/48),-.10) for t in range(96)],[],[tuple(range(96))]);link(me,gl.m,smooth=False)
ho=unary_union([w for w,_ in windows()]);tr=Point(0,0).buffer(RG+5,quad_segs=96).difference(ho);tr=max(tr.geoms,key=lambda g:g.area) if tr.geom_type=='MultiPolygon' else tr;st=gold('trac',.30,(.72,.47,.20),.7,7);shape(tr,st,-8,1.5,.8,(rx,ry),3)
for r in(57.6,): pass
link(lathe([(RO+3,-1),(RO+3,2),(RO+1.5,4.6),(RO-1.5,6),(RO-3.2,5.2),(RO-4.4,3.4),(RO-9.6,3.0),(RO-11,4.8),(RO-13,5.6),(RO-15,4.6),(RO-16.4,1.5),(RO-17,-6)],GOLD,220,None,False),None,P(rx,ry))
bpy.data.meshes['l'] if 0 else None
for i in range(72): t=2*math.pi*(i+.5)/72;big=(i%6==5) and 0;link(ball(2.45,BRI if i%2 else GOLD,14),None,P(rx+(RO-7)*math.cos(t),ry+(RO-7)*math.sin(t),.045))
for i in range(12): t=-math.pi/2+i*math.pi/6;link(ball(4.0,pe.m if i%3 else stone('g%d'%i,.55),18),None,P(rx+(RO-7)*math.cos(t),ry+(RO-7)*math.sin(t),.055))
# leds: small amber stones before LEGATO and MPE
import json
for s_,a,b,y,kind in json.load(open('words.json')):
    if kind.startswith('led'):
        on=kind[-1]=='1' if not MODE else MODE[0]=='lit';X_=a-13;link(lathe([(6.4,0),(6.2,1.8),(5,2.6),(4,1.6),(3.8,.4)],GOLD,40),None,P(X_,y-5.6));q=link(ball(3.9,stone('l'+s_,.95 if on else .0),20),None,P(X_,y-5.6,.01));q.scale=(1,1,.7)
# light: the window above the choir, warm; a weak cool sky from below left; the picture itself mirrored in the gold
w=bpy.data.worlds.new('w');sc.world=w;w.use_nodes=True;nt=w.node_tree;bg=nt.nodes['Background'];e=nt.nodes.new('ShaderNodeTexEnvironment');e.image=img('env.png','sRGB');e.projection='EQUIRECTANGULAR';tc=nt.nodes.new('ShaderNodeTexCoord');mp=nt.nodes.new('ShaderNodeMapping');mp.inputs['Rotation'].default_value=(math.radians(-62),0,0);nt.links.new(tc.outputs['Generated'],mp.inputs[0]);nt.links.new(mp.outputs[0],e.inputs[0]);nt.links.new(e.outputs[0],bg.inputs[0]);bg.inputs[1].default_value=.75
def area(loc,to,size,power,col,sy=None):
    l=bpy.data.lights.new('a','AREA');l.energy=power;l.color=col;l.size=size
    if sy: l.shape='RECTANGLE';l.size_y=sy
    o=bpy.data.objects.new('a',l);o.location=loc;o.rotation_euler=(Vector(to)-Vector(loc)).to_track_quat('-Z','Y').to_euler();sc.collection.objects.link(o)
area((0,5.6,4.2),(0,0,0),3.2,330,(1.,.78,.54),1.6);area((-7.5,3.2,3.8),(-3,-.5,0),1.4,90,(1.,.74,.48));area((7.5,3.2,3.8),(3,-.5,0),1.4,90,(1.,.74,.48));area((-4,-6,5),(0,0,0),5,38,(.55,.68,1.))
from name import name
name(globals())
def shot(path,crop=None):
    R.use_border=R.use_crop_to_border=bool(crop)
    if crop: a,b,c_,d=crop;R.border_min_x=a/W;R.border_max_x=c_/W;R.border_min_y=1-(d-Y0)/(H-Y0);R.border_max_y=1-(b-Y0)/(H-Y0)
    R.filepath=os.path.abspath(path);bpy.ops.render.render(write_still=True)
if not MODE: B_=os.environ.get('CROP');shot(OUT,[float(q) for q in B_.split(',')] if B_ else None)
elif MODE[0]=='board': shot(OUT+'/board.png')
elif MODE[0]=='lit': shot(OUT+'/rose1.png',(634,596,866,828));shot(OUT+'/led1.png',(1236,912,1420,948))
else:      # knobs: eight of the 64 places of their turn, left and right half of the row
    for i in range(8):
        n=int(MODE[1])*8+i
        for o in MADE: bpy.data.objects.remove(o,do_unlink=True)
        MADE=knobs(n/63);
        for s,(x0,x1) in enumerate(((42,582),(918,1458))): shot(OUT+'/k%02d%s.png'%(n,'lr'[s]),(x0,KY-50,x1,KY+50))
