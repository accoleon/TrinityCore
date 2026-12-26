"""The Hoardmonger's hits on members: waves of an ability, hits a member and wave, repeats within 4 s, share of health. Logs and keys by one rule."""
import sys; sys.argv=sys.argv[:1]+sys.argv[1:]
from split import *
import collections
NAMES={1234734:'Spoiled Supplies',1234846:'Toxic Spores',1235125:'Hearty Bellow'}
def count(label,hits,span):
    for sp,n in NAMES.items():
        h=sorted((t,g) for t,g,s in hits if s==sp and span[0]<=t<=span[1]+1); w=[]
        for t,g in h:
            if w and t-w[-1][-1][0]<4: w[-1].append((t,g))
            else: w.append([(t,g)])
        per=[collections.Counter(g for _,g in x) for x in w]
        print(f"{label:16s} {n:17s} waves {len(w):2d} hits {len(h):3d}; members a wave {sum(len(p) for p in per)/max(1,len(per)):.1f}; two or more on one member in a wave {sum(v>1 for p in per for v in p.values()):2d}; most {max((v for p in per for v in p.values()),default=0)}")
if __name__=='__main__':
    for run in ('23320902','23351536','24953478','24460440','22537757','27648502'):
        lay,r,d,s,L=log(run); count('log '+run,L['hits'],s.boss[3207])
    for a in sys.argv[1:]:
        path,ps=a.split('@')
        for p in ps.split(','):
            db,k,rows,side,*_=key(path,p); count(path.split('/')[-2]+' '+p,[(x.t,x.guid,x.spell) for x in rows.taken if x.entry],side.boss[3207])
