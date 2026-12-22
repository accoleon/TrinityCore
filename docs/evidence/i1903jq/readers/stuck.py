"""stuck.py RUN.. - overlaps 'joined' whose brought pack was not engaged (3+ of it) within 6 s: seconds until it was"""
import sys; from lib import *
for n in sys.argv[1:]:
    P=load(n)
    for lv in(20,24):
        N=0; bad=[]
        for s,p in P.items():
            if p['level']!=lv: continue
            r=p['rows']; o=None
            for i,(t,k,K,x) in enumerate(r):
                if K=='pull.leftover' and x['result']=='overlap': o=(t,x.get('beside') or 0)
                if K=='pull.leftover' and x['result']=='joined' and o:
                    N+=1; e=[u for u,_,q,y in r if q=='pull.engaged' and u>=o[0]]; need=max(1,o[1]//2)
                    d=(e[need-1]-t) if len(e)>=need else 999
                    if d>6: bad.append((s,round(t),round(t-o[0],1),o[1],round(d)))
                    o=None
        print(f'{n} +{lv}: joined {N}, pack not drawn within 6 s {len(bad)}, seconds {sum(b[4] for b in bad if b[4]<999)}'); print('  ',bad[:14])
