"""bytick.py ARCHIVE...: swings at the tank by the world update they fall in. An update's time is where rows of the party's map stand together (within 5 ms); the gap is the time since the update before that wrote a row.
Per archive (and staged round): seconds with 5 or more creatures, swings of one update: share of updates with 5 and more by the gap that ended in them, and the largest."""
import sys,subprocess
if len(sys.argv)>2:
    for a in sys.argv[1:]: subprocess.run([sys.executable,__file__,a])
    sys.exit()
from common import *
import collections
R=collections.defaultdict(lambda: collections.defaultdict(list))
for k,(l,run,inst,s,e) in KEYS.items():
    G=','.join(map(str,guids(k))); t=guids(k,250)[0]
    T=sorted(x for q in ('member_sample','damage_taken','damage_done','event_row') for x, in c.execute(f'select distinct t from {q} where run_id=? and guid in ({G}) and t between ? and ?',(run,s,e)))
    U=[]
    for x in T:
        if U and x-U[-1][1]<=5: U[-1][1]=x
        else: U.append([x,x])
    sw=[x for x, in c.execute("select t from damage_taken where guid=? and run_id=? and kind='melee' and t between ? and ? order by t",(t,run,s,e))]
    i=0; side=l[0] if len(KEYS)>14 else 'all'
    for (a,b),(p,q) in zip(U[1:],U):
        n=0
        while i<len(sw) and sw[i]<a: i+=1
        while i<len(sw) and sw[i]<=b: n+=1; i+=1
        g=a-q; R[side]['<100' if g<100 else '100-199' if g<200 else '200-499' if g<500 else '500+'].append(n)
for side,v in sorted(R.items()):
    N=sum(sum(x) for x in v.values()); print(sys.argv[1].split('/')[-2],side,'| '.join(f" gap {b} ms: updates {len(v[b])}, swings {100*sum(v[b])/N:.1f} %, with 5+ {sum(x>=5 for x in v[b])}, most {max(v[b])}" for b in ('<100','100-199','200-499','500+') if v[b]))
