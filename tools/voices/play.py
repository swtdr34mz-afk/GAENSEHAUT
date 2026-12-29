"""the melodies of the accepted examples 6 and 7 as events for tools/live.cpp:  play.py 6|7 > events"""
import sys
E=[];on=lambda t,d,k,v=.7,b=0:(E.append((t,f'on {k} {v}')),E.append((t+d+(.03 if b else -.02),f'off {k}')))
w=sys.argv[1]
if w=='6':
    B=60/70.;BAR=4*B;T0=17.5
    for s in('follow 0','asiplay 0','rise .30','women 0'): E.append((0,'set '+s))
    for a,b,k in((.4,2.0,50),(2.8,4.4,45),(5.2,7.4,38)): on(a,b-a,k)
    x=8.3;L=[(50,1.),(53,.8),(52,.8),(50,1.),(48,.8),(45,.8),(50,2.4)]
    for i,(k,d) in enumerate(L): on(x,d,k,.7,i+1<len(L) and L[i+1][0]!=k);x+=d
    E+=[(T0-.6,'set '+s) for s in('follow 1','song 0','key 3','scale 0','asiplay 1','rise 1','women .55')]+[(T0-.6,'bpm 70')]
    M=[[(50,2),(52,1),(53,1)],[(53,3),(50,1)],[(57,2),(55,1),(53,1)],[(55,3),(52,1)],[(57,2),(58,1),(60,1)],[(62,3),(58,1)],[(57,1),(61,1),(64,2)],[(62,8)]]
else:
    B=60/84.;BAR=4*B;T0=17.2
    for s in('follow 0','asiplay 0','rise .5','brief 1','women 0'): E.append((0,'set '+s))
    for i,k in enumerate((50,45,38)): on(.4+i*1.5*B,.3,k,.5+.08*i)
    for i,k in enumerate((53,57,62)): on(.4+(4.5+i*1.5)*B,.3,k,.5+.1*i)
    E+=[(.3+9*B,'set men 0'),(.3+9*B,'set women .55')]
    for i,k in enumerate((69,74,77)): on(.4+(9+i*1.5)*B,.3,k,.5+.1*i)
    E+=[(13.3*B,'set men .8'),(13.3*B,'set women 0'),(13.3*B,'set brief 0'),(13.3*B,'set rise .3')]
    x=.4+13.8*B;L=[(50,1.),(53,.8),(52,.8),(50,1.),(45,2.0)]
    for i,(k,d) in enumerate(L): on(x,d,k,.7,i+1<len(L) and L[i+1][0]!=k);x+=d
    E+=[(T0-.6,'set '+s) for s in('follow 2','song 0','key 3','scale 0','asiplay 1','rise 1','women .55')]+[(T0-.6,'bpm 84')]
    M=[[(62,4)],[(62,4)],[(62,2),(64,2)],[(65,4)],[(69,3),(72,1)],[(74,3),(72,1)],[(70,2),(69,1),(67,1)],[(69,3),(73,1)],[(74,8)]]
t=T0;F=[q for b in M for q in b]
for i,(k,d) in enumerate(F): on(t,d*B,k,.75,i+1<len(F) and F[i+1][0]!=k);t+=d*B
E.sort(key=lambda e:e[0]);print('\n'.join('%.3f %s'%e for e in E))
