"""quake.py DB:RUN SUFFIX..: Earthquake landings: players a cast hits, hits on one player at once; the patch's ticks and the seconds after the last landing on the same player with his distance walked"""
import sys; from heart import *
for lv in(20,24):
    n=C.Counter(); hh=C.Counter(); g=C.Counter(); L=T=0; mv=[]
    for s in sys.argv[2:]:
        try: P=party(s)
        except StopIteration: continue
        if not P or P['lv']!=lv: continue
        P['end']=max(P['end'],P['T']+700e3) if P['na'] is None else P['end']
        ev=[(t,m,d['spell'],x,y) for t,m,f,ty,d,x,y in rows(P,['damage']) if ty=='taken' and d.get('spell') in(1247366,1247367)]
        land=[e for e in ev if e[2]==1247366]; tick=[e for e in ev if e[2]==1247367]; L+=len(land); T+=len(tick); i=0
        while i<len(land):
            j=i
            while j<len(land) and land[j][0]-land[i][0]<1.5: j+=1
            k=C.Counter(e[1] for e in land[i:j]); n[len(k)]+=1
            for v in k.values(): hh[v]+=1
            i=j
        for t in tick:
            l=[e for e in land if e[1]==t[1] and 0<=t[0]-e[0]<3]
            g[round(t[0]-l[-1][0],1) if l else 'later']+=1
    print(f'+{lv} landing hits {L}, players a cast hits {sorted(n.items())}, landings on one player at once {sorted(hh.items())}, patch ticks {T}, seconds after the landing on him {sorted(g.items(),key=str)}')
