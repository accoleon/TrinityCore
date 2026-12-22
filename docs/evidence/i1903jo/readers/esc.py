"""esc.py PKL..: escort orders of the dealers -10..+31 s: from, to, the caster's distance; the dealer's damage a second 0..20 with and without an escort (own medians); damage the party takes from Tenders to +31, casts they finish; when each Tender comes within 10 yd of the tank"""
import sys; sys.path.insert(0,'rd')
from common import *
from sec import pos,near
on=C.defaultdict(list); off=C.defaultdict(list)
for f in sys.argv[1:]:
    for n,P in pickle.load(open(f,'rb')).items():
        o=[]
        for m in ('Feral','Arms','Outlaw'):
            cur=None; iv=[]
            for t,mm,k,d in P['other']:
                if mm!=m or k!='controller.order' or d.get('kind')!='target': continue
                if d['state']=='accepted':
                    if cur: iv.append((cur,t))
                    cur=t if d.get('role') in('escort',) else None
                elif cur and d['state'] in('landed','missed','cancelled','refused'): iv.append((cur,t)); cur=None
            iv=[(a,b) for a,b in iv if b>-5 and a<31]
            if iv: o.append((m,[(round(a,1),round(b,1)) for a,b in iv]))
            dd=[t for t,x,_ in P.get('deaths',[]) if x==m and -20<t<20]
            if dd: continue
            for s in range(2,20):
                v=sum(x[3] for x in P['done'] if x[1]==m and s<=x[0]<s+1)/1e6
                (on if any(a<=s+.5<=b for a,b in iv) else off)[m].append(v)
        tk=sum(x[3]+x[4] for x in P['taken'] if x[6]==TENDER and -5<x[0]<31)/1e6
        by=C.Counter()
        for x in P['taken']:
            if x[6]==TENDER and -5<x[0]<31: by[x[1][:4],x[2]]+=(x[3]+x[4])/1e6
        fin=C.Counter(e[4] for e in P['enemy'] if e[2]==TENDER and e[1]=='enemy_cast' and -5<e[0]<31)
        print(n,o,f'| Tender damage {tk:.1f}M',dict((k,round(v,1)) for k,v in by.most_common(4)),'casts',dict(fin))
for m in off: print(m,f"damage a second 2..20: with an escort order {sum(on[m])/max(1,len(on[m])):.2f}M in {len(on[m])} s, without {sum(off[m])/max(1,len(off[m])):.2f}M in {len(off[m])} s")
