"""the first walls of the calculated church for nine places (image sources up to the third order, two microphones), for dsp/church.h"""
import numpy as np
L=np.array([30,16.3,13.7]);M=np.array([[12.,8.27,3.1],[12.,8.03,3.1]]);az=[np.radians(180-50),np.radians(180+50)];R=[.945,.945,.945,.945,.87,.945]      # x0 x1 y0 y1 floor ceiling
T=[];G=[];D=[]
for z in range(9):
    S=np.array([3.7,8.15+4.3*(z-4)/4,2.05]);img=[]
    for nx in range(-2,3):
        for ny in range(-2,3):
            for nz in range(-2,3):
                for q in range(8):
                    u=[(q>>i)&1 for i in range(3)];n=[nx,ny,nz];P=[(1-2*u[i])*S[i]+2*n[i]*L[i] for i in range(3)];c=[abs(2*n[i]-u[i]) for i in range(3)]
                    if sum(c)>3: continue
                    g=1.
                    for i in range(3): g*=R[2*i]**abs(n[i]-u[i])*R[2*i+1]**abs(n[i])
                    img.append((np.array(P),g,sum(c)))
    row=[]
    for m in(0,1):
        a=[]
        for P,g,o in img:
            d=P-M[m];r=np.linalg.norm(d);co=(d[0]*np.cos(az[m])+d[1]*np.sin(az[m]))/r;a.append((r/343,g/r*(.6+.4*co),o))
        row.append(sorted(a))
    d0=[next(x for x in row[m] if x[2]==0) for m in(0,1)];D.append((d0[0][1],d0[1][1],(d0[1][0]-d0[0][0])*1e6));ref=np.hypot(d0[0][1],d0[1][1])
    for m in(0,1):
        a=[x for x in row[m] if x[2]>0 and x[0]-d0[m][0]<.095];a=sorted(a,key=lambda x:-abs(x[1]))[:14];a=sorted(a);T.append([x[0]-min(d0[0][0],d0[1][0]) for x in a]);G.append([x[1]/ref for x in a])
print('direct L R, R later by us',[(round(a/np.hypot(a,b),3),round(b/np.hypot(a,b),3),round(c)) for a,b,c in D]);print('early against direct dB',[round(10*np.log10(sum(x*x for x in G[2*z])+sum(x*x for x in G[2*z+1])),1) for z in range(9)])
f=lambda v:'{'+', '.join('%.4gf'%x for x in v)+'}'
open('/tmp/taps.h','w').write('static const float WALLT[9][2][14] = {%s},\n    WALLG[9][2][14] = {%s};\n'%(', '.join('{%s, %s}'%(f(T[2*z]),f(T[2*z+1])) for z in range(9)),', '.join('{%s, %s}'%(f(G[2*z]),f(G[2*z+1])) for z in range(9))))
