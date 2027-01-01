from real import *
import collections
from multiprocessing import Pool
def job(r): 
    t=tone(r);return t is not None
if __name__=='__main__':
    want=[r for r in NF if r['dur']>=.95 and r['vow'] in 'ao' and r['k']>54]+[r for r in NM if r['dur']>=.95 and r['vow'] in 'ao']
    with Pool(4) as P: ok=P.map(job,want,4)
    print(len(want),sum(ok));c=collections.Counter((r['wom'],int(round(r['k']/3)*3)) for r,o in zip(want,ok) if o);print(sorted(c.items()))
    pickle.dump([r for r,o in zip(want,ok) if o],open('good.pkl','wb'))
